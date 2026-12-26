#include <poll.h>
#include <sys/epoll.h>
#include <sys/eventfd.h>
#include <sys/syscall.h>
#include <unistd.h>

#include <cerrno>
#include <cstdio>
#include <unordered_map>
#include <vector>

#include "rosa/direct/backend/Engine.h"

namespace rosa::direct::backend {
tl::expected<bool, Error> waitForFd(int fd, Deadline deadline) {
    auto duration = std::chrono::duration_cast<std::chrono::nanoseconds>(deadline.remaining());
    auto seconds = std::chrono::duration_cast<std::chrono::seconds>(duration);
    timespec timeout{seconds.count(), (duration - seconds).count()};
    pollfd event{fd, POLLIN, 0};
    const auto status = ppoll(&event, 1, &timeout, nullptr);
    if (status < 0 && errno != EINTR)
        return detail::fail(ErrorReason::kBackendFailure, errno, "wait on notification");
    if (status > 0 && !(event.revents & POLLIN))
        return detail::fail(ErrorReason::kBackendFailure, "notification descriptor failed");
    return status > 0;
}
namespace {
constexpr size_t maxWaitRegistrations = 65536;
constexpr size_t eventBatchSize = 32;
class WaitSetImpl final : public spi::WaitSetBackend {
   public:
    WaitSetImpl(std::shared_ptr<Runtime> runtime, Fd epoll, Fd control, size_t capacity)
        : runtime_(std::move(runtime)), epoll_(std::move(epoll)), control_(std::move(control)), entries_(capacity) {
        maintainScratch_.reserve(capacity);
    }
    static tl::expected<std::shared_ptr<WaitSetImpl>, Error> create(std::shared_ptr<Runtime> runtime, size_t capacity) {
        if (!capacity || capacity > maxWaitRegistrations)
            return detail::fail(ErrorReason::kCapacityExceeded, "wait set registration capacity");
        Fd epoll(epoll_create1(EPOLL_CLOEXEC));
        Fd control(eventfd(0, EFD_CLOEXEC | EFD_NONBLOCK));
        epoll_event ev{};
        ev.events = EPOLLIN;
        if (!epoll || !control || epoll_ctl(epoll.get(), EPOLL_CTL_ADD, control.get(), &ev))
            return detail::fail(ErrorReason::kBackendFailure, errno, "create wait set");
        try {
            return std::make_shared<WaitSetImpl>(std::move(runtime), std::move(epoll), std::move(control), capacity);
        } catch (const std::bad_alloc&) {
            return detail::fail(ErrorReason::kCapacityExceeded, "allocate wait set registrations");
        }
    }
    const void* backendIdentity() const noexcept override {
        return runtime_.get();
    }
    tl::expected<WaitToken, Error> attach(std::weak_ptr<spi::Waitable> weak) override {
        if (runtime_->closed.load())
            return detail::fail(ErrorReason::kChannelClosed);
        auto target = weak.lock();
        if (!target)
            return detail::fail(ErrorReason::kChannelClosed);
        auto* channel = dynamic_cast<const Channel*>(&target->notificationTarget());
        Expects(channel);
        const auto& wake = channel->wakeSource();
        WaitToken token;
        {
            std::lock_guard lock(mutex_);
            auto entry = std::find_if(entries_.begin(), entries_.end(), [](auto& e) { return e.target.expired(); });
            if (entry == entries_.end())
                return detail::fail(ErrorReason::kCapacityExceeded, "wait set is full");
            entry->watch.reset();
            const auto usedEnd = entries_.begin() + used_;
            auto shared =
                std::find_if(entries_.begin(), usedEnd, [&](auto& e) { return e.watch && e.watch->wake == wake; });
            std::shared_ptr<Watch> watch;
            if (shared != usedEnd) {
                watch = shared->watch;
            } else {
                auto driver = wake->createWaiter();
                if (!driver)
                    return tl::make_unexpected(driver.error());
                const auto id = ++sequence_;
                watch = std::make_shared<Watch>(Watch{wake, std::move(*driver), id});
                epoll_event ev{};
                ev.events = EPOLLIN;
                ev.data.u64 = id;
                if (epoll_ctl(epoll_.get(), EPOLL_CTL_ADD, watch->driver->nativeFd(), &ev))
                    return detail::fail(ErrorReason::kBackendFailure, errno, "attach notification");
                if (waiting_) {
                    watch->driver->arm();
                    watch->armed = true;
                }
            }
            token = detail::WaitTokenAccess::fromRaw(++sequence_);
            *entry = {std::move(weak), std::move(watch), token};
            used_ = std::max(used_, static_cast<size_t>(entry - entries_.begin() + 1));
        }
        signal();
        return token;
    }
    void detach(WaitToken token) noexcept override {
        {
            std::lock_guard lock(mutex_);
            for (size_t i = 0; i < used_; ++i) {
                auto& entry = entries_[i];
                if (entry.token == token) {
                    entry = {};
                    break;
                }
            }
            trim();
        }
        signal();
    }
    size_t capacity() const noexcept override {
        return entries_.size();
    }
    size_t attachedCount() const noexcept override {
        std::lock_guard lock(mutex_);
        return std::count_if(entries_.begin(), entries_.begin() + used_,
                             [](const auto& entry) { return !entry.target.expired(); });
    }
    void interrupt() noexcept override {
        interrupted_.store(true, std::memory_order_release);
        signal();
    }
    tl::expected<size_t, Error> waitInto(gsl::span<WaitToken> ready, Deadline deadline) override {
        std::unique_lock waiting(waitMutex_, std::try_to_lock);
        Expects(waiting.owns_lock());
        struct Armed {
            WaitSetImpl& set;
            explicit Armed(WaitSetImpl& set) : set(set) {
                set.arm(true);
            }
            ~Armed() {
                set.arm(false);
            }
        } armed(*this);
        for (;;) {
            if (runtime_->closed.load(std::memory_order_acquire))
                return detail::fail(ErrorReason::kChannelClosed);
            if (interrupted_.exchange(false, std::memory_order_acq_rel))
                return size_t{};
            size_t count = 0;
            auto next = deadline.timePoint();
            if (runtime_->isIpc()) {
                maintainScratch_.clear();
                {
                    std::lock_guard lock(mutex_);
                    for (size_t i = 0; i < used_; ++i) {
                        if (auto target = entries_[i].target.lock())
                            maintainScratch_.push_back(std::move(target));
                    }
                }
                for (auto& target : maintainScratch_)
                    target->maintain();
                maintainScratch_.clear();
            }
            {
                std::lock_guard lock(mutex_);
                size_t scanned = 0;
                for (; scanned < used_ && count < ready.size(); ++scanned) {
                    auto& entry = entries_[(cursor_ + scanned) % used_];
                    if (auto target = entry.target.lock()) {
                        if (target->isReady())
                            ready[count++] = entry.token;
                        else
                            next = std::min(next, target->readinessDeadline().timePoint());
                    } else if (entry.watch) {
                        entry = {};
                    }
                }
                cursor_ += scanned;
                trim();
            }
            if (count)
                return count;
            if (deadline.isExpired())
                return detail::fail(ErrorReason::kTimeout);
            if (runtime_->isIpc())
                next = std::min(next, Deadline::after(maintenanceInterval).timePoint());
            auto drained = waitAndDrain(Deadline::at(next));
            if (!drained)
                return tl::make_unexpected(drained.error());
        }
    }

   private:
    struct Watch {
        std::shared_ptr<WakeSource> wake;
        std::unique_ptr<WaitDriver> driver;
        uint64_t id;
        bool armed{};
    };
    struct Entry {
        std::weak_ptr<spi::Waitable> target;
        std::shared_ptr<Watch> watch;
        WaitToken token;
    };
    void signal() noexcept {
        const uint64_t one = 1;
        ssize_t written;
        do {
            written = ::write(control_.get(), &one, sizeof(one));
        } while (written < 0 && errno == EINTR);
    }
    void trim() noexcept {
        while (used_ && !entries_[used_ - 1].watch)
            --used_;
        cursor_ = used_ ? cursor_ % used_ : 0;
    }
    void arm(bool enable) noexcept {
        std::lock_guard lock(mutex_);
        waiting_ = enable;
        for (size_t i = 0; i < used_; ++i) {
            const auto& watch = entries_[i].watch;
            if (!watch || watch->armed == enable)
                continue;
            if (enable)
                watch->driver->arm();
            else
                watch->driver->disarm();
            watch->armed = enable;
        }
    }
    tl::expected<void, Error> waitAndDrain(Deadline deadline) {
        std::array<epoll_event, eventBatchSize> events{};
        int count = -1;
        errno = ENOSYS;
#ifdef SYS_epoll_pwait2
        static std::atomic<bool> supportsPreciseWait{true};
        if (supportsPreciseWait.load(std::memory_order_relaxed)) {
            const auto duration = std::chrono::duration_cast<std::chrono::nanoseconds>(deadline.remaining());
            const auto seconds = std::chrono::duration_cast<std::chrono::seconds>(duration);
            const timespec timeout{seconds.count(), (duration - seconds).count()};
            count = syscall(SYS_epoll_pwait2, epoll_.get(), events.data(), static_cast<int>(events.size()), &timeout,
                            nullptr, sizeof(uint64_t));
            if (count < 0 && errno == ENOSYS)
                supportsPreciseWait.store(false, std::memory_order_relaxed);
        }
#endif
        if (count < 0 && errno == ENOSYS) {
            auto ready = waitForFd(epoll_.get(), deadline);
            if (!ready)
                return tl::make_unexpected(ready.error());
            if (!*ready)
                return {};
            count = epoll_wait(epoll_.get(), events.data(), events.size(), 0);
        }
        if (count < 0) {
            if (errno == EINTR)
                return {};
            return detail::fail(ErrorReason::kBackendFailure, errno, "read wait set");
        }
        std::lock_guard lock(mutex_);
        for (int i = 0; i < count; ++i) {
            const uint64_t id = events[i].data.u64;
            if (!id) {
                uint64_t value;
                const auto received = ::read(control_.get(), &value, sizeof(value));
                static_cast<void>(received);
                continue;
            }
            const auto usedEnd = entries_.begin() + used_;
            auto entry =
                std::find_if(entries_.begin(), usedEnd, [id](auto& e) { return e.watch && e.watch->id == id; });
            if (entry == usedEnd)
                continue;
            auto status = entry->watch->driver->drain();
            if (!status)
                return status;
        }
        return {};
    }
    std::shared_ptr<Runtime> runtime_;
    Fd epoll_;
    Fd control_;
    std::vector<Entry> entries_;
    std::vector<std::shared_ptr<spi::Waitable>> maintainScratch_;
    mutable std::mutex mutex_;
    std::mutex waitMutex_;
    std::atomic<bool> interrupted_{false};
    bool waiting_{};
    size_t cursor_{};
    size_t used_{};
    uint64_t sequence_{};
};

class Backend final : public spi::TransportBackend {
   public:
    Backend(std::string_view name, std::string scope, WakeFactory factory, TransportMode mode)
        : name_(name), scope_(std::move(scope)), factory_(factory), mode_(mode) {
    }
    std::string_view name() const noexcept override {
        return name_;
    }
    tl::expected<void, Error> claim(const DomainOptions& options) noexcept override {
        try {
            std::lock_guard lock(mutex_);
            if (runtime_)
                return detail::fail(ErrorReason::kBackendFailure, "backend instance was already claimed");
            if (mode_ == TransportMode::CrossProcess && !ScopeName::parse(scope_))
                return detail::fail(ErrorReason::kInvalidName, "invalid IPC scope");
            const auto key = std::string(name_) + "-" + namespaceKey(scope_);
            runtime_ = std::make_shared<Runtime>(key, mode_);
            runtime_->defaults = options;
            return {};
        } catch (const std::bad_alloc&) {
            return detail::fail(ErrorReason::kCapacityExceeded, "initialize domain");
        } catch (...) {
            return detail::fail(ErrorReason::kCallbackFailed);
        }
    }
    tl::expected<std::shared_ptr<spi::PublisherBackend>, Error> openPublisher(const ChannelName& name,
                                                                              const spi::LayoutSpec& layout,
                                                                              const TopicOptions& options) override {
        return open(name, topicSpec(layout, options),
                    [&](auto runtime, auto region) { return makePublisher(runtime, region, options); });
    }
    tl::expected<std::shared_ptr<spi::SubscriberBackend>, Error> openSubscriber(
        const ChannelName& name, const spi::LayoutSpec& layout, const SubscriberOptions& options) override {
        Expects(options.historyReplay == HistoryReplay::kNone || options.historyReplay == HistoryReplay::kRetained);
        return open(
            name, topicAttachSpec(layout),
            [&](auto runtime, auto region) { return makeSubscriber(std::move(runtime), std::move(region), options); },
            ChannelOpen::Attach);
    }
    tl::expected<std::shared_ptr<spi::ClientBackend>, Error> openClient(const ChannelName& name,
                                                                        const spi::LayoutSpec& req,
                                                                        const spi::LayoutSpec& rep,
                                                                        const ClientOptions& options) override {
        return open(
            name, rpcAttachSpec(req, rep),
            [&](auto runtime, auto region) { return makeClient(runtime, region, options); }, ChannelOpen::Attach);
    }
    tl::expected<std::shared_ptr<spi::ServerBackend>, Error> openServer(const ChannelName& name,
                                                                        const spi::LayoutSpec& req,
                                                                        const spi::LayoutSpec& rep,
                                                                        const RpcOptions& options) override {
        return open(name, rpcSpec(req, rep, options),
                    [&](auto runtime, auto region) { return makeServer(runtime, region, options); });
    }
    tl::expected<std::shared_ptr<spi::WaitSetBackend>, Error> createWaitSet(const WaitSetOptions& options) override {
        std::lock_guard lock(mutex_);
        Expects(runtime_);
        if (runtime_->closed.load())
            return detail::fail(ErrorReason::kChannelClosed);
        auto wait = WaitSetImpl::create(runtime_, options.maxRegistrations);
        if (!wait)
            return tl::make_unexpected(wait.error());
        waits_.erase(std::remove_if(waits_.begin(), waits_.end(), [](const auto& entry) { return entry.expired(); }),
                     waits_.end());
        waits_.push_back(*wait);
        return std::move(*wait);
    }
    void close() noexcept override {
        std::vector<EndpointRegistration> endpoints;
        {
            std::lock_guard lock(mutex_);
            if (!runtime_ || runtime_->closed.exchange(true))
                return;
            endpoints.swap(endpoints_);
            for (auto& weak : waits_)
                if (auto wait = weak.lock())
                    wait->interrupt();
            waits_.clear();
        }
        for (auto& endpoint : endpoints)
            endpoint.close();
    }

   private:
    struct EndpointRegistration {
        std::weak_ptr<void> target;
        void (*closeEndpoint)(const std::weak_ptr<void>&);
        void close() const noexcept {
            closeEndpoint(target);
        }
    };
    static Spec topicSpec(spi::LayoutSpec layout, const TopicOptions& options) {
        Spec result{};
        result.request = layout;
        result.readers = options.maxSubscribers;
        result.queue = options.queueDepth;
        result.history = options.historyDepth;
        result.leases = options.maxLeasesPerSubscriber;
        result.loans = options.maxLoans;
        result.overflow = options.overflowPolicy;
        return result;
    }
    static Spec topicAttachSpec(spi::LayoutSpec layout) {
        Spec result{};
        result.request = layout;
        return result;
    }
    static Spec rpcSpec(spi::LayoutSpec request, spi::LayoutSpec response, const RpcOptions& options) {
        Spec result{};
        result.rpc = true;
        result.request = request;
        result.response = response;
        result.clients = options.maxClients;
        result.inFlight = options.maxInFlightPerClient;
        return result;
    }
    static Spec rpcAttachSpec(spi::LayoutSpec request, spi::LayoutSpec response) {
        Spec result{};
        result.rpc = true;
        result.request = request;
        result.response = response;
        return result;
    }
    template <class Factory>
    auto open(const ChannelName& name, Spec spec, Factory factory, ChannelOpen mode = ChannelOpen::Declare)
        -> std::invoke_result_t<Factory, std::shared_ptr<Runtime>, std::shared_ptr<Region>> {
        std::unique_lock lock(mutex_);
        Expects(runtime_);
        if (runtime_->closed.load())
            return detail::fail(ErrorReason::kChannelClosed);
        auto text = std::string(name.view());
        std::copy(text.begin(), text.end(), spec.name);
        auto fullKey = "/rd-data-" + runtime_->key + "-" + namespaceKey(text);
        try {
            auto found = channels_.find(text);
            auto region = found == channels_.end() ? std::shared_ptr<Region>{} : found->second.lock();
            if (region) {
                if (!region->matches(spec, mode))
                    return detail::fail(ErrorReason::kLayoutMismatch, "channel options or schema differ");
                region->maintain(MaintenanceMode::Forced);
            } else {
                auto mapped = Region::open(fullKey, spec, mode_, mode);
                if (!mapped)
                    return tl::make_unexpected(mapped.error());
                region = std::move(*mapped);
                auto wake = factory_(runtime_->key + "-" + namespaceKey(text));
                if (!wake)
                    return tl::make_unexpected(wake.error());
                const size_t handles = region->spec().rpc
                                           ? 4 * region->slots()
                                           : region->spec().readers * region->spec().leases + region->spec().loans;
                region->resources = std::make_shared<ChannelResources>(std::move(*wake), handles);
                channels_.insert_or_assign(text, region);
            }
            lock.unlock();
            auto endpoint = factory(runtime_, std::move(region));
            lock.lock();
            if (runtime_->closed.load()) {
                lock.unlock();
                return detail::fail(ErrorReason::kChannelClosed);
            }
            if (!endpoint)
                return endpoint;
            using Endpoint = typename std::decay_t<decltype(*endpoint)>::element_type;
            endpoints_.erase(std::remove_if(endpoints_.begin(), endpoints_.end(),
                                            [](const auto& entry) { return entry.target.expired(); }),
                             endpoints_.end());
            endpoints_.push_back({*endpoint, [](const std::weak_ptr<void>& weak) {
                                      if (auto locked = weak.lock())
                                          std::static_pointer_cast<Endpoint>(locked)->close();
                                  }});
            return endpoint;
        } catch (const std::bad_alloc&) {
            return detail::fail(ErrorReason::kCapacityExceeded, "open endpoint");
        }
    }
    std::string_view name_;
    std::string scope_;
    WakeFactory factory_;
    TransportMode mode_;
    std::mutex mutex_;
    std::shared_ptr<Runtime> runtime_;
    std::unordered_map<std::string, std::weak_ptr<Region>> channels_;
    std::vector<EndpointRegistration> endpoints_;
    std::vector<std::weak_ptr<WaitSetImpl>> waits_;
};
} // namespace
std::string namespaceKey(std::string_view name) {
    uint64_t a = 14695981039346656037ULL;
    uint64_t b = 0x6a09e667f3bcc909ULL;
    for (unsigned char c : name) {
        a = (a ^ c) * 1099511628211ULL;
        b = (b ^ c) * 0x9e3779b185ebca87ULL;
    }
    char key[33];
    std::snprintf(key, sizeof(key), "%016llx%016llx", static_cast<unsigned long long>(a),
                  static_cast<unsigned long long>(b));
    return key;
}
std::shared_ptr<spi::TransportBackend> makeBackend(std::string_view name, std::string scope, WakeFactory factory,
                                                   TransportMode mode) {
    return std::make_shared<Backend>(name, std::move(scope), factory, mode);
}
} // namespace rosa::direct::backend
