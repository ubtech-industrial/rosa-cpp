#pragma once

#include <rosa/ErrorHandling.h>

#include <string>
#include <string_view>

namespace rosa {

enum class InitError {
    kInvalidArgument,
    kInternal
};

inline constexpr ::std::string_view toString(InitError value) noexcept {
    switch (value) {
    case InitError::kInvalidArgument:
        return "InvalidArgument";
    case InitError::kInternal:
        return "Internal";
    }
    return {};
}

using InitFailure = ::rosa::ErrorInfo<InitError>;

// Initialization options. The package ID is the provider's stable runtime
// identity: it is written as the Registry instance and must be unique within
// the Registry's management scope.
struct InitOptions {
    ::std::string packageId;
    // Optional explicit IPv4 address a gRPC Host advertises. When empty the
    // runtime selects an enabled non-loopback local address (single candidate
    // directly, several by the route to the Registry). It is validated before
    // publication and never silently replaced.
    ::std::string advertiseIp;
};

// Initializes one process runtime and creates the Context singletons.
// Failure throws and leaves the runtime uninitialized.
// Reads [registry].address from /etc/robot/rosa/registry.toml.
// ROSA_REGISTRY_CONFIG selects another configuration file.
// The package ID must be non-empty and must be supplied explicitly: there is
// no process-id, environment or configuration-file default. Deployment passes
// its stable package ID through InitOptions (for example from a CLI flag).
void init(const InitOptions& options);

// The package ID written by the current init(). Throws when called before
// initialization.
::std::string packageId();

// Blocks until SIGINT, SIGTERM, or shutdown() requests exit.
void spin();

// Requests exit and releases the process runtime. Safe to call repeatedly.
void shutdown() noexcept;

} // namespace rosa
