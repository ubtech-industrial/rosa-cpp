#pragma once

#include <algorithm>
#include <chrono>
#include <tl/expected.hpp>
#include <utility>

#include "rosa/ErrorHandling.h"
#include "rosa/direct/Lease.h"
#include "rosa/hardware/direct/DirectChannel.h"
#include "rosa/remote/TransportError.h"

namespace rosa::hardware::direct::detail {

inline std::chrono::nanoseconds remainingUntil(std::chrono::steady_clock::time_point deadline) noexcept {
    return std::max(std::chrono::nanoseconds::zero(),
                    std::chrono::duration_cast<std::chrono::nanoseconds>(deadline - std::chrono::steady_clock::now()));
}

inline constexpr std::chrono::nanoseconds kLatestSampleTimeout = std::chrono::seconds(1);

// Reads the retained sample from a history-1 stream immediately when present,
// otherwise waits up to timeout for a sample to arrive.
template <class View>
tl::expected<::rosa::direct::Lease<View>, ::rosa::ErrorInfo<::rosa::remote::TransportError>> readLatest(
    tl::expected<::rosa::hardware::direct::Reader<View>, ::rosa::ErrorInfo<::rosa::remote::TransportError>> reader,
    std::chrono::nanoseconds timeout) {
    if (!reader)
        return tl::make_unexpected(reader.error());
    auto retained = reader->latestRetained();
    if (retained && *retained)
        return std::move(**retained);
    if (!retained) {
        auto reason = retained.error().template getIf<::rosa::remote::TransportError>();
        if (!reason || *reason != ::rosa::remote::TransportError::kProtocol)
            return tl::make_unexpected(retained.error());
    }
    const auto deadline = std::chrono::steady_clock::now() + timeout;
    for (;;) {
        const auto remaining = remainingUntil(deadline);
        auto sample = reader->read(remaining);
        if (sample)
            return std::move(*sample);
        auto reason = sample.error().template getIf<::rosa::remote::TransportError>();
        if (!reason || *reason != ::rosa::remote::TransportError::kProtocol ||
            remaining == std::chrono::nanoseconds::zero())
            return tl::make_unexpected(sample.error());
    }
}

} // namespace rosa::hardware::direct::detail
