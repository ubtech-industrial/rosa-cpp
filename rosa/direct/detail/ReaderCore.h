#pragma once

#include <chrono>
#include <tl/expected.hpp>
#include <tl/optional.hpp>

#include "rosa/ErrorHandling.h"
#include "rosa/direct/Lease.h"

namespace rosa::direct::detail {

// A transport's read side behind Reader<T>. Implementations are internally
// synchronized: leases may be released on any thread while another receives.
template <class T>
class ReaderCore {
   public:
    using FailureType = Failure<TransportError>;
    virtual ~ReaderCore() = default;
    // Successful nullopt means nothing is queued. kUnavailable means no live
    // writer, kResourceExhausted means too many leases are still held.
    virtual tl::expected<tl::optional<Lease<T>>, FailureType> tryRead() = 0;
    // Blocks until a hint, the timeout or close(); spurious returns are allowed.
    virtual tl::expected<void, FailureType> wait(std::chrono::nanoseconds timeout) = 0;
    // Ends the receive side. Outstanding leases stay valid.
    virtual void close() noexcept = 0;
};

} // namespace rosa::direct::detail
