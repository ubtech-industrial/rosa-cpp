#pragma once

#include <pthread.h>
#include <rosa/ErrorHandling.h>
#include <rosa/direct/Domain.h>
#include <rosa/direct/WaitSet.h>
#include <rosa/remote/TransportError.h>

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <string_view>
#include <thread>
#include <tl/expected.hpp>
#include <tl/optional.hpp>
#include <unordered_map>
#include <utility>
#include <vector>

namespace rosa::hardware::direct::detail {

using DirectFailure = ::rosa::ErrorInfo<::rosa::remote::TransportError>;

inline ::rosa::remote::TransportError mapDirectErrorReason(::rosa::direct::ErrorReason reason) noexcept {
    using R = ::rosa::direct::ErrorReason;
    using T = ::rosa::remote::TransportError;
    switch (reason) {
    case R::kTimeout:
    case R::kDeadlineExceeded:
        return T::kTimeout;
    case R::kPeerUnavailable:
    case R::kChannelClosed:
        return T::kDisconnected;
    case R::kCanceled:
        return T::kCanceled;
    case R::kPermissionDenied:
    case R::kUnauthenticated:
    case R::kAuthorizationRevoked:
        return T::kAccessDenied;
    case R::kLoanPoolExhausted:
    case R::kLeaseLimitReached:
    case R::kQueueFull:
    case R::kCapacityExceeded:
        return T::kOverloaded;
    case R::kInvalidName:
    case R::kInvalidConfiguration:
    case R::kLayoutMismatch:
    case R::kPayloadTooLarge:
    case R::kCorruptedPayload:
    case R::kValidationRejected:
    case R::kHistoryDisabled:
    case R::kResponseAlreadyTaken:
    case R::kWouldDeadlock:
        return T::kProtocol;
    case R::kCallbackFailed:
    case R::kBackendFailure:
    case R::kPeerFault:
        return T::kPeerFault;
    case R::kUnknown:
        return T::kUnknown;
    }
    return T::kUnknown;
}

inline DirectFailure mapDirectError(const ::rosa::direct::Error& error) {
    return DirectFailure(mapDirectErrorReason(error.reason()), error.code(), std::string(error.message()));
}

inline tl::expected<::rosa::direct::ChannelName, DirectFailure> parseDirectChannel(std::string_view name) {
    auto parsed = ::rosa::direct::ChannelName::parse(name);
    if (!parsed) {
        return tl::make_unexpected(mapDirectError(parsed.error()));
    }
    return std::move(*parsed);
}

// Shared WaitSet-backed listener loop for hardware::direct subscribers.
// Uses only the public rosa::direct::WaitSet + Subscriber::stats()->publisherOpen
// APIs so readers detect publisher closure cleanly without busy-spinning.
class DirectWaitSetLoop final : public std::enable_shared_from_this<DirectWaitSetLoop> {
   public:
    static tl::expected<std::shared_ptr<DirectWaitSetLoop>, DirectFailure> create(
        std::shared_ptr<::rosa::direct::Domain> domain) {
        ::rosa::direct::WaitSetOptions opts;
        opts.maxRegistrations = 512;
        auto ws = domain->createWaitSet(opts);
        if (!ws) {
            return tl::make_unexpected(mapDirectError(ws.error()));
        }
        auto loop = std::shared_ptr<DirectWaitSetLoop>(new DirectWaitSetLoop(std::move(domain), std::move(*ws)));
        loop->start();
        return loop;
    }

    ~DirectWaitSetLoop() noexcept {
        stop();
    }

    template <class Payload>
    tl::expected<std::function<void()>, DirectFailure> attachSubscriber(
        ::rosa::direct::Subscriber<Payload> subscriber,
        std::function<void(::rosa::direct::Sample<typename ::rosa::direct::Subscriber<Payload>::ConstView>)> onSample,
        std::function<void(const DirectFailure&)> onError) {
        auto sub = std::make_shared<::rosa::direct::Subscriber<Payload>>(std::move(subscriber));
        auto entry = std::make_shared<Entry>();
        auto notifiedDisconnected = std::make_shared<bool>(false);
        entry->pump = [sub, onSample = std::move(onSample), onError = std::move(onError),
                       notifiedDisconnected]() mutable {
            for (;;) {
                auto sample = sub->tryTake();
                if (!sample) {
                    const auto reason = sample.error().reason();
                    if (reason == ::rosa::direct::ErrorReason::kPeerUnavailable ||
                        reason == ::rosa::direct::ErrorReason::kChannelClosed) {
                        if (!*notifiedDisconnected) {
                            *notifiedDisconnected = true;
                            onError(DirectFailure(::rosa::remote::TransportError::kDisconnected));
                        }
                    } else {
                        onError(mapDirectError(sample.error()));
                    }
                    return;
                }
                if (!sample->has_value()) {
                    break;
                }
                *notifiedDisconnected = false;
                onSample(std::move(sample->value()));
            }
            auto stats = sub->stats();
            if (stats && !stats->publisherOpen) {
                if (!*notifiedDisconnected) {
                    *notifiedDisconnected = true;
                    onError(DirectFailure(::rosa::remote::TransportError::kDisconnected));
                }
            }
        };
        {
            std::lock_guard<std::mutex> lock(mutex_);
            auto reg = waitSet_.attach(*sub);
            if (!reg) {
                return tl::make_unexpected(mapDirectError(reg.error()));
            }
            entry->token = reg->token();
            entry->reg.emplace(std::move(*reg));
            entries_.emplace(entry->token, entry);
        }
        auto self = shared_from_this();
        return [self = std::move(self), entry = std::move(entry)]() mutable {
            if (self && entry) {
                self->detach(entry);
                entry.reset();
                self.reset();
            }
        };
    }

    void stop() noexcept {
        running_.store(false, std::memory_order_release);
        if (worker_.joinable()) {
            if (currentLoop() == this) {
                worker_.detach();
            } else {
                worker_.join();
            }
        }
        std::vector<std::shared_ptr<Entry>> remaining;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            for (auto& kv : entries_) {
                if (kv.second->reg) {
                    kv.second->reg->detach();
                    kv.second->reg.reset();
                }
                remaining.push_back(std::move(kv.second));
            }
            entries_.clear();
        }
        for (auto& entry : remaining) {
            std::lock_guard<std::mutex> lock(entry->cbMutex);
            entry->active = false;
            entry->pump = nullptr;
        }
    }

   private:
    struct Entry {
        ::rosa::direct::WaitToken token{};
        tl::optional<::rosa::direct::WaitRegistration> reg;
        std::mutex cbMutex;
        std::condition_variable idle;
        bool active{true};
        bool busy{false};
        std::function<void()> pump;
    };

    DirectWaitSetLoop(std::shared_ptr<::rosa::direct::Domain> domain, ::rosa::direct::WaitSet waitSet)
        : domain_(std::move(domain)), waitSet_(std::move(waitSet)) {
    }

    static DirectWaitSetLoop*& currentLoop() noexcept {
        thread_local DirectWaitSetLoop* current = nullptr;
        return current;
    }

    void start() {
        running_.store(true, std::memory_order_release);
        worker_ = std::thread([this] { run(); });
    }

    void detach(const std::shared_ptr<Entry>& entry) noexcept {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            entries_.erase(entry->token);
            if (entry->reg) {
                entry->reg->detach();
                entry->reg.reset();
            }
        }
        std::unique_lock<std::mutex> lock(entry->cbMutex);
        entry->active = false;
        if (currentLoop() == this) {
            return;
        }
        entry->idle.wait(lock, [&] { return !entry->busy; });
        auto pump = std::move(entry->pump);
        lock.unlock();
    }

    void invokeEntry(const std::shared_ptr<Entry>& entry) noexcept {
        {
            std::lock_guard<std::mutex> lock(entry->cbMutex);
            if (!entry->active || !entry->pump) {
                return;
            }
            entry->busy = true;
        }
        try {
            entry->pump();
        } catch (...) {
        }
        std::function<void()> deferredDestroy;
        {
            std::lock_guard<std::mutex> lock(entry->cbMutex);
            entry->busy = false;
            if (!entry->active) {
                deferredDestroy = std::move(entry->pump);
            }
        }
        entry->idle.notify_all();
    }

    void run() noexcept {
        currentLoop() = this;
        ::pthread_setname_np(::pthread_self(), "hw-direct-wait");
        constexpr auto kPollInterval = std::chrono::milliseconds(25);
        std::vector<::rosa::direct::WaitToken> ready(512);
        auto lastLivenessCheck = std::chrono::steady_clock::now();
        while (running_.load(std::memory_order_acquire)) {
            auto count =
                waitSet_.waitInto(gsl::span<::rosa::direct::WaitToken>(ready.data(), ready.size()), kPollInterval);
            if (count && *count > 0) {
                std::vector<std::shared_ptr<Entry>> readyEntries;
                readyEntries.reserve(*count);
                {
                    std::lock_guard<std::mutex> lock(mutex_);
                    for (size_t i = 0; i < *count; ++i) {
                        auto it = entries_.find(ready[i]);
                        if (it != entries_.end()) {
                            readyEntries.push_back(it->second);
                        }
                    }
                }
                for (const auto& entry : readyEntries) {
                    if (!running_.load(std::memory_order_acquire)) {
                        break;
                    }
                    invokeEntry(entry);
                }
            }
            const auto now = std::chrono::steady_clock::now();
            if (!count || now - lastLivenessCheck >= kPollInterval) {
                lastLivenessCheck = now;
                std::vector<std::shared_ptr<Entry>> snapshot;
                {
                    std::lock_guard<std::mutex> lock(mutex_);
                    snapshot.reserve(entries_.size());
                    for (const auto& kv : entries_) {
                        snapshot.push_back(kv.second);
                    }
                }
                for (const auto& entry : snapshot) {
                    if (!running_.load(std::memory_order_acquire)) {
                        break;
                    }
                    invokeEntry(entry);
                }
            }
        }
        currentLoop() = nullptr;
    }

    std::shared_ptr<::rosa::direct::Domain> domain_;
    ::rosa::direct::WaitSet waitSet_;
    std::mutex mutex_;
    std::unordered_map<::rosa::direct::WaitToken, std::shared_ptr<Entry>> entries_;
    std::atomic<bool> running_{false};
    std::thread worker_;
};

struct DirectRuntimeState {
    std::mutex mutex;
    std::shared_ptr<::rosa::direct::Domain> defaultDomain;
    std::shared_ptr<::rosa::direct::Domain> overrideDomain;
    std::shared_ptr<DirectWaitSetLoop> overrideWaitLoop;
};

inline DirectRuntimeState& directRuntimeState() {
    static auto* state = new DirectRuntimeState();
    return *state;
}

inline bool isDefaultDirectDomain(const ::rosa::direct::Domain* domain) noexcept {
    auto& state = directRuntimeState();
    std::lock_guard<std::mutex> lock(state.mutex);
    return state.defaultDomain != nullptr && state.defaultDomain.get() == domain;
}

// Process-wide default Domain on POSIX SHM.
// Tests can install an in-process override via ScopedDirectDomain.
inline tl::expected<std::shared_ptr<::rosa::direct::Domain>, DirectFailure> sharedDirectDomain() {
    auto& state = directRuntimeState();
    {
        std::lock_guard<std::mutex> lock(state.mutex);
        if (state.overrideDomain) {
            return state.overrideDomain;
        }
        if (state.defaultDomain) {
            return state.defaultDomain;
        }
    }
    static std::mutex initMutex;
    std::lock_guard<std::mutex> lock(initMutex);
    {
        std::lock_guard<std::mutex> stateLock(state.mutex);
        if (state.overrideDomain) {
            return state.overrideDomain;
        }
        if (state.defaultDomain) {
            return state.defaultDomain;
        }
    }
    auto opened = ::rosa::direct::Domain::open(::rosa::direct::posix_shm::makeTransport());
    if (!opened) {
        return tl::make_unexpected(mapDirectError(opened.error()));
    }
    // Immortal cache (avoid static destruction order races with background threads).
    auto created = std::shared_ptr<::rosa::direct::Domain>(new ::rosa::direct::Domain(std::move(*opened)),
                                                           [](::rosa::direct::Domain*) noexcept {});
    {
        std::lock_guard<std::mutex> stateLock(state.mutex);
        state.defaultDomain = created;
    }
    return created;
}

inline tl::expected<std::shared_ptr<DirectWaitSetLoop>, DirectFailure> sharedDirectWaitLoop() {
    auto& state = directRuntimeState();
    {
        std::lock_guard<std::mutex> lock(state.mutex);
        if (state.overrideDomain) {
            if (!state.overrideWaitLoop) {
                auto created = DirectWaitSetLoop::create(state.overrideDomain);
                if (!created) {
                    return tl::make_unexpected(created.error());
                }
                state.overrideWaitLoop = std::move(*created);
            }
            return state.overrideWaitLoop;
        }
    }
    static std::mutex initMutex;
    static std::shared_ptr<DirectWaitSetLoop> defaultWaitLoop;
    std::lock_guard<std::mutex> lock(initMutex);
    if (!defaultWaitLoop) {
        auto domain = sharedDirectDomain();
        if (!domain) {
            return tl::make_unexpected(domain.error());
        }
        auto created = DirectWaitSetLoop::create(std::move(*domain));
        if (!created) {
            return tl::make_unexpected(created.error());
        }
        defaultWaitLoop = std::move(*created);
    }
    return defaultWaitLoop;
}

// RAII test helper to route all hardware::direct Hosts & Proxies onto an isolated
// rosa::direct::Domain (e.g. inproc::makeTransport() or a test-scoped posix_shm scope).
class ScopedDirectDomain final {
   public:
    explicit ScopedDirectDomain(std::shared_ptr<::rosa::direct::Domain> domain) {
        auto& state = directRuntimeState();
        std::lock_guard<std::mutex> lock(state.mutex);
        previousDomain_ = std::move(state.overrideDomain);
        previousWaitLoop_ = std::move(state.overrideWaitLoop);
        state.overrideDomain = std::move(domain);
        state.overrideWaitLoop.reset();
    }
    ScopedDirectDomain(const ScopedDirectDomain&) = delete;
    ScopedDirectDomain& operator=(const ScopedDirectDomain&) = delete;
    ~ScopedDirectDomain() {
        std::shared_ptr<DirectWaitSetLoop> activeLoop;
        std::shared_ptr<::rosa::direct::Domain> activeDom;
        {
            auto& state = directRuntimeState();
            std::lock_guard<std::mutex> lock(state.mutex);
            activeLoop = std::move(state.overrideWaitLoop);
            activeDom = std::move(state.overrideDomain);
            state.overrideDomain = std::move(previousDomain_);
            state.overrideWaitLoop = std::move(previousWaitLoop_);
        }
        if (activeLoop) {
            activeLoop->stop();
            activeLoop.reset();
        }
        activeDom.reset();
    }

   private:
    std::shared_ptr<::rosa::direct::Domain> previousDomain_;
    std::shared_ptr<DirectWaitSetLoop> previousWaitLoop_;
};

} // namespace rosa::hardware::direct::detail
