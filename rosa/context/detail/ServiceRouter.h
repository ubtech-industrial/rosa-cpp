#pragma once

#include <rosa/context/detail/GatewayErrors.h>
#include <rosa/context/detail/ResolvedService.h>

#include <tl/expected.hpp>
#include <vector>

namespace rosa::context::detail {

// Builds the immutable target snapshot for one gateway call.
//
// Targets are deduplicated by their complete identity. A second record with
// the same (namespace, name, instance) is an identity conflict and must not
// be called twice. Records whose instance is unknown (a wildcard query from
// an old Registry) cannot be deduplicated and are kept as separate targets.
::tl::expected<::std::vector<ResolvedService>, ServiceGatewayFailure> routeTargets(
    ::std::vector<ResolvedService> candidates);

} // namespace rosa::context::detail
