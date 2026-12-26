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

::tl::expected<::std::vector<CameraDescriptor>, CameraFailure> CameraServiceGatewayProxy::listDescriptors() const {
    using Result = ::tl::expected<::std::vector<CameraDescriptor>, CameraFailure>;
    const auto target = impl_->target();
    if (!target)
        return routeFailure<Result>(target.error());
    return (*target)->listDescriptors();
}

::tl::expected<::tl::optional<CameraDescriptor>, CameraFailure> CameraServiceGatewayProxy::queryDescriptor(
    ::std::string_view cameraId) const {
    using Result = ::tl::expected<::tl::optional<CameraDescriptor>, CameraFailure>;
    const auto target = impl_->target();
    if (!target)
        return routeFailure<Result>(target.error());
    return (*target)->queryDescriptor(cameraId);
}

::tl::expected<CameraStatusView, CameraOpFailure> CameraServiceGatewayProxy::observeStatus(
    ::std::string_view cameraId) const {
    using Result = ::tl::expected<CameraStatusView, CameraOpFailure>;
    const auto target = impl_->target();
    if (!target)
        return routeFailure<Result>(target.error());
    return (*target)->observeStatus(cameraId);
}

::tl::expected<CameraCalibrationView, CameraOpFailure> CameraServiceGatewayProxy::observeCalibration(
    ::std::string_view cameraId) const {
    using Result = ::tl::expected<CameraCalibrationView, CameraOpFailure>;
    const auto target = impl_->target();
    if (!target)
        return routeFailure<Result>(target.error());
    return (*target)->observeCalibration(cameraId);
}

::tl::expected<CameraFrameStream, CameraOpFailure> CameraServiceGatewayProxy::observeFrames(
    ::std::string_view cameraId, gsl::span<const ::std::string_view> streamIds) const {
    using Result = ::tl::expected<CameraFrameStream, CameraOpFailure>;
    const auto target = impl_->target();
    if (!target)
        return routeFailure<Result>(target.error());
    return (*target)->observeFrames(cameraId, streamIds);
}

::tl::expected<CameraFrameSet, CameraOpFailure> CameraServiceGatewayProxy::captureFrames(
    ::std::string_view cameraId, gsl::span<const ::std::string_view> streamIds,
    ::tl::optional<::std::chrono::nanoseconds> timeout) const {
    using Result = ::tl::expected<CameraFrameSet, CameraOpFailure>;
    const auto target = impl_->target();
    if (!target)
        return routeFailure<Result>(target.error());
    return (*target)->captureFrames(cameraId, streamIds, timeout);
}

::tl::expected<StreamProfile, CameraOpFailure> CameraServiceGatewayProxy::queryStreamProfile(
    ::std::string_view cameraId, ::std::string_view streamId) const {
    using Result = ::tl::expected<StreamProfile, CameraOpFailure>;
    const auto target = impl_->target();
    if (!target)
        return routeFailure<Result>(target.error());
    return (*target)->queryStreamProfile(cameraId, streamId);
}

CameraResult CameraServiceGatewayProxy::setStreamProfile(::std::string_view cameraId, ::std::string_view streamId,
                                                         const StreamProfile& profile) {
    const auto target = impl_->target();
    if (!target)
        return routeFailure<CameraResult>(target.error());
    return (*target)->setStreamProfile(cameraId, streamId, profile);
}

} // namespace rosa::hardware::direct::detail
