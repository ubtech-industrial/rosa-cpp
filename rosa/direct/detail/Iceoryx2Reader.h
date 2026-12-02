#pragma once

#include <atomic>
#include <chrono>
#include <functional>
#include <iox2/iceoryx2.hpp>
#include <limits>
#include <memory>
#include <mutex>
#include <string>
#include <type_traits>
#include <utility>

#include "rosa/direct/detail/HandleFactory.h"
#include "rosa/direct/detail/ReaderCore.h"

namespace rosa::direct::detail {

// The C++ binding maps ServiceType::Ipc to ipc_threadsafe (iceoryx2 0.8
// iceoryx2-ffi/c/src/api/service.rs), so ports may be used from several
// threads; the cores below rely on that and keep locks only for their own state.
using Iceoryx2Node = ::iox2::Node<::iox2::ServiceType::Ipc>;

// Removes resources of crashed nodes so their ports stop counting as writers.
// Liveness comes from iceoryx2's file-lock node monitoring, not from PIDs.
// Scans every node under the config; see cleanupDeadIceoryx2NodesThrottled.
inline void cleanupDeadIceoryx2Nodes(const Iceoryx2Node& node) noexcept {
    (void)Iceoryx2Node::list(node.config(), [](auto state) {
        state.dead([](auto& view) { (void)view.remove_stale_resources(); });
        return ::iox2::CallbackProgression::Continue;
    });
}

// Runs the cleanup at most once per period in this process, whichever reader
// asks. Returns whether this call ran it.
inline bool cleanupDeadIceoryx2NodesThrottled(const Iceoryx2Node& node, std::chrono::nanoseconds period) noexcept {
    static std::atomic<int64_t> last{std::numeric_limits<int64_t>::min()};
    const int64_t now = std::chrono::steady_clock::now().time_since_epoch().count();
    int64_t previous = last.load(std::memory_order_relaxed);
    if (previous != std::numeric_limits<int64_t>::min() && now - previous < period.count())
        return false;
    if (!last.compare_exchange_strong(previous, now, std::memory_order_relaxed))
        return false;
    cleanupDeadIceoryx2Nodes(node);
    return true;
}

// The node every reader core of this process opens its ports on, created on
// first use and dropped with the last core (and so the last lease) holding it.
// The cache is never destroyed, so readers may still open and close during exit.
inline tl::expected<std::shared_ptr<Iceoryx2Node>, Failure<TransportError>> sharedIceoryx2ReaderNode() {
    struct Cache {
        std::mutex mutex;
        std::weak_ptr<Iceoryx2Node> node;
    };
    static auto* cache = new Cache;
    std::lock_guard<std::mutex> lock(cache->mutex);
    if (auto node = cache->node.lock())
        return node;
    auto created = ::iox2::NodeBuilder()
                       .signal_handling_mode(::iox2::SignalHandlingMode::Disabled)
                       .create<::iox2::ServiceType::Ipc>();
    if (!created.has_value())
        return tl::make_unexpected(Failure<TransportError>(TransportError::kUnavailable));
    auto node = std::make_shared<Iceoryx2Node>(std::move(created.value()));
    cache->node = node;
    return node;
}

// Read side over an iceoryx2 publish-subscribe service plus a readiness
// event. Each lease owns its native sample and retains this core, so it stays
// valid after the Reader and the service object are gone; a lease therefore
// also keeps this core's subscriber and listener counted by the service. The
// number of leases held at once is bounded by the service's
// subscriber_max_borrowed_samples.
// The mapper validates a received sample and returns the view the lease
// exposes (the payload itself or `scratch`), or nullptr to drop it.
template <class Payload, class Header, class View>
class Iceoryx2ReaderCore final : public ReaderCore<View>,
                                 public std::enable_shared_from_this<Iceoryx2ReaderCore<Payload, Header, View>> {
   public:
    using FailureType = Failure<TransportError>;
    using Service = ::iox2::PortFactoryPublishSubscribe<::iox2::ServiceType::Ipc, Payload, Header>;
    using Subscriber = ::iox2::Subscriber<::iox2::ServiceType::Ipc, Payload, Header>;
    using Sample = ::iox2::Sample<::iox2::ServiceType::Ipc, Payload, Header>;
    using EventListener = ::iox2::Listener<::iox2::ServiceType::Ipc>;
    using Mapper = std::function<const View*(const Sample& sample, View& scratch)>;

    static tl::expected<std::shared_ptr<Iceoryx2ReaderCore>, FailureType> open(const std::string& dataName,
                                                                               const std::string& readyName,
                                                                               Mapper mapper) {
        auto node = sharedIceoryx2ReaderNode();
        if (!node)
            return tl::make_unexpected(node.error());
        auto data = ::iox2::ServiceName::create(dataName.c_str());
        auto ready = ::iox2::ServiceName::create(readyName.c_str());
        if (!data.has_value() || !ready.has_value())
            return unexpected(TransportError::kInvalidArgument);
        auto core = std::shared_ptr<Iceoryx2ReaderCore>(new Iceoryx2ReaderCore(std::move(mapper)));
        core->node_ = std::move(*node);
        auto service = openService(*core->node_, data.value());
        if (!service.has_value())
            return unexpected(TransportError::kUnavailable);
        core->service_ = std::make_unique<Service>(std::move(service.value()));
        auto subscriber = core->service_->subscriber_builder().create();
        if (!subscriber.has_value())
            return unexpected(TransportError::kResourceExhausted);
        core->subscriber_ = std::make_unique<Subscriber>(std::move(subscriber.value()));
        auto event = core->node_->service_builder(ready.value()).event().open();
        if (!event.has_value())
            return unexpected(TransportError::kUnavailable);
        auto listener = event.value().listener_builder().create();
        if (!listener.has_value())
            return unexpected(TransportError::kResourceExhausted);
        core->listener_ = std::make_unique<EventListener>(std::move(listener.value()));
        return core;
    }

    tl::expected<tl::optional<Lease<View>>, FailureType> tryRead() override {
        std::unique_lock<std::mutex> lock(mutex_);
        if (closed_.load(std::memory_order_acquire))
            return unexpected(TransportError::kCancelled);
        auto received = subscriber_->receive();
        if (!received.has_value())
            return unexpected(received.error() == ::iox2::ReceiveError::ExceedsMaxBorrows
                                  ? TransportError::kResourceExhausted
                                  : TransportError::kUnavailable);
        const auto now = std::chrono::steady_clock::now();
        if (!received->has_value()) {
            if (service_->dynamic_config().number_of_publishers() == 0)
                return unexpected(TransportError::kUnavailable);
            // A crashed writer keeps counting until its stale resources are
            // removed. Only a reader idle for a whole period asks for that, and
            // the scan runs unlocked so lease releases are not held up.
            if (now - lastSampleTime_ < kCleanupPeriod)
                return tl::optional<Lease<View>>{};
            lock.unlock();
            if (cleanupDeadIceoryx2NodesThrottled(*node_, kCleanupPeriod) &&
                service_->dynamic_config().number_of_publishers() == 0)
                return unexpected(TransportError::kUnavailable);
            return tl::optional<Lease<View>>{};
        }
        lastSampleTime_ = now;
        auto context = std::make_unique<Context>(this->shared_from_this(), std::move(received->value()));
        const View* view = mapper_(context->sample, context->scratch);
        if (view == nullptr)
            return unexpected(TransportError::kInvalidArgument);
        auto lease = HandleFactory::makeLease<View>(view, context.get(), &Iceoryx2ReaderCore::release);
        context.release();
        return tl::optional<Lease<View>>(std::move(lease));
    }

    tl::expected<void, FailureType> wait(std::chrono::nanoseconds timeout) override {
        if (closed_.load(std::memory_order_acquire))
            return unexpected(TransportError::kCancelled);
        const auto nanos = std::max<int64_t>(0, timeout.count());
        auto waited = listener_->timed_wait_one(::iox2::bb::Duration::from_nanos(static_cast<uint64_t>(nanos)));
        if (!waited.has_value())
            return unexpected(TransportError::kUnavailable);
        return {};
    }

    void close() noexcept override {
        closed_.store(true, std::memory_order_release);
    }

   private:
    struct Context {
        Context(std::shared_ptr<Iceoryx2ReaderCore> owner, Sample value)
            : core(std::move(owner)), sample(std::move(value)) {
        }
        std::shared_ptr<Iceoryx2ReaderCore> core;
        Sample sample;
        View scratch{};
    };
    static constexpr auto kCleanupPeriod = std::chrono::seconds(1);

    explicit Iceoryx2ReaderCore(Mapper mapper) : mapper_(std::move(mapper)) {
    }
    static auto openService(const Iceoryx2Node& node, const ::iox2::ServiceName& name) {
        if constexpr (std::is_same<Header, void>::value)
            return node.service_builder(name).template publish_subscribe<Payload>().open();
        else
            return node.service_builder(name)
                .template publish_subscribe<Payload>()
                .template user_header<Header>()
                .open();
    }
    static tl::unexpected<FailureType> unexpected(TransportError error) {
        return tl::make_unexpected(FailureType(error));
    }
    static void release(void* raw, const View*) noexcept {
        auto* context = static_cast<Context*>(raw);
        auto core = context->core;
        std::lock_guard<std::mutex> lock(core->mutex_);
        delete context;
    }

    Mapper mapper_;
    std::shared_ptr<Iceoryx2Node> node_;
    std::unique_ptr<Service> service_;
    std::unique_ptr<Subscriber> subscriber_;
    std::unique_ptr<EventListener> listener_;
    std::mutex mutex_;
    std::atomic<bool> closed_{false};
    std::chrono::steady_clock::time_point lastSampleTime_{};
};

} // namespace rosa::direct::detail
