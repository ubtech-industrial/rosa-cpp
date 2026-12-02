#include "rosa/hardware/direct/Chassis.h"

namespace rosa::hardware::direct {

bool Odometry::valid() const noexcept {
    return frameId.valid() && childFrameId.valid() && ::rosa::geometry::direct::finite(pose) &&
           ::rosa::geometry::direct::finite(twist);
}

} // namespace rosa::hardware::direct
