#include <iox2/iceoryx2.hpp>
#include <mutex>
#include <tl/optional.hpp>

#include "rosa/direct/Transport.h"
#include "rosa/direct/backend/Backend.h"

namespace rosa::direct::posix_shm {
namespace {
constexpr auto ipc = iox2::ServiceType::Ipc;
using Node = iox2::Node<ipc>;
using Service = iox2::PortFactoryEvent<ipc>;
struct NodeOwner {
    explicit NodeOwner(Node node) : node(std::move(node)) {
    }
    Node node;
    std::mutex mutex;
};

class IceoryxWake final : public backend::WakeSource {
    class Driver final : public backend::WaitDriver {
       public:
        Driver(iox2::Listener<ipc> listener, iox2::WaitSet<ipc> waitSet)
            : listener_(std::move(listener)), wait_(std::move(waitSet)) {
        }
        tl::expected<void, Error> initialize() {
            auto guard = wait_.attach_notification(listener_);
            if (!guard.has_value())
                return ::rosa::direct::detail::fail(ErrorReason::kBackendFailure, "attach Iceoryx2 listener");
            guard_.emplace(std::move(guard.value()));
            return {};
        }
        int nativeFd() const noexcept override {
            return listener_.file_descriptor().unsafe_native_handle();
        }
        tl::expected<void, Error> drain() override {
            auto status = listener_.try_wait([](iox2::EventActivation) {});
            if (!status.has_value())
                return ::rosa::direct::detail::fail(ErrorReason::kBackendFailure, "drain Iceoryx2 event");
            return {};
        }
        tl::expected<void, Error> wait(Deadline deadline) override {
            const auto nanos = std::chrono::duration_cast<std::chrono::nanoseconds>(deadline.remaining()).count();
            bool drained = true;
            auto status = wait_.wait_and_process_once_with_timeout(
                [&](iox2::WaitSetAttachmentId<ipc>) {
                    drained = listener_.try_wait([](iox2::EventActivation) {}).has_value();
                    return iox2::CallbackProgression::Continue;
                },
                iox2::bb::Duration::from_nanos(static_cast<uint64_t>(nanos)));
            if (!status.has_value() || !drained)
                return ::rosa::direct::detail::fail(ErrorReason::kBackendFailure, "wait on Iceoryx2 event");
            return {};
        }

       private:
        iox2::Listener<ipc> listener_;
        iox2::WaitSet<ipc> wait_;
        tl::optional<iox2::WaitSetGuard<ipc>> guard_;
    };

   public:
    static tl::expected<std::shared_ptr<backend::WakeSource>, Error> create(const std::string& key,
                                                                            std::shared_ptr<NodeOwner>& node) {
        if (!node) {
            auto created = iox2::NodeBuilder().signal_handling_mode(iox2::SignalHandlingMode::Disabled).create<ipc>();
            if (!created.has_value())
                return ::rosa::direct::detail::fail(ErrorReason::kBackendFailure, "create Iceoryx2 IPC node");
            static_cast<void>(created.value().try_cleanup_dead_nodes());
            node = std::make_shared<NodeOwner>(std::move(created.value()));
        }
        std::lock_guard lock(node->mutex);
        auto name = iox2::ServiceName::create(("rosa-direct/" + key).c_str());
        if (!name.has_value())
            return ::rosa::direct::detail::fail(ErrorReason::kBackendFailure, "name Iceoryx2 event service");
        auto open = [&] {
            return node->node.service_builder(name.value())
                .event()
                .max_nodes(64)
                .max_notifiers(64)
                .max_listeners(128)
                .event_id_max_value(0)
                .open_or_create();
        };
        auto service = open();
        if (!service.has_value()) {
            static_cast<void>(node->node.try_cleanup_dead_nodes());
            service = open();
        }
        if (!service.has_value())
            return ::rosa::direct::detail::fail(ErrorReason::kBackendFailure, "open Iceoryx2 event service");
        auto notifier = service.value().notifier_builder().create();
        if (!notifier.has_value()) {
            static_cast<void>(node->node.try_cleanup_dead_nodes());
            notifier = service.value().notifier_builder().create();
        }
        if (!notifier.has_value())
            return ::rosa::direct::detail::fail(ErrorReason::kCapacityExceeded, "create Iceoryx2 notifier");
        return std::shared_ptr<backend::WakeSource>(
            new IceoryxWake(node, std::move(service.value()), std::move(notifier.value())));
    }
    void notify() noexcept override {
        std::lock_guard lock(mutex_);
        // This is a live service view, not a cached count. A newly attached
        // listener checks channel readiness again before blocking.
        if (config_.number_of_listeners() != 0)
            static_cast<void>(notifier_.notify());
    }
    tl::expected<std::unique_ptr<backend::WaitDriver>, Error> createWaiter() override {
        std::lock_guard lock(mutex_);
        auto listener = service_.listener_builder().create();
        if (!listener.has_value()) {
            std::lock_guard nodeLock(node_->mutex);
            static_cast<void>(node_->node.try_cleanup_dead_nodes());
            listener = service_.listener_builder().create();
        }
        auto wait = iox2::WaitSetBuilder().signal_handling_mode(iox2::SignalHandlingMode::Disabled).create<ipc>();
        if (!listener.has_value() || !wait.has_value())
            return ::rosa::direct::detail::fail(ErrorReason::kCapacityExceeded, "create Iceoryx2 wait set");
        auto driver = std::make_unique<Driver>(std::move(listener.value()), std::move(wait.value()));
        auto initialized = driver->initialize();
        if (!initialized)
            return tl::make_unexpected(initialized.error());
        return driver;
    }

   private:
    IceoryxWake(std::shared_ptr<NodeOwner> node, Service service, iox2::Notifier<ipc> notifier)
        : node_(std::move(node)), service_(std::move(service)), notifier_(std::move(notifier)) {
    }
    std::shared_ptr<NodeOwner> node_;
    Service service_;
    iox2::DynamicConfigEvent config_ = service_.dynamic_config();
    iox2::Notifier<ipc> notifier_;
    std::mutex mutex_;
};
} // namespace
Transport makeIceoryx2EventsTransport(ScopeName scope) {
    return spi::makeTransport(backend::makeBackend(
        "posix_shm_iceoryx2_events", std::string(scope.view()),
        [node = std::shared_ptr<NodeOwner>{}](const auto& key) mutable { return IceoryxWake::create(key, node); },
        backend::TransportMode::CrossProcess));
}
} // namespace rosa::direct::posix_shm
