#pragma once

#include <rosa/service/ServiceTypes.h>

#include <string>
#include <string_view>

namespace rosa::context {

// Explicit channel contract for a system service type T.
//
// A specialization is the single source of a service's Registry identity and
// its contract: the Registry namespace holds the channel (<domain>.grpc or
// <domain>.direct), the service name is the Registry service, the contract
// version is written to the descriptor's reserved `rosa.contract_version`
// attribute by the provider and compared exactly by the client, and the
// channel fixes the only endpoint kind T may use.
//
// The primary template is intentionally declared but not defined. A service
// type without a ServiceTraits<T> specialization therefore fails to compile
// when used with Context::getSystemService<T>() or Context::registerService<T>,
// instead of silently falling back to a legacy namespace or channel.
template <typename T>
struct ServiceTraits;

namespace detail {

// The complete Registry key of T for a provider instance (the package ID).
// The instance is the only per-process part of the identity; namespace,
// channel, contract and version come from the binding.
template <typename T>
::rosa::service::ServiceKey serviceKey(const ::std::string& instance) {
    return {::std::string(ServiceTraits<T>::kNamespace), ::std::string(ServiceTraits<T>::kService), instance};
}

} // namespace detail
} // namespace rosa::context
