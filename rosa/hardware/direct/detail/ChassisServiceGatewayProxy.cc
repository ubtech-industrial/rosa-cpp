#include "rosa/hardware/direct/detail/ChassisServiceGatewayProxy.h"

#include <rosa/hardware/direct/detail/ChassisIceoryx2Proxy.h>
#include <rosa/hardware/direct/detail/Iceoryx2Protocol.h>
#include <unistd.h>

namespace rosa::hardware::direct::detail {

::tl::expected<::std::shared_ptr<Chassis>, ::rosa::context::ServiceGatewayFailure> ChassisServiceGatewayProxy::target()
    const {
    {
        ::std::lock_guard<::std::mutex> lock(mutex_);
        if (target_)
            return target_;
    }
    auto make = [](const ::rosa::service::Endpoint& endpoint)
        -> ::tl::expected<::std::shared_ptr<Chassis>, ::rosa::context::ServiceGatewayFailure> {
        using Error = ::rosa::context::ServiceGatewayError;
        using Failure = ::rosa::context::ServiceGatewayFailure;
        if (endpoint.kind != ::rosa::service::EndpointKind::kIceoryx2 ||
            endpoint.scope != ::rosa::service::EndpointScope::kIntraHost || !endpoint.iceoryx2)
            return ::tl::make_unexpected(
                Failure(Error::kInvalidEndpoint, 0, "expected an intra-host iceoryx2 endpoint"));
        char hostname[256]{};
        if (::gethostname(hostname, sizeof(hostname) - 1) != 0 || endpoint.iceoryx2->domain != hostname)
            return ::tl::make_unexpected(
                Failure(Error::kUnavailable, 0, "shared-memory endpoint belongs to another host"));
        if (endpoint.iceoryx2->serviceName != kChassisPrefix)
            return ::tl::make_unexpected(Failure(Error::kInvalidEndpoint, 0, "invalid chassis service locator"));
        return ::std::make_shared<ChassisIceoryx2Proxy>();
    };
    auto resolved = runtime_->gateway()->resolveOneBlocking<Chassis>(key_, make, selector_);
    if (!resolved)
        return ::tl::make_unexpected(::std::move(resolved.error()));
    ::std::lock_guard<::std::mutex> lock(mutex_);
    if (!target_)
        target_ = *resolved;
    return target_;
}
} // namespace rosa::hardware::direct::detail
