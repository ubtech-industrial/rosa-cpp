#include "rosa/hardware/direct/detail/Lidar2DServiceGatewayProxy.h"

#include <rosa/context/detail/ServiceGateway.h>
#include <rosa/hardware/direct/detail/Iceoryx2Protocol.h>
#include <rosa/hardware/direct/detail/Lidar2DServiceIceoryx2Proxy.h>
#include <unistd.h>

namespace rosa::hardware::direct::detail {

Lidar2DServiceGatewayProxy::Lidar2DServiceGatewayProxy(
    ::std::shared_ptr<::rosa::context::detail::ContextRuntime> runtime, ::rosa::service::ServiceKey key,
    ::rosa::context::ServiceSelector selector)
    : runtime_(::std::move(runtime)), key_(::std::move(key)), selector_(::std::move(selector)) {
}

Lidar2DServiceGatewayProxy::~Lidar2DServiceGatewayProxy() = default;

::tl::expected<::std::shared_ptr<Lidar2DService>, ::rosa::context::ServiceGatewayFailure>
Lidar2DServiceGatewayProxy::target() const {
    {
        ::std::lock_guard<::std::mutex> lock(mutex_);
        if (target_)
            return target_;
    }
    auto make = [](const ::rosa::service::Endpoint& endpoint)
        -> ::tl::expected<::std::shared_ptr<Lidar2DService>, ::rosa::context::ServiceGatewayFailure> {
        using Error = ::rosa::context::ServiceGatewayError;
        using Failure = ::rosa::context::ServiceGatewayFailure;
        char hostname[256]{};
        if (endpoint.kind != ::rosa::service::EndpointKind::kIceoryx2 ||
            endpoint.scope != ::rosa::service::EndpointScope::kIntraHost || !endpoint.iceoryx2)
            return ::tl::make_unexpected(
                Failure(Error::kInvalidEndpoint, 0, "expected an intra-host iceoryx2 endpoint"));
        if (::gethostname(hostname, sizeof(hostname) - 1) != 0 || endpoint.iceoryx2->domain != hostname)
            return ::tl::make_unexpected(
                Failure(Error::kUnavailable, 0, "shared-memory endpoint belongs to another host"));
        const auto& name = endpoint.iceoryx2->serviceName;
        if (name != kDirectLidarServiceName && name != kLidar2DPrefix)
            return ::tl::make_unexpected(Failure(Error::kInvalidEndpoint, 0, "invalid Lidar2D service locator"));
        return ::std::make_shared<Lidar2DServiceIceoryx2Proxy>();
    };
    auto resolved = runtime_->gateway()->resolveOneBlocking<Lidar2DService>(key_, make, selector_);
    if (!resolved)
        return ::tl::make_unexpected(::std::move(resolved.error()));
    ::std::lock_guard<::std::mutex> lock(mutex_);
    if (!target_)
        target_ = *resolved;
    return target_;
}

::tl::expected<::std::vector<Lidar2DDescriptor>, Lidar2DService::FailureType>
Lidar2DServiceGatewayProxy::listDescriptors() const {
    return invoke<::tl::expected<::std::vector<Lidar2DDescriptor>, FailureType>>(
        [](const auto& service) { return service.listDescriptors(); });
}

::tl::expected<::tl::optional<Lidar2DDescriptor>, Lidar2DService::FailureType>
Lidar2DServiceGatewayProxy::queryDescriptor(::std::string_view lidarId) const {
    return invoke<::tl::expected<::tl::optional<Lidar2DDescriptor>, FailureType>>(
        [&](const auto& service) { return service.queryDescriptor(lidarId); });
}

::tl::expected<::rosa::hardware::direct::Reader<LaserScan>, Lidar2DService::OpFailureType>
Lidar2DServiceGatewayProxy::observeScans(::std::string_view lidarId) const {
    return invoke<::tl::expected<::rosa::hardware::direct::Reader<LaserScan>, OpFailureType>>(
        [&](const auto& service) { return service.observeScans(lidarId); });
}

::tl::expected<Lidar2DStatusView, Lidar2DService::OpFailureType> Lidar2DServiceGatewayProxy::observeStatus(
    ::std::string_view lidarId) const {
    return invoke<::tl::expected<Lidar2DStatusView, OpFailureType>>(
        [&](const auto& service) { return service.observeStatus(lidarId); });
}

Lidar2DResult Lidar2DServiceGatewayProxy::setScanFrequency(::std::string_view lidarId, double frequencyHz) {
    return invoke<Lidar2DResult>([&](auto& service) { return service.setScanFrequency(lidarId, frequencyHz); });
}

} // namespace rosa::hardware::direct::detail
