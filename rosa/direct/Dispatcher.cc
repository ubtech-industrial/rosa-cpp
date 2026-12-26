#include "rosa/direct/Dispatcher.h"

#include <pthread.h>

#include <atomic>
#include <condition_variable>
#include <mutex>
#include <thread>
#include <unordered_map>

namespace rosa::direct::detail {
struct DispatchEntry final : spi::Waitable {
    explicit DispatchEntry(std::shared_ptr<spi::Waitable> target) : target(std::move(target)) {
    }
    const void* backendIdentity() const noexcept override {
        return target->backendIdentity();
    }
    const spi::Waitable& notificationTarget() const noexcept override {
        return target->notificationTarget();
    }
    void maintain() noexcept override {
        target->maintain();
    }
    bool isReady() override {
        std::lock_guard lock(mutex);
        return attached && !busy && Clock::now() >= retryAt && target->isReady();
    }
    Deadline readinessDeadline() const noexcept override {
        std::lock_guard lock(mutex);
        if (!attached || busy)
            return Deadline::at(Clock::time_point::max());
        if (Clock::now() < retryAt)
            return Deadline::at(retryAt);
        return target->readinessDeadline();
    }
    std::shared_ptr<spi::Waitable> target;
    WaitToken token;
    std::function<tl::expected<void, Error>(const std::atomic<bool>&, bool&)> invoke;
    Dispatcher::ErrorHandler onError;
    mutable std::mutex mutex;
    Clock::time_point retryAt{Clock::time_point::min()};
    std::condition_variable idle;
    std::atomic<bool> attached{true};
    bool busy{false};
};
struct DispatchState;
thread_local DispatchState* currentWorker{};

struct DispatchState : std::enable_shared_from_this<DispatchState> {
    DispatchState(std::shared_ptr<spi::WaitSetBackend> wait, DispatcherOptions options)
        : wait(std::move(wait)), options(std::move(options)) {
    }

    tl::expected<void, Error> start() {
        if (currentWorker)
            return fail(ErrorReason::kWouldDeadlock, "dispatcher cannot start from its worker");
        std::lock_guard lock(lifecycle);
        if (running.load())
            return {};
        join();
        {
            std::lock_guard errorLock(errorMutex);
            lastFatalError.reset();
        }
        joining.store(true);
        running.store(true);
        try {
            workers.reserve(options.workerCount);
            for (uint32_t i = 0; i < options.workerCount; ++i) {
                workers.emplace_back([state = shared_from_this(), i] { state->run(i); });
            }
        } catch (...) {
            requestStop();
            join();
            return fail(ErrorReason::kCapacityExceeded, "start dispatcher workers");
        }
        return {};
    }
    void requestStop() noexcept {
        running.store(false);
        wait->interrupt();
    }
    void stop(bool destroying = false) noexcept {
        if (currentWorker) {
            requestStop();
            if (destroying) {
                // A worker destroying its owner cannot join itself. The worker
                // references keep this state alive until all callbacks return.
                detachWorkers.store(true);
            }
            return;
        }
        std::lock_guard lock(lifecycle);
        requestStop();
        join();
    }
    ~DispatchState() {
        if (detachWorkers.load()) {
            for (auto& thread : workers)
                if (thread.joinable())
                    thread.detach();
        }
    }
    void join() noexcept {
        for (auto& thread : workers)
            if (thread.joinable())
                thread.join();
        workers.clear();
        joining.store(false);
    }
    void reportWorkerError(const Error& error) noexcept {
        {
            std::lock_guard lock(errorMutex);
            if (!lastFatalError)
                lastFatalError.emplace(error);
        }
        if (options.onFatalError) {
            try {
                options.onFatalError(error);
            } catch (...) {
            }
        }
        requestStop();
    }
    tl::optional<Error> fatalError() const noexcept {
        std::lock_guard lock(errorMutex);
        return lastFatalError;
    }
    void erase(const std::shared_ptr<DispatchEntry>& entry) noexcept {
        std::lock_guard lock(entriesMutex);
        if (entries.erase(entry->token))
            wait->detach(entry->token);
    }
    void detach(const std::shared_ptr<DispatchEntry>& entry, bool sync) noexcept {
        erase(entry);
        std::unique_lock lock(entry->mutex);
        entry->attached = false;
        if (entry->busy && !sync)
            return;
        entry->idle.wait(lock, [&] { return !entry->busy; });
        auto invoke = std::move(entry->invoke);
        auto onError = std::move(entry->onError);
        lock.unlock();
    }
    tl::expected<std::shared_ptr<DispatchEntry>, Error> attach(
        const std::shared_ptr<spi::Waitable>& target,
        std::function<tl::expected<void, Error>(const std::atomic<bool>&, bool&)> invoke,
        Dispatcher::ErrorHandler onError) {
        Expects(wait->backendIdentity() == target->backendIdentity());
        std::shared_ptr<DispatchEntry> entry;
        try {
            entry = std::make_shared<DispatchEntry>(target);
        } catch (const std::bad_alloc&) {
            return fail(ErrorReason::kCapacityExceeded, "allocate dispatch entry");
        }
        entry->invoke = std::move(invoke);
        entry->onError = std::move(onError);
        std::lock_guard lock(entriesMutex);
        auto token = wait->attach(entry);
        if (!token)
            return tl::make_unexpected(token.error());
        entry->token = *token;
        try {
            entries.emplace(*token, entry);
        } catch (const std::bad_alloc&) {
            wait->detach(*token);
            return fail(ErrorReason::kCapacityExceeded, "register dispatch endpoint");
        }
        return entry;
    }
    void run(uint32_t id) noexcept {
        currentWorker = this;
        try {
            auto name = options.threadNamePrefix + "-" + std::to_string(id);
            name.resize(std::min<size_t>(15, name.size()));
            pthread_setname_np(pthread_self(), name.c_str());
            execute();
        } catch (...) {
            reportWorkerError(Error(ErrorReason::kBackendFailure, "dispatcher worker failed"));
        }
        currentWorker = nullptr;
    }
    void execute() {
        std::vector<WaitToken> ready(wait->capacity());
        while (running.load()) {
            std::shared_ptr<DispatchEntry> entry;
            {
                std::lock_guard waitLock(waitMutex);
                if (!running.load())
                    break;
                auto count =
                    wait->waitInto({ready.data(), ready.size()}, Deadline::after(std::chrono::milliseconds(100)));
                if (!count) {
                    if (count.error().reason() == ErrorReason::kTimeout)
                        continue;
                    reportWorkerError(count.error());
                    break;
                }
                auto end = ready.begin() + *count;
                auto prev = std::find(ready.begin(), end, lastSelected);
                if (prev != end)
                    std::rotate(ready.begin(), prev + 1, end);
                std::lock_guard lock(entriesMutex);
                for (size_t i = 0; i < *count; ++i) {
                    auto item = entries.find(ready[i]);
                    if (item == entries.end())
                        continue;
                    auto& candidate = item->second;
                    std::lock_guard entryLock(candidate->mutex);
                    if (!running.load())
                        break;
                    if (!candidate->attached)
                        continue;
                    if (candidate->busy)
                        continue;
                    candidate->busy = true;
                    entry = candidate;
                    lastSelected = ready[i];
                    break;
                }
            }
            if (entry)
                call(entry);
        }
    }
    void call(const std::shared_ptr<DispatchEntry>& entry) noexcept {
        tl::expected<void, Error> result;
        bool delivered = false;
        try {
            result = entry->invoke(entry->attached, delivered);
        } catch (...) {
            result = fail(ErrorReason::kCallbackFailed, "dispatcher callback threw");
        }
        if (!result && entry->attached && entry->onError) {
            try {
                entry->onError(result.error());
            } catch (...) {
            }
        }
        const bool closed = !delivered && !result &&
                            (result.error().reason() == ErrorReason::kChannelClosed ||
                             result.error().reason() == ErrorReason::kAuthorizationRevoked);
        const bool retry = !delivered && !result && !closed && isRetryable(result.error().reason());
        if (closed)
            erase(entry);
        std::function<tl::expected<void, Error>(const std::atomic<bool>&, bool&)> invoke;
        Dispatcher::ErrorHandler onError;
        {
            std::lock_guard lock(entry->mutex);
            entry->busy = false;
            if (retry)
                entry->retryAt = Clock::now() + std::chrono::milliseconds(10);
            if (closed)
                entry->attached = false;
            if (!entry->attached) {
                invoke = std::move(entry->invoke);
                onError = std::move(entry->onError);
            }
        }
        entry->idle.notify_all();
        wait->interrupt();
    }

    std::shared_ptr<spi::WaitSetBackend> wait;
    DispatcherOptions options;
    std::mutex lifecycle;
    std::mutex entriesMutex;
    std::mutex waitMutex;
    mutable std::mutex errorMutex;
    tl::optional<Error> lastFatalError;
    WaitToken lastSelected;
    std::atomic<bool> running{false};
    std::atomic<bool> joining{false};
    std::atomic<bool> detachWorkers{false};
    std::unordered_map<WaitToken, std::shared_ptr<DispatchEntry>> entries;
    std::vector<std::thread> workers;
};
} // namespace rosa::direct::detail

namespace rosa::direct {
DispatchRegistration::DispatchRegistration(const std::shared_ptr<detail::DispatchState>& state,
                                           std::shared_ptr<detail::DispatchEntry> entry) noexcept
    : state_(state), entry_(std::move(entry)) {
}
DispatchRegistration& DispatchRegistration::operator=(DispatchRegistration&& other) noexcept {
    if (this != &other) {
        if (detail::currentWorker)
            detach();
        else
            (void)detachAndWait();
        state_ = std::move(other.state_);
        entry_ = std::move(other.entry_);
    }
    return *this;
}
DispatchRegistration::~DispatchRegistration() {
    if (detail::currentWorker)
        detach();
    else
        (void)detachAndWait();
}
void DispatchRegistration::detach() noexcept {
    auto entry = entry_.lock();
    auto state = state_.lock();
    if (entry && state)
        state->detach(entry, false);
}
tl::expected<void, Error> DispatchRegistration::detachAndWait() noexcept {
    if (detail::currentWorker)
        return detail::fail(ErrorReason::kWouldDeadlock);
    auto entry = entry_.lock();
    auto state = state_.lock();
    if (entry && state)
        state->detach(entry, true);
    return {};
}

Dispatcher::Dispatcher(std::shared_ptr<spi::WaitSetBackend> wait, DispatcherOptions options)
    : state_(std::make_shared<detail::DispatchState>(std::move(wait), std::move(options))) {
}
Dispatcher& Dispatcher::operator=(Dispatcher&& other) noexcept {
    if (this != &other) {
        if (state_)
            state_->stop(true);
        state_ = std::move(other.state_);
    }
    return *this;
}
Dispatcher::~Dispatcher() {
    if (state_)
        state_->stop(true);
}
tl::expected<void, Error> Dispatcher::start() {
    Expects(state_);
    return state_->start();
}
void Dispatcher::requestStop() noexcept {
    if (state_)
        state_->requestStop();
}
tl::expected<void, Error> Dispatcher::stop() noexcept {
    if (detail::currentWorker)
        return detail::fail(ErrorReason::kWouldDeadlock);
    if (state_)
        state_->stop();
    return {};
}
DispatcherState Dispatcher::state() const noexcept {
    if (state_ && state_->running.load())
        return DispatcherState::kRunning;
    if (state_ && state_->joining.load())
        return DispatcherState::kStopping;
    return DispatcherState::kStopped;
}
tl::optional<Error> Dispatcher::fatalError() const noexcept {
    return state_ ? state_->fatalError() : tl::nullopt;
}
tl::expected<DispatchRegistration, Error> Dispatcher::attachTo(const std::shared_ptr<spi::Waitable>& target,
                                                               Invoke invoke, ErrorHandler error) {
    auto entry = state_->attach(target, std::move(invoke), std::move(error));
    if (!entry)
        return tl::make_unexpected(entry.error());
    return DispatchRegistration(state_, std::move(*entry));
}
} // namespace rosa::direct
