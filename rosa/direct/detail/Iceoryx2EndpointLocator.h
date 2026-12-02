#pragma once

#include <rosa/service/ServiceTypes.h>
#include <unistd.h>

#include <string>
#include <string_view>
#include <tl/expected.hpp>

namespace rosa::direct::detail {

enum class LocalScopedLocatorError {
    kInvalidEndpoint,
    kWrongHost,
    kInvalidLocator,
    kInvalidSuffix
};

// Adapts legacy transports whose Proxy constructor takes the final component
// of a locator, keeping the naming convention out of the Gateway.
inline ::tl::expected<::std::string, LocalScopedLocatorError> localScopedLocatorSuffix(
    const ::rosa::service::Endpoint& endpoint, ::std::string_view prefix) {
    if (endpoint.kind != ::rosa::service::EndpointKind::kIceoryx2 ||
        endpoint.scope != ::rosa::service::EndpointScope::kIntraHost || !endpoint.iceoryx2)
        return ::tl::make_unexpected(LocalScopedLocatorError::kInvalidEndpoint);
    char hostname[256]{};
    if (::gethostname(hostname, sizeof(hostname) - 1) != 0 || endpoint.iceoryx2->domain != hostname)
        return ::tl::make_unexpected(LocalScopedLocatorError::kWrongHost);
    const auto& name = endpoint.iceoryx2->serviceName;
    if (prefix.empty() || name.compare(0, prefix.size(), prefix.data(), prefix.size()) != 0 ||
        name.size() == prefix.size())
        return ::tl::make_unexpected(LocalScopedLocatorError::kInvalidLocator);
    auto suffix = name.substr(prefix.size());
    if (suffix.find('/') != ::std::string::npos)
        return ::tl::make_unexpected(LocalScopedLocatorError::kInvalidSuffix);
    return suffix;
}

} // namespace rosa::direct::detail
