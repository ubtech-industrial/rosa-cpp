#pragma once

#include <algorithm>
#include <chrono>
#include <tl/expected.hpp>
#include <utility>

#include "rosa/ErrorHandling.h"
#include "rosa/direct/Lease.h"
#include "rosa/direct/Reader.h"

namespace rosa::hardware::direct::detail {

inline std::chrono::nanoseconds remainingUntil(std::chrono::steady_clock::time_point deadline) noexcept {
    return std::max(std::chrono::nanoseconds::zero(),
                    std::chrono::duration_cast<std::chrono::nanoseconds>(deadline - std::chrono::steady_clock::now()));
}

// How long a servant waits for its own host to hand a new reader the latest
// sample; a host does so within one welcome period.
inline constexpr std::chrono::nanoseconds kLatestSampleTimeout = std::chrono::seconds(1);

// The sample a history-1 stream holds, through a reader opened for it: the
// host hands a new reader its history within one welcome period. Malformed
// samples are skipped; kDeadlineExceeded when none arrives within timeout.
template <class View>
tl::expected<::rosa::direct::Lease<View>, Failure<TransportError>> readLatest(
    tl::expected<::rosa::direct::Reader<View>, Failure<TransportError>> reader, std::chrono::nanoseconds timeout) {
    if (!reader)
        return tl::make_unexpected(reader.error());
    const auto deadline = std::chrono::steady_clock::now() + timeout;
    for (;;) {
        const auto remaining = remainingUntil(deadline);
        auto sample = reader->read(remaining);
        if (sample)
            return std::move(*sample);
        auto reason = sample.error().template getIf<TransportError>();
        if (!reason || reason->get() != TransportError::kInvalidArgument ||
            remaining == std::chrono::nanoseconds::zero())
            return tl::make_unexpected(sample.error());
    }
}

} // namespace rosa::hardware::direct::detail
