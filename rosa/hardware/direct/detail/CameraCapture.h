#pragma once

#include <algorithm>
#include <chrono>
#include <vector>

#include "rosa/direct/Reader.h"
#include "rosa/hardware/direct/Camera.h"

namespace rosa::hardware::direct::detail {

// The next valid frame of each reader, in order, all within one timeout;
// kTimeout when one does not arrive in time. Readers are opened before the
// call, so frames written earlier are not returned.
inline CapturesResult readNextFrames(std::vector<::rosa::direct::Reader<CameraFrame>>& readers,
                                     std::chrono::nanoseconds timeout) {
    using CaptureFailure = Failure<CaptureError, TransportError>;
    const auto deadline = std::chrono::steady_clock::now() + timeout;
    std::vector<::rosa::direct::Lease<CameraFrame>> frames;
    frames.reserve(readers.size());
    for (auto& reader : readers) {
        for (;;) {
            const auto remaining = std::max(
                std::chrono::nanoseconds::zero(),
                std::chrono::duration_cast<std::chrono::nanoseconds>(deadline - std::chrono::steady_clock::now()));
            auto frame = reader.read(remaining);
            if (frame) {
                frames.push_back(std::move(*frame));
                break;
            }
            const auto reason = frame.error().getIf<TransportError>();
            const auto error = reason ? reason->get() : TransportError::kUnknown;
            // A malformed frame is skipped; the next one may still come in time.
            if (error == TransportError::kInvalidArgument && remaining > std::chrono::nanoseconds::zero())
                continue;
            if (error == TransportError::kDeadlineExceeded || error == TransportError::kInvalidArgument)
                return ::tl::make_unexpected(CaptureFailure(CaptureError::kTimeout));
            return ::tl::make_unexpected(CaptureFailure(error));
        }
    }
    return frames;
}

} // namespace rosa::hardware::direct::detail
