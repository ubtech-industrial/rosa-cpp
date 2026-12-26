#pragma once

#include <memory>
#include <tl/expected.hpp>
#include <vector>

#include "rosa/hardware/direct/Camera.h"
#include "rosa/hardware/direct/DirectChannel.h"

namespace rosa::hardware::direct::detail {

// Internal factory constructing a CameraFrameStream from opened per-stream
// readers and an RAII demand guard.
class CameraFrameStreamAccess {
   public:
    static ::tl::expected<CameraFrameStream, CameraFailure> make(
        std::vector<::rosa::hardware::direct::Reader<CameraFrame>> readers, std::shared_ptr<void> demandGuard);
};

} // namespace rosa::hardware::direct::detail
