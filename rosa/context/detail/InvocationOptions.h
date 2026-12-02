#pragma once

#include <chrono>
#include <cstddef>

namespace rosa::context {

// Per-call execution knobs for the shared gateway executor. They never choose
// a channel or a method policy: the channel comes from the service type, and
// Single/Broadcast come from the method binding.
struct InvocationOptions final {
    // Upper bound on in-flight provider calls. Zero means the executor's
    // default (one call per target, bounded by the snapshot size).
    ::std::size_t maxConcurrency{0};
    // Per-target timeout. Zero means no per-target timeout.
    ::std::chrono::milliseconds perTargetTimeout{0};
    // Deadline for the whole call. Zero means no overall deadline.
    ::std::chrono::milliseconds overallDeadline{0};
};

} // namespace rosa::context
