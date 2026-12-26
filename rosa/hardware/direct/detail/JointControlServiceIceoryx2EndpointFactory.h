#pragma once

#include <rosa/context/detail/GatewayErrors.h>
#include <rosa/hardware/direct/detail/Iceoryx2Protocol.h>
#include <rosa/hardware/direct/detail/JointControlServiceIceoryx2Proxy.h>
#include <rosa/service/ServiceTypes.h>
#include <unistd.h>

#include <memory>
#include <string>
#include <string_view>
#include <utility>

namespace rosa::hardware::direct::detail {

// Compatibility with the existing device-scoped transport without exposing
// that transport's naming to the business Gateway or its callers.
inline ::tl::expected<::std::shared_ptr<JointControlService>, ::rosa::context::ServiceGatewayFailure>
makeJointControlServiceIceoryx2Proxy(const ::rosa::service::Endpoint& endpoint) {
    using Error = ::rosa::context::ServiceGatewayError;
    using Failure = ::rosa::context::ServiceGatewayFailure;
    if (endpoint.kind != ::rosa::service::EndpointKind::kIceoryx2 ||
        endpoint.scope != ::rosa::service::EndpointScope::kIntraHost || !endpoint.iceoryx2) {
        return ::tl::make_unexpected(Failure(Error::kInvalidEndpoint, 0, "expected an intra-host direct endpoint"));
    }
    char hostname[256]{};
    if (::gethostname(hostname, sizeof(hostname) - 1) != 0 || endpoint.iceoryx2->domain != hostname) {
        return ::tl::make_unexpected(Failure(Error::kUnavailable, 0, "shared-memory endpoint belongs to another host"));
    }
    const auto& name = endpoint.iceoryx2->serviceName;
    if (name.compare(0, kJointPrefix.size(), kJointPrefix.data(), kJointPrefix.size()) != 0 ||
        name.size() == kJointPrefix.size()) {
        return ::tl::make_unexpected(Failure(Error::kInvalidEndpoint, 0, "invalid shared-memory service locator"));
    }
    auto suffix = name.substr(kJointPrefix.size());
    if (suffix.find('/') != ::std::string::npos) {
        return ::tl::make_unexpected(Failure(Error::kInvalidEndpoint, 0, "invalid shared-memory locator suffix"));
    }
    return ::std::make_shared<JointControlServiceIceoryx2Proxy>(::std::move(suffix));
}

} // namespace rosa::hardware::direct::detail
