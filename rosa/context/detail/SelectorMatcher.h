#pragma once

#include <rosa/context/ServiceSelector.h>
#include <rosa/context/detail/ResolvedService.h>
#include <rosa/service/ServiceTypes.h>

#include <string>

namespace rosa::context::detail {

// Validates that a selector can only narrow the binding key. A selector may
// name the binding's own namespace/service, but it may not ask for a
// different contract through the same T. Returns false and fills reason when
// the selector is invalid or widens outside the binding.
bool selectorCompatible(const ServiceSelector& selector, const ::rosa::service::ServiceKey& bindingKey,
                        ::std::string* reason);

// Applies the selector's instance and attribute conditions to one discovered
// provider. Namespace/service conditions are validated separately by
// selectorCompatible; they are also checked here so a wildcard discovery
// cannot return an unrelated contract.
bool selectorMatches(const ServiceSelector& selector, const ResolvedService& service);

} // namespace rosa::context::detail
