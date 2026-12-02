#pragma once

#include <rosa/service/ServiceTypes.h>

#include <string>

namespace rosa::context::detail {

// One discovered provider together with its complete identity. The resolver
// protocol does not carry the key today, so identity is filled by the query
// that produced the record (per-instance discovery) or, when the Registry
// supplies it, from the reserved identity attribute.
struct ResolvedService {
    ::rosa::service::ServiceKey key;
    ::rosa::service::ServiceDescriptor descriptor;
};

// Reserved attribute the Registry may use to return a record's instance while
// descriptor-key extension is not yet on the wire. It is read only after the
// value has been validated by the caller.
inline constexpr ::std::string_view kInstanceAttribute = "rosa.instance";
inline constexpr ::std::string_view kNamespaceAttribute = "rosa.namespace";
inline constexpr ::std::string_view kServiceAttribute = "rosa.service";

} // namespace rosa::context::detail
