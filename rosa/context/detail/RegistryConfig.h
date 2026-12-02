#pragma once

#include <rosa/ErrorHandling.h>
#include <rosa/Runtime.h>

#include <string>
#include <tl/expected.hpp>

namespace rosa::context::detail {

// The system file holding the Registry endpoint, shared by every process
// that needs the Registry: consumers, and providers such as Behavior.
inline constexpr char kRegistryConfigPath[] = "/etc/robot/rosa/registry.toml";
// Tests and development launchers can select an alternate TOML file through
// ROSA_REGISTRY_CONFIG. Production processes use the default path above.

// Reads the Registry address ("host:port") from the `[registry] address`
// field of the TOML system file at `path`. ROSA_REGISTRY_CONFIG selects
// another file when using the default path.
::tl::expected<::std::string, ::rosa::InitFailure> readRegistryAddress(::std::string path = kRegistryConfigPath);

} // namespace rosa::context::detail
