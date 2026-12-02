// Camera transport dispatch is maintained here until ts2x supports direct bindings.
#include "rosa/hardware/detail/CameraServiceGatewayProxy.h"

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
#include "rosa/hardware/detail/CameraServiceGrpcProxy.h"

namespace rosa::hardware::detail {
namespace {

using GatewayFailure = ::rosa::context::ServiceGatewayFailure;
using Proxy = ::rosa::hardware::CameraService;

// The per-endpoint channel the facade validates and opens; the discovery
// gateway calls it for whichever endpoint it selects.
::tl::expected<::std::shared_ptr<Proxy>, GatewayFailure> createProxy(
    const ::std::shared_ptr<::rosa::detail::GrpcClientTransport>& transport,
    const ::std::shared_ptr<::rosa::hardware::detail::RemoteRuntime>& runtime,
    const ::rosa::service::Endpoint& endpoint) {
    if (endpoint.kind != ::rosa::service::EndpointKind::kGrpc || !endpoint.grpc ||
        endpoint.grpc->serviceFqn != ::rosa::hardware::kCameraServiceGrpcServiceFqn || endpoint.grpc->host.empty() ||
        endpoint.grpc->port == 0) {
        return ::tl::make_unexpected(GatewayFailure(::rosa::context::ServiceGatewayError::kInternal, 0,
                                                    "CameraService Registry endpoint is invalid"));
    }
    const auto& locator = *endpoint.grpc;
    const auto target = locator.host.find(':') == ::std::string::npos
                            ? locator.host + ":" + ::std::to_string(locator.port)
                            : "[" + locator.host + "]:" + ::std::to_string(locator.port);
    ::grpc::ChannelArguments channelArguments;
    channelArguments.SetInt(GRPC_ARG_ENABLE_HTTP_PROXY, 0);
    // captureFrames 一次回传多路整帧：1280x720 RGB 单帧 2.76 MB，双目 5.5 MB，
    // 超过 gRPC 默认 4 MB 上限。接收侧抬高到 16 MB。
    channelArguments.SetInt(GRPC_ARG_MAX_RECEIVE_MESSAGE_LENGTH, 16 * 1024 * 1024);
    auto channel =
        ::rosa::detail::createTracedGrpcChannel(target, ::grpc::InsecureChannelCredentials(), channelArguments);
    return ::std::make_shared<::rosa::hardware::detail::CameraServiceGrpcProxy>(::std::move(channel), runtime);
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

struct CameraServiceGatewayProxy::Impl {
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

CameraServiceGatewayProxy::CameraServiceGatewayProxy(::std::shared_ptr<::rosa::context::detail::ContextRuntime> runtime,
                                                     ::rosa::service::ServiceKey key,
                                                     ::rosa::context::ServiceSelector selector)
    : impl_(::std::make_unique<Impl>(::std::move(runtime), ::std::move(key), ::std::move(selector))) {
}

CameraServiceGatewayProxy::~CameraServiceGatewayProxy() = default;

template <typename Invocation, typename Policy = ::rosa::context::detail::Single>
auto invokeOne(const ::std::unique_ptr<CameraServiceGatewayProxy::Impl>& impl, Invocation invocation,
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
    ::tl::expected<::std::vector<::rosa::hardware::CameraDeviceInfo>, ::rosa::Failure<::rosa::TransportError>>>
CameraServiceGatewayProxy::listCameras() {
    return invokeOne(
        impl_, [](Proxy& proxy) mutable { return proxy.listCameras(); }, ::rosa::context::detail::Single{});
}

::async::task<::tl::expected<::std::vector<::std::string>, ::rosa::Failure<::rosa::TransportError>>>
CameraServiceGatewayProxy::listCameraIds() {
    return invokeOne(
        impl_, [](Proxy& proxy) mutable { return proxy.listCameraIds(); }, ::rosa::context::detail::Single{});
}

::async::task<
    ::tl::expected<::tl::optional<::rosa::hardware::CameraDeviceInfo>, ::rosa::Failure<::rosa::TransportError>>>
CameraServiceGatewayProxy::getDeviceInfo(::std::string cameraId) {
    return invokeOne(
        impl_,
        [cameraId = ::std::move(cameraId)](Proxy& proxy) mutable { return proxy.getDeviceInfo(::std::move(cameraId)); },
        ::rosa::context::detail::Single{});
}

::async::task<::tl::expected<void, ::rosa::Failure<::rosa::hardware::CameraControlError, ::rosa::TransportError>>>
CameraServiceGatewayProxy::open(::std::string cameraId) {
    return invokeOne(
        impl_, [cameraId = ::std::move(cameraId)](Proxy& proxy) mutable { return proxy.open(::std::move(cameraId)); });
}

::async::task<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>> CameraServiceGatewayProxy::close(
    ::std::string cameraId) {
    return invokeOne(
        impl_, [cameraId = ::std::move(cameraId)](Proxy& proxy) mutable { return proxy.close(::std::move(cameraId)); });
}

::async::task<::tl::expected<void, ::rosa::Failure<::rosa::hardware::StreamControlError, ::rosa::TransportError>>>
CameraServiceGatewayProxy::startStreams(::std::string cameraId, ::std::vector<::std::string> streamIds) {
    return invokeOne(impl_,
                     [cameraId = ::std::move(cameraId), streamIds = ::std::move(streamIds)](Proxy& proxy) mutable {
                         return proxy.startStreams(::std::move(cameraId), ::std::move(streamIds));
                     });
}

::async::task<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>> CameraServiceGatewayProxy::stopStreams(
    ::std::string cameraId, ::std::vector<::std::string> streamIds) {
    return invokeOne(impl_,
                     [cameraId = ::std::move(cameraId), streamIds = ::std::move(streamIds)](Proxy& proxy) mutable {
                         return proxy.stopStreams(::std::move(cameraId), ::std::move(streamIds));
                     });
}

::async::task<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>> CameraServiceGatewayProxy::stopAllStreams(
    ::std::string cameraId) {
    return invokeOne(impl_, [cameraId = ::std::move(cameraId)](Proxy& proxy) mutable {
        return proxy.stopAllStreams(::std::move(cameraId));
    });
}

::async::task<::tl::expected<::rosa::hardware::CameraFrame,
                             ::rosa::Failure<::rosa::hardware::CaptureError, ::rosa::TransportError>>>
CameraServiceGatewayProxy::captureFrame(::std::string cameraId, ::std::string streamId) {
    return invokeOne(
        impl_,
        [cameraId = ::std::move(cameraId), streamId = ::std::move(streamId)](Proxy& proxy) mutable {
            return proxy.captureFrame(::std::move(cameraId), ::std::move(streamId));
        },
        ::rosa::context::detail::Single{});
}

::async::task<::tl::expected<::std::vector<::rosa::hardware::CameraFrame>,
                             ::rosa::Failure<::rosa::hardware::CaptureError, ::rosa::TransportError>>>
CameraServiceGatewayProxy::captureFrames(::std::string cameraId, ::std::vector<::std::string> streamIds) {
    return invokeOne(
        impl_,
        [cameraId = ::std::move(cameraId), streamIds = ::std::move(streamIds)](Proxy& proxy) mutable {
            return proxy.captureFrames(::std::move(cameraId), ::std::move(streamIds));
        },
        ::rosa::context::detail::Single{});
}

::async::task<::tl::expected<::std::vector<::rosa::hardware::StreamProfile>, ::rosa::Failure<::rosa::TransportError>>>
CameraServiceGatewayProxy::listSupportedStreamProfiles(::std::string cameraId) {
    return invokeOne(
        impl_,
        [cameraId = ::std::move(cameraId)](Proxy& proxy) mutable {
            return proxy.listSupportedStreamProfiles(::std::move(cameraId));
        },
        ::rosa::context::detail::Single{});
}

::async::task<::tl::expected<::tl::optional<::rosa::hardware::StreamProfile>, ::rosa::Failure<::rosa::TransportError>>>
CameraServiceGatewayProxy::getStreamProfile(::std::string cameraId, ::std::string streamId) {
    return invokeOne(
        impl_,
        [cameraId = ::std::move(cameraId), streamId = ::std::move(streamId)](Proxy& proxy) mutable {
            return proxy.getStreamProfile(::std::move(cameraId), ::std::move(streamId));
        },
        ::rosa::context::detail::Single{});
}

::async::task<::tl::expected<void, ::rosa::Failure<::rosa::hardware::StreamProfileError, ::rosa::TransportError>>>
CameraServiceGatewayProxy::setStreamProfile(::std::string cameraId, ::rosa::hardware::StreamProfile profile) {
    return invokeOne(impl_, [cameraId = ::std::move(cameraId), profile = ::std::move(profile)](Proxy& proxy) mutable {
        return proxy.setStreamProfile(::std::move(cameraId), ::std::move(profile));
    });
}

::async::task<::tl::expected<void, ::rosa::Failure<::rosa::hardware::StreamSettingsError, ::rosa::TransportError>>>
CameraServiceGatewayProxy::setStreamSettings(::std::string cameraId, ::rosa::hardware::StreamSettings settings) {
    return invokeOne(impl_, [cameraId = ::std::move(cameraId), settings = ::std::move(settings)](Proxy& proxy) mutable {
        return proxy.setStreamSettings(::std::move(cameraId), ::std::move(settings));
    });
}

::async::task<
    ::tl::expected<::std::vector<::rosa::hardware::CameraCalibration>, ::rosa::Failure<::rosa::TransportError>>>
CameraServiceGatewayProxy::listCalibrations(::std::string cameraId) {
    return invokeOne(
        impl_,
        [cameraId = ::std::move(cameraId)](Proxy& proxy) mutable {
            return proxy.listCalibrations(::std::move(cameraId));
        },
        ::rosa::context::detail::Single{});
}

::async::task<::tl::expected<void, ::rosa::Failure<::rosa::hardware::CalibrationError, ::rosa::TransportError>>>
CameraServiceGatewayProxy::setCalibration(::std::string cameraId, ::rosa::hardware::CameraCalibration calibration) {
    return invokeOne(impl_,
                     [cameraId = ::std::move(cameraId), calibration = ::std::move(calibration)](Proxy& proxy) mutable {
                         return proxy.setCalibration(::std::move(cameraId), ::std::move(calibration));
                     });
}

::rosa::StateView<::rosa::hardware::CameraStatus, ::rosa::Issue<::rosa::TransportError>>
CameraServiceGatewayProxy::observeStatus(::std::string cameraId) {
    const auto proxy = impl_->capabilityProxy();
    if (!proxy) {
        return {};
    }
    return proxy->observeStatus(::std::move(cameraId));
}

::rosa::EventStream<::rosa::hardware::CameraFrame, ::rosa::Issue<::rosa::TransportError>>
CameraServiceGatewayProxy::streamFrames(::std::string cameraId, ::std::string streamId) {
    const auto proxy = impl_->capabilityProxy();
    if (!proxy) {
        return {};
    }
    return proxy->streamFrames(::std::move(cameraId), ::std::move(streamId));
}

::rosa::StateView<::rosa::hardware::StreamSettings, ::rosa::Issue<::rosa::TransportError>>
CameraServiceGatewayProxy::observeStreamSettings(::std::string cameraId, ::std::string streamId) {
    const auto proxy = impl_->capabilityProxy();
    if (!proxy) {
        return {};
    }
    return proxy->observeStreamSettings(::std::move(cameraId), ::std::move(streamId));
}

::rosa::StateView<::rosa::hardware::CameraCalibration, ::rosa::Issue<::rosa::TransportError>>
CameraServiceGatewayProxy::observeCalibration(::std::string cameraId, ::std::string streamId) {
    const auto proxy = impl_->capabilityProxy();
    if (!proxy) {
        return {};
    }
    return proxy->observeCalibration(::std::move(cameraId), ::std::move(streamId));
}

} // namespace rosa::hardware::detail
