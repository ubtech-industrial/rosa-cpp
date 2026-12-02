// IMU transport dispatch is maintained here until ts2x supports direct bindings.
#include "rosa/hardware/detail/ImuSensorServiceGatewayProxy.h"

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
#include "rosa/hardware/detail/ImuSensorServiceGrpcProxy.h"

namespace rosa::hardware::detail {
namespace {

using GatewayFailure = ::rosa::context::ServiceGatewayFailure;
using Proxy = ::rosa::hardware::ImuSensorService;

// The per-endpoint channel the facade validates and opens; the discovery
// gateway calls it for whichever endpoint it selects.
::tl::expected<::std::shared_ptr<Proxy>, GatewayFailure> createProxy(
    const ::std::shared_ptr<::rosa::detail::GrpcClientTransport>& transport,
    const ::std::shared_ptr<::rosa::hardware::detail::RemoteRuntime>& runtime,
    const ::rosa::service::Endpoint& endpoint) {
    if (endpoint.kind != ::rosa::service::EndpointKind::kGrpc || !endpoint.grpc ||
        endpoint.grpc->serviceFqn != ::rosa::hardware::kImuSensorServiceGrpcServiceFqn || endpoint.grpc->host.empty() ||
        endpoint.grpc->port == 0) {
        return ::tl::make_unexpected(GatewayFailure(::rosa::context::ServiceGatewayError::kInternal, 0,
                                                    "ImuSensorService Registry endpoint is invalid"));
    }
    const auto& locator = *endpoint.grpc;
    const auto target = locator.host.find(':') == ::std::string::npos
                            ? locator.host + ":" + ::std::to_string(locator.port)
                            : "[" + locator.host + "]:" + ::std::to_string(locator.port);
    ::grpc::ChannelArguments channelArguments;
    channelArguments.SetInt(GRPC_ARG_ENABLE_HTTP_PROXY, 0);
    auto channel =
        ::rosa::detail::createTracedGrpcChannel(target, ::grpc::InsecureChannelCredentials(), channelArguments);
    return ::std::make_shared<::rosa::hardware::detail::ImuSensorServiceGrpcProxy>(::std::move(channel), runtime);
}

// The failure the gateway raises a task with, spelled on the envelope the
// invocation it failed declares: a discovery failure is a transport
// failure, because the model guarantees every envelope carries
// TransportError.
template <typename Result>
typename Result::error_type mapGatewayFailure(const GatewayFailure& failure) {
    const auto transportReason = failure.visit([](const auto reason) -> ::rosa::TransportError {
        using Reason = ::std::decay_t<decltype(reason)>;
        if constexpr (::std::is_same_v<Reason, ::rosa::context::ServiceGatewayError>) {
            switch (reason) {
            case ::rosa::context::ServiceGatewayError::kNotFound:
                return ::rosa::TransportError::kNotFound;
            case ::rosa::context::ServiceGatewayError::kUnavailable:
                return ::rosa::TransportError::kUnavailable;
            case ::rosa::context::ServiceGatewayError::kInternal:
                return ::rosa::TransportError::kInternal;
            }
        }
        return ::rosa::TransportError::kInternal;
    });
    return typename Result::error_type(transportReason, failure.code(), failure.message());
}

} // namespace

struct ImuSensorServiceGatewayProxy::Impl {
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

ImuSensorServiceGatewayProxy::ImuSensorServiceGatewayProxy(
    ::std::shared_ptr<::rosa::context::detail::ContextRuntime> runtime, ::rosa::service::ServiceKey key,
    ::rosa::context::ServiceSelector selector)
    : impl_(::std::make_unique<Impl>(::std::move(runtime), ::std::move(key), ::std::move(selector))) {
}

ImuSensorServiceGatewayProxy::~ImuSensorServiceGatewayProxy() = default;

template <typename Invocation, typename Policy = ::rosa::context::detail::Single>
auto invokeOne(const ::std::unique_ptr<ImuSensorServiceGatewayProxy::Impl>& impl, Invocation invocation,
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

::async::task<::tl::expected<::std::vector<::rosa::hardware::ImuDeviceInfo>, ::rosa::Failure<::rosa::TransportError>>>
ImuSensorServiceGatewayProxy::listSensors() {
    return invokeOne(
        impl_, [](Proxy& proxy) mutable { return proxy.listSensors(); }, ::rosa::context::detail::Single{});
}

::async::task<::tl::expected<::std::vector<::std::string>, ::rosa::Failure<::rosa::TransportError>>>
ImuSensorServiceGatewayProxy::listSensorIds() {
    return invokeOne(
        impl_, [](Proxy& proxy) mutable { return proxy.listSensorIds(); }, ::rosa::context::detail::Single{});
}

::async::task<::tl::expected<::tl::optional<::rosa::hardware::ImuDeviceInfo>, ::rosa::Failure<::rosa::TransportError>>>
ImuSensorServiceGatewayProxy::getDeviceInfo(::std::string sensorId) {
    return invokeOne(
        impl_,
        [sensorId = ::std::move(sensorId)](Proxy& proxy) mutable { return proxy.getDeviceInfo(::std::move(sensorId)); },
        ::rosa::context::detail::Single{});
}

::async::task<::tl::expected<::tl::optional<::rosa::hardware::ImuMeasurement>, ::rosa::Failure<::rosa::TransportError>>>
ImuSensorServiceGatewayProxy::getLatestMeasurement(::std::string sensorId) {
    return invokeOne(
        impl_,
        [sensorId = ::std::move(sensorId)](Proxy& proxy) mutable {
            return proxy.getLatestMeasurement(::std::move(sensorId));
        },
        ::rosa::context::detail::Single{});
}

::async::task<::tl::expected<void, ::rosa::Failure<::rosa::hardware::ImuCalibrationError, ::rosa::TransportError>>>
ImuSensorServiceGatewayProxy::calibrateZeroBias(::std::string sensorId,
                                                ::std::chrono::duration<int64_t, ::std::nano> duration) {
    return invokeOne(impl_, [sensorId = ::std::move(sensorId), duration = ::std::move(duration)](Proxy& proxy) mutable {
        return proxy.calibrateZeroBias(::std::move(sensorId), ::std::move(duration));
    });
}

::rosa::EventStream<::rosa::hardware::ImuMeasurement, ::rosa::Issue<::rosa::TransportError>>
ImuSensorServiceGatewayProxy::subscribeMeasurements(::std::string sensorId) {
    const auto proxy = impl_->capabilityProxy();
    if (!proxy) {
        return {};
    }
    return proxy->subscribeMeasurements(::std::move(sensorId));
}

::rosa::StateView<::rosa::hardware::ImuSensorStatus, ::rosa::Issue<::rosa::TransportError>>
ImuSensorServiceGatewayProxy::observeStatus(::std::string sensorId) {
    const auto proxy = impl_->capabilityProxy();
    if (!proxy) {
        return {};
    }
    return proxy->observeStatus(::std::move(sensorId));
}

} // namespace rosa::hardware::detail
