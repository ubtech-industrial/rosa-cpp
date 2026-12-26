#include "rosa/hardware/direct/Chassis.h"

namespace rosa::hardware::direct {

bool Odometry::valid() const noexcept {
    return validUptime(sampledAt) && frameId.isValid() && childFrameId.isValid() &&
           ::rosa::spatial::direct::finite(pose) && ::rosa::spatial::direct::finite(twist);
}

} // namespace rosa::hardware::direct
