#include "rosa/hardware/direct/detail/CameraServiceGatewayProxy.h"

#include <rosa/context/detail/GatewayErrors.h>
#include <rosa/context/detail/ServiceGateway.h>
#include <rosa/hardware/direct/detail/CameraServiceIceoryx2Proxy.h>
#include <rosa/hardware/direct/detail/Iceoryx2Protocol.h>
#include <unistd.h>

#include <mutex>
#include <string>
#include <utility>

namespace rosa::hardware::direct::detail {
namespace {

using GatewayFailure = ::rosa::context::ServiceGatewayFailure;
using Service = ::rosa::hardware::direct::CameraService;

::std::string localHostname() {
    char buffer[256] = {};
    if (::gethostname(buffer, sizeof(buffer)) != 0) {
        return {};
    }
    return buffer;
}

::tl::expected<::std::shared_ptr<Service>, GatewayFailure> createProxy(const ::rosa::service::Endpoint& endpoint) {
    if (endpoint.kind != ::rosa::service::EndpointKind::kIceoryx2 ||
        endpoint.scope != ::rosa::service::EndpointScope::kIntraHost) {
        return ::tl::make_unexpected(
            GatewayFailure(::rosa::context::ServiceGatewayError::kInvalidEndpoint, 0,
                           "the shared-memory camera channel only accepts iceoryx2 intra-host endpoints"));
    }
    if (!endpoint.iceoryx2 || endpoint.iceoryx2->serviceName != kCameraPrefix) {
        return ::tl::make_unexpected(
            GatewayFailure(::rosa::context::ServiceGatewayError::kInvalidEndpoint, 0,
                           "the shared-memory camera endpoint has an unexpected service name"));
    }
    const auto hostname = localHostname();
    if (hostname.empty() || endpoint.iceoryx2->domain != hostname) {
        return ::tl::make_unexpected(
            GatewayFailure(::rosa::context::ServiceGatewayError::kUnavailable, 0,
                           "the shared-memory camera endpoint belongs to another host or IPC domain"));
    }
    return ::std::make_shared<::rosa::hardware::direct::detail::CameraServiceIceoryx2Proxy>();
}

template <typename Result>
Result routeFailure(const GatewayFailure& failure) {
    return Result(::tl::make_unexpected(::rosa::context::makeEnvelopeFailure<typename Result::error_type>(failure)));
}

} // namespace

struct CameraServiceGatewayProxy::Impl {
    Impl(::std::shared_ptr<::rosa::context::detail::ContextRuntime> runtime, ::rosa::service::ServiceKey key,
         ::rosa::context::ServiceSelector selector)
        : contextRuntime(::std::move(runtime)),
          gateway(contextRuntime->gateway()),
          serviceKey(::std::move(key)),
          selector(::std::move(selector)) {
    }

    // The interface's capabilities share one resolved proxy: the first call
    // resolves it, later calls reuse it, and it is released with the facade.
    ::tl::expected<::std::shared_ptr<Service>, GatewayFailure> target() const {
        ::std::lock_guard<::std::mutex> lock(mutex);
        if (!target_) {
            auto resolved = gateway->resolveOneBlocking<Service>(
                serviceKey, [](const ::rosa::service::Endpoint& endpoint) { return createProxy(endpoint); }, selector);
            if (!resolved) {
                return ::tl::make_unexpected(::std::move(resolved.error()));
            }
            target_ = ::std::move(*resolved);
        }
        return target_;
    }

    ::std::shared_ptr<::rosa::context::detail::ContextRuntime> contextRuntime;
    ::std::shared_ptr<::rosa::context::ServiceGateway> gateway;
    ::rosa::service::ServiceKey serviceKey;
    ::rosa::context::ServiceSelector selector;
    mutable ::std::mutex mutex;
    mutable ::std::shared_ptr<Service> target_;
};

CameraServiceGatewayProxy::CameraServiceGatewayProxy(::std::shared_ptr<::rosa::context::detail::ContextRuntime> runtime,
                                                     ::rosa::service::ServiceKey key,
                                                     ::rosa::context::ServiceSelector selector)
    : impl_(::std::make_unique<Impl>(::std::move(runtime), ::std::move(key), ::std::move(selector))) {
}

CameraServiceGatewayProxy::~CameraServiceGatewayProxy() = default;

::tl::expected<::std::vector<CameraDeviceInfo>, CameraFailure> CameraServiceGatewayProxy::listCameras() {
    using Result = ::tl::expected<::std::vector<CameraDeviceInfo>, CameraFailure>;
    const auto target = impl_->target();
    if (!target) {
        return routeFailure<Result>(target.error());
    }
    return (*target)->listCameras();
}

::tl::expected<::std::vector<::std::string>, CameraFailure> CameraServiceGatewayProxy::listCameraIds() {
    using Result = ::tl::expected<::std::vector<::std::string>, CameraFailure>;
    const auto target = impl_->target();
    if (!target) {
        return routeFailure<Result>(target.error());
    }
    return (*target)->listCameraIds();
}

::tl::expected<::tl::optional<CameraDeviceInfo>, CameraFailure> CameraServiceGatewayProxy::getDeviceInfo(
    ::std::string_view cameraId) {
    using Result = ::tl::expected<::tl::optional<CameraDeviceInfo>, CameraFailure>;
    const auto target = impl_->target();
    if (!target) {
        return routeFailure<Result>(target.error());
    }
    return (*target)->getDeviceInfo(cameraId);
}

CameraControlResult CameraServiceGatewayProxy::open(::std::string_view cameraId) {
    using Result = CameraControlResult;
    const auto target = impl_->target();
    if (!target) {
        return routeFailure<Result>(target.error());
    }
    return (*target)->open(cameraId);
}

::tl::expected<void, CameraFailure> CameraServiceGatewayProxy::close(::std::string_view cameraId) {
    using Result = ::tl::expected<void, CameraFailure>;
    const auto target = impl_->target();
    if (!target) {
        return routeFailure<Result>(target.error());
    }
    return (*target)->close(cameraId);
}

::tl::expected<CameraStatusView, CameraFailure> CameraServiceGatewayProxy::observeStatus(::std::string_view cameraId) {
    using Result = ::tl::expected<CameraStatusView, CameraFailure>;
    const auto target = impl_->target();
    if (!target) {
        return routeFailure<Result>(target.error());
    }
    return (*target)->observeStatus(cameraId);
}

StreamControlResult CameraServiceGatewayProxy::startStreams(::std::string_view cameraId,
                                                            gsl::span<const ::std::string_view> streamIds) {
    using Result = StreamControlResult;
    const auto target = impl_->target();
    if (!target) {
        return routeFailure<Result>(target.error());
    }
    return (*target)->startStreams(cameraId, streamIds);
}

::tl::expected<void, CameraFailure> CameraServiceGatewayProxy::stopStreams(
    ::std::string_view cameraId, gsl::span<const ::std::string_view> streamIds) {
    using Result = ::tl::expected<void, CameraFailure>;
    const auto target = impl_->target();
    if (!target) {
        return routeFailure<Result>(target.error());
    }
    return (*target)->stopStreams(cameraId, streamIds);
}

::tl::expected<void, CameraFailure> CameraServiceGatewayProxy::stopAllStreams(::std::string_view cameraId) {
    using Result = ::tl::expected<void, CameraFailure>;
    const auto target = impl_->target();
    if (!target) {
        return routeFailure<Result>(target.error());
    }
    return (*target)->stopAllStreams(cameraId);
}

CaptureResult CameraServiceGatewayProxy::captureFrame(::std::string_view cameraId, ::std::string_view streamId,
                                                      ::std::chrono::nanoseconds timeout) {
    using Result = CaptureResult;
    const auto target = impl_->target();
    if (!target) {
        return routeFailure<Result>(target.error());
    }
    return (*target)->captureFrame(cameraId, streamId, timeout);
}

CapturesResult CameraServiceGatewayProxy::captureFrames(::std::string_view cameraId,
                                                        gsl::span<const ::std::string_view> streamIds,
                                                        ::std::chrono::nanoseconds timeout) {
    using Result = CapturesResult;
    const auto target = impl_->target();
    if (!target) {
        return routeFailure<Result>(target.error());
    }
    return (*target)->captureFrames(cameraId, streamIds, timeout);
}

::tl::expected<::rosa::direct::Reader<CameraFrame>, CameraFailure> CameraServiceGatewayProxy::streamFrames(
    ::std::string_view cameraId, ::std::string_view streamId) {
    using Result = ::tl::expected<::rosa::direct::Reader<CameraFrame>, CameraFailure>;
    const auto target = impl_->target();
    if (!target) {
        return routeFailure<Result>(target.error());
    }
    return (*target)->streamFrames(cameraId, streamId);
}

::tl::expected<::std::vector<StreamProfile>, CameraFailure> CameraServiceGatewayProxy::listSupportedStreamProfiles(
    ::std::string_view cameraId) {
    using Result = ::tl::expected<::std::vector<StreamProfile>, CameraFailure>;
    const auto target = impl_->target();
    if (!target) {
        return routeFailure<Result>(target.error());
    }
    return (*target)->listSupportedStreamProfiles(cameraId);
}

::tl::expected<::tl::optional<StreamProfile>, CameraFailure> CameraServiceGatewayProxy::getStreamProfile(
    ::std::string_view cameraId, ::std::string_view streamId) {
    using Result = ::tl::expected<::tl::optional<StreamProfile>, CameraFailure>;
    const auto target = impl_->target();
    if (!target) {
        return routeFailure<Result>(target.error());
    }
    return (*target)->getStreamProfile(cameraId, streamId);
}

StreamProfileResult CameraServiceGatewayProxy::setStreamProfile(::std::string_view cameraId,
                                                                const StreamProfile& profile) {
    using Result = StreamProfileResult;
    const auto target = impl_->target();
    if (!target) {
        return routeFailure<Result>(target.error());
    }
    return (*target)->setStreamProfile(cameraId, profile);
}

::tl::expected<StreamSettingsView, CameraFailure> CameraServiceGatewayProxy::observeStreamSettings(
    ::std::string_view cameraId, ::std::string_view streamId) {
    using Result = ::tl::expected<StreamSettingsView, CameraFailure>;
    const auto target = impl_->target();
    if (!target) {
        return routeFailure<Result>(target.error());
    }
    return (*target)->observeStreamSettings(cameraId, streamId);
}

StreamSettingsResult CameraServiceGatewayProxy::setStreamSettings(::std::string_view cameraId,
                                                                  const StreamSettings& settings) {
    using Result = StreamSettingsResult;
    const auto target = impl_->target();
    if (!target) {
        return routeFailure<Result>(target.error());
    }
    return (*target)->setStreamSettings(cameraId, settings);
}

::tl::expected<::std::vector<CameraCalibration>, CameraFailure> CameraServiceGatewayProxy::listCalibrations(
    ::std::string_view cameraId) {
    using Result = ::tl::expected<::std::vector<CameraCalibration>, CameraFailure>;
    const auto target = impl_->target();
    if (!target) {
        return routeFailure<Result>(target.error());
    }
    return (*target)->listCalibrations(cameraId);
}

::tl::expected<CameraCalibrationView, CameraFailure> CameraServiceGatewayProxy::observeCalibration(
    ::std::string_view cameraId, ::std::string_view streamId) {
    using Result = ::tl::expected<CameraCalibrationView, CameraFailure>;
    const auto target = impl_->target();
    if (!target) {
        return routeFailure<Result>(target.error());
    }
    return (*target)->observeCalibration(cameraId, streamId);
}

CalibrationResult CameraServiceGatewayProxy::setCalibration(::std::string_view cameraId,
                                                            const CameraCalibration& calibration) {
    using Result = CalibrationResult;
    const auto target = impl_->target();
    if (!target) {
        return routeFailure<Result>(target.error());
    }
    return (*target)->setCalibration(cameraId, calibration);
}

} // namespace rosa::hardware::direct::detail
