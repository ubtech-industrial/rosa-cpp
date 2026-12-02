#pragma once

#include <rosa/context/detail/GatewayErrors.h>
#include <rosa/direct/detail/Iceoryx2EndpointLocator.h>
#include <rosa/hardware/direct/detail/Iceoryx2Protocol.h>
#include <rosa/hardware/direct/detail/JointControlServiceIceoryx2Proxy.h>

#include <memory>
#include <utility>

namespace rosa::hardware::direct::detail {

// Compatibility with the existing device-scoped transport without exposing
// that transport's naming to the business Gateway or its callers.
inline ::tl::expected<::std::shared_ptr<JointControlService>, ::rosa::context::ServiceGatewayFailure>
makeJointControlServiceIceoryx2Proxy(const ::rosa::service::Endpoint& endpoint) {
    auto suffix = ::rosa::direct::detail::localScopedLocatorSuffix(endpoint, kJointPrefix);
    if (!suffix) {
        using LocatorError = ::rosa::direct::detail::LocalScopedLocatorError;
        using Error = ::rosa::context::ServiceGatewayError;
        using Failure = ::rosa::context::ServiceGatewayFailure;
        switch (suffix.error()) {
        case LocatorError::kInvalidEndpoint:
            return ::tl::make_unexpected(
                Failure(Error::kInvalidEndpoint, 0, "expected an intra-host iceoryx2 endpoint"));
        case LocatorError::kWrongHost:
            return ::tl::make_unexpected(
                Failure(Error::kUnavailable, 0, "shared-memory endpoint belongs to another host"));
        case LocatorError::kInvalidLocator:
            return ::tl::make_unexpected(Failure(Error::kInvalidEndpoint, 0, "invalid shared-memory service locator"));
        case LocatorError::kInvalidSuffix:
            return ::tl::make_unexpected(Failure(Error::kInvalidEndpoint, 0, "invalid shared-memory locator suffix"));
        }
    }
    return ::std::make_shared<JointControlServiceIceoryx2Proxy>(::std::move(*suffix));
}

} // namespace rosa::hardware::direct::detail
