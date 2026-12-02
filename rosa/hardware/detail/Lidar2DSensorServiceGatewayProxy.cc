// Lidar transport dispatch is maintained here until ts2x supports direct bindings.
#include "rosa/hardware/detail/Lidar2DSensorServiceGatewayProxy.h"

#include <grpcpp/create_channel.h>
#include <grpcpp/security/credentials.h>
#include <grpcpp/support/channel_arguments.h>
#include <rosa/context/detail/Aggregation.h>
#include <rosa/context/detail/ContextRuntime.h>
#include <rosa/context/detail/EndpointRouting.h>
#include <rosa/context/detail/ServiceGateway.h>
#include <rosa/detail/GrpcClientTransport.h>
#include <rosa/hardware/detail/HardwareRemoteRuntime.h>
#include <unistd.h>

#include <array>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <type_traits>
#include <utility>
#include <vector>

#include "rosa/detail/GrpcCallTrace.h"
#include "rosa/hardware/detail/Lidar2DSensorServiceGrpcProxy.h"

namespace rosa::hardware::detail {
namespace {

using GatewayFailure = ::rosa::context::ServiceGatewayFailure;
using Proxy = ::rosa::hardware::Lidar2DSensorService;

// The per-endpoint channel the facade validates and opens; the discovery
// gateway calls it for whichever endpoint it selects.
::tl::expected<::std::shared_ptr<Proxy>, GatewayFailure> createProxy(
    const ::std::shared_ptr<::rosa::detail::GrpcClientTransport>& transport,
    const ::std::shared_ptr<::rosa::hardware::detail::RemoteRuntime>& runtime,
    const ::rosa::service::Endpoint& endpoint) {
    if (endpoint.kind != ::rosa::service::EndpointKind::kGrpc || !endpoint.grpc ||
        endpoint.grpc->serviceFqn != ::rosa::hardware::kLidar2DSensorServiceGrpcServiceFqn ||
        endpoint.grpc->host.empty() || endpoint.grpc->port == 0) {
        return ::tl::make_unexpected(GatewayFailure(::rosa::context::ServiceGatewayError::kInternal, 0,
                                                    "Lidar2DSensorService Registry endpoint is invalid"));
    }
    const auto& locator = *endpoint.grpc;
    const auto target = locator.host.find(':') == ::std::string::npos
                            ? locator.host + ":" + ::std::to_string(locator.port)
                            : "[" + locator.host + "]:" + ::std::to_string(locator.port);
    ::grpc::ChannelArguments channelArguments;
    channelArguments.SetInt(GRPC_ARG_ENABLE_HTTP_PROXY, 0);
    auto channel =
        ::rosa::detail::createTracedGrpcChannel(target, ::grpc::InsecureChannelCredentials(), channelArguments);
    return ::std::make_shared<::rosa::hardware::detail::Lidar2DSensorServiceGrpcProxy>(::std::move(channel), runtime);
}

// The failure the gateway raises a task with, spelled on the envelope the
// invocation it failed declares: a discovery failure is a transport
// failure, because the model guarantees every envelope carries
// TransportError.
template <typename Result>
typename Result::error_type mapGatewayFailure(const GatewayFailure& failure) {
    return ::rosa::context::makeEnvelopeFailure<typename Result::error_type>(failure);
}

} // namespace

struct Lidar2DSensorServiceGatewayProxy::Impl {
    explicit Impl(::std::shared_ptr<::rosa::context::detail::ContextRuntime> runtime, ::rosa::service::ServiceKey key,
                  ::rosa::context::ServiceSelector selector)
        : contextRuntime(::std::move(runtime)),
          gateway(contextRuntime->gateway()),
          serviceKey(::std::move(key)),
          selector(::std::move(selector)),
          transport(::std::make_shared<::rosa::detail::GrpcClientTransport>()),
          runtime(transport->makeRuntime<::rosa::hardware::detail::RemoteRuntime>()) {
    }

    ::std::shared_ptr<::rosa::context::detail::ContextRuntime> contextRuntime;
    ::std::shared_ptr<::rosa::context::ServiceGateway> gateway;
    ::rosa::service::ServiceKey serviceKey;
    ::rosa::context::ServiceSelector selector;
    ::std::shared_ptr<::rosa::detail::GrpcClientTransport> transport;
    ::std::shared_ptr<::rosa::hardware::detail::RemoteRuntime> runtime;

    // The endpoint proxy the interface's capabilities share: the first
    // subscriber resolves it (synchronously, the way discovery callers
    // do), later subscribers reuse it, and the facade drops it with it.
    ::std::shared_ptr<Proxy> capabilityProxy() const {
        ::std::lock_guard<::std::mutex> lock(capabilityMutex);
        if (!capabilityProxy_) {
            auto resolved =
                gateway
                    ->resolveOne<Proxy>(
                        serviceKey,
                        [transport = transport, runtime = runtime](const ::rosa::service::Endpoint& endpoint) {
                            return createProxy(transport, runtime, endpoint);
                        },
                        selector)
                    .get();
            if (!resolved) {
                return {};
            }
            capabilityProxy_ = ::std::move(*resolved);
        }
        return capabilityProxy_;
    }

    mutable ::std::mutex capabilityMutex;
    mutable ::std::shared_ptr<Proxy> capabilityProxy_;
};

Lidar2DSensorServiceGatewayProxy::Lidar2DSensorServiceGatewayProxy(
    ::std::shared_ptr<::rosa::context::detail::ContextRuntime> runtime, ::rosa::service::ServiceKey key,
    ::rosa::context::ServiceSelector selector)
    : impl_(::std::make_unique<Impl>(::std::move(runtime), ::std::move(key), ::std::move(selector))) {
}

Lidar2DSensorServiceGatewayProxy::~Lidar2DSensorServiceGatewayProxy() = default;

template <typename Invocation, typename Policy = ::rosa::context::detail::Single>
auto invokeOne(const ::std::unique_ptr<Lidar2DSensorServiceGatewayProxy::Impl>& impl, Invocation invocation,
               Policy policy = {}) {
    using Result = typename ::std::decay_t<decltype(invocation(::std::declval<Proxy&>()))>::result_type;
    const auto transport = impl->transport;
    const auto runtime = impl->runtime;
    const auto proxyFactory = [transport, runtime = impl->runtime](const ::rosa::service::Endpoint& endpoint) {
        return createProxy(transport, runtime, endpoint);
    };
    return impl->gateway->invoke<Proxy>(
        impl->serviceKey, proxyFactory, ::std::move(invocation), ::std::move(policy),
        [](const GatewayFailure& failure) { return mapGatewayFailure<Result>(failure); }, impl->selector);
}

::async::task<
    ::tl::expected<::std::vector<::rosa::hardware::Lidar2DDeviceInfo>, ::rosa::Failure<::rosa::TransportError>>>
Lidar2DSensorServiceGatewayProxy::listSensors() {
    return invokeOne(
        impl_, [](Proxy& proxy) mutable { return proxy.listSensors(); }, ::rosa::context::detail::Single{});
}

::async::task<::tl::expected<::std::vector<::std::string>, ::rosa::Failure<::rosa::TransportError>>>
Lidar2DSensorServiceGatewayProxy::listSensorIds() {
    return invokeOne(
        impl_, [](Proxy& proxy) mutable { return proxy.listSensorIds(); }, ::rosa::context::detail::Single{});
}

::async::task<
    ::tl::expected<::tl::optional<::rosa::hardware::Lidar2DDeviceInfo>, ::rosa::Failure<::rosa::TransportError>>>
Lidar2DSensorServiceGatewayProxy::getDeviceInfo(::std::string sensorId) {
    return invokeOne(
        impl_,
        [sensorId = ::std::move(sensorId)](Proxy& proxy) mutable { return proxy.getDeviceInfo(::std::move(sensorId)); },
        ::rosa::context::detail::Single{});
}

::async::task<::tl::expected<void, ::rosa::Failure<::rosa::hardware::ScanControlError, ::rosa::TransportError>>>
Lidar2DSensorServiceGatewayProxy::startScanning(::std::string sensorId) {
    // Explicit BroadcastAllSuccess: one business call fans out to every
    // matched provider. The argument is captured by value and copied per
    // target, so the second provider never receives a moved-from sensor id.
    return invokeOne(
        impl_, [sensorId](Proxy& proxy) { return proxy.startScanning(sensorId); },
        ::rosa::context::detail::BroadcastAllSuccess{});
}

::async::task<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>>
Lidar2DSensorServiceGatewayProxy::stopScanning(::std::string sensorId) {
    return invokeOne(impl_, [sensorId = ::std::move(sensorId)](Proxy& proxy) mutable {
        return proxy.stopScanning(::std::move(sensorId));
    });
}

::async::task<::tl::expected<void, ::rosa::Failure<::rosa::hardware::ScanFrequencyError, ::rosa::TransportError>>>
Lidar2DSensorServiceGatewayProxy::setScanFrequency(::std::string sensorId, double frequencyHz) {
    return invokeOne(impl_,
                     [sensorId = ::std::move(sensorId), frequencyHz = ::std::move(frequencyHz)](Proxy& proxy) mutable {
                         return proxy.setScanFrequency(::std::move(sensorId), ::std::move(frequencyHz));
                     });
}

::async::task<::tl::expected<::tl::optional<::rosa::hardware::LaserScan>, ::rosa::Failure<::rosa::TransportError>>>
Lidar2DSensorServiceGatewayProxy::getLatestScan(::std::string sensorId) {
    return invokeOne(
        impl_,
        [sensorId = ::std::move(sensorId)](Proxy& proxy) mutable { return proxy.getLatestScan(::std::move(sensorId)); },
        ::rosa::context::detail::Single{});
}

::rosa::EventStream<::rosa::hardware::LaserScan, ::rosa::Issue<::rosa::TransportError>>
Lidar2DSensorServiceGatewayProxy::subscribeScans(::std::string sensorId) {
    const auto proxy = impl_->capabilityProxy();
    if (!proxy) {
        return {};
    }
    return proxy->subscribeScans(::std::move(sensorId));
}

::rosa::StateView<::rosa::hardware::Lidar2DStatus, ::rosa::Issue<::rosa::TransportError>>
Lidar2DSensorServiceGatewayProxy::observeStatus(::std::string sensorId) {
    const auto proxy = impl_->capabilityProxy();
    if (!proxy) {
        return {};
    }
    return proxy->observeStatus(::std::move(sensorId));
}

} // namespace rosa::hardware::detail
