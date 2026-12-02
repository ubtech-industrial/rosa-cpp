#include "rosa/hardware/direct/detail/ImuSensorServiceGatewayProxy.h"

#include <rosa/hardware/direct/detail/Iceoryx2Protocol.h>
#include <unistd.h>

namespace rosa::hardware::direct::detail {
::tl::expected<::std::shared_ptr<ImuSensorService>, ::rosa::context::ServiceGatewayFailure>
ImuSensorServiceGatewayProxy::target() {
    {
        ::std::lock_guard<::std::mutex> lock(mutex_);
        if (target_)
            return target_;
    }
    auto make = [](const ::rosa::service::Endpoint& endpoint)
        -> ::tl::expected<::std::shared_ptr<ImuSensorService>, ::rosa::context::ServiceGatewayFailure> {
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
        if (name != kImuPrefix)
            return ::tl::make_unexpected(Failure(Error::kInvalidEndpoint, 0, "invalid IMU service locator"));
        return ::std::make_shared<ImuSensorServiceIceoryx2Proxy>();
    };
    auto resolved = runtime_->gateway()->resolveOneBlocking<ImuSensorService>(key_, make, selector_);
    if (!resolved)
        return ::tl::make_unexpected(::std::move(resolved.error()));
    ::std::lock_guard<::std::mutex> lock(mutex_);
    if (!target_)
        target_ = *resolved;
    return target_;
}
} // namespace rosa::hardware::direct::detail
