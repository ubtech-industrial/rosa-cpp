#include "rosa/hardware/direct/detail/ChassisWire.h"

#include <cmath>

#include "rosa/hardware/direct/detail/WireValues.h"

namespace rosa::hardware::direct::detail {
namespace {
using wire::assign;
using wire::flag;
using wire::read;

constexpr uint8_t kCapFreeDrive = 1u << 0;
constexpr uint8_t kCapParkingBrake = 1u << 1;
constexpr uint8_t kAllChassisCaps = kCapFreeDrive | kCapParkingBrake;
} // namespace

bool toWire(const ChassisDescriptor& value, ChassisDescriptorWire& wire) {
    wire = ChassisDescriptorWire{};
    wire.kinematics = value.kinematics;
    wire.maxLinearXMeterPerSec = value.maxLinearXMeterPerSec;
    wire.maxLinearYMeterPerSec = value.maxLinearYMeterPerSec;
    wire.maxAngularZRadPerSec = value.maxAngularZRadPerSec;
    wire.defaultWatchdogTimeoutNs = value.defaultWatchdogTimeout.count();
    uint8_t mask = 0;
    for (ChassisCapability cap : value.supportedCapabilities) {
        switch (cap) {
        case ChassisCapability::kFreeDrive:
            mask |= kCapFreeDrive;
            break;
        case ChassisCapability::kParkingBrake:
            mask |= kCapParkingBrake;
            break;
        default:
            return false;
        }
    }
    wire.capabilitiesMask = mask;
    return assign(wire.baseFrameId, value.baseFrameId) && assign(wire.odometryFrameId, value.odometryFrameId);
}

void toWire(const ChassisStatus& value, ChassisStatusWire& wire) {
    wire = ChassisStatusWire{};
    wire.sampledAt = value.sampledAt;
    wire.state = value.state;
    wire.driveMode = value.driveMode;
    wire.moving = flag(value.moving);
}

::tl::optional<ChassisDescriptor> fromWire(const ChassisDescriptorWire& wire) {
    if ((wire.capabilitiesMask & ~kAllChassisCaps) != 0)
        return ::tl::nullopt;
    ChassisDescriptor value;
    value.kinematics = wire.kinematics;
    value.maxLinearXMeterPerSec = wire.maxLinearXMeterPerSec;
    value.maxLinearYMeterPerSec = wire.maxLinearYMeterPerSec;
    value.maxAngularZRadPerSec = wire.maxAngularZRadPerSec;
    value.defaultWatchdogTimeout = std::chrono::nanoseconds(wire.defaultWatchdogTimeoutNs);
    if (!knownEnumerator(wire.kinematics) || !read(wire.baseFrameId, value.baseFrameId, false) ||
        !read(wire.odometryFrameId, value.odometryFrameId, false))
        return ::tl::nullopt;
    if (wire.capabilitiesMask & kCapFreeDrive)
        value.supportedCapabilities.insert(ChassisCapability::kFreeDrive);
    if (wire.capabilitiesMask & kCapParkingBrake)
        value.supportedCapabilities.insert(ChassisCapability::kParkingBrake);
    if (!validDescriptor(value))
        return ::tl::nullopt;
    return value;
}

::tl::optional<ChassisStatus> fromWire(const ChassisStatusWire& wire) {
    ChassisStatus value;
    value.sampledAt = wire.sampledAt;
    value.state = wire.state;
    value.driveMode = wire.driveMode;
    if (!validUptime(wire.sampledAt) || !knownEnumerator(wire.state) || !knownEnumerator(wire.driveMode) ||
        !read(wire.moving, value.moving))
        return ::tl::nullopt;
    return value;
}

bool validDescriptor(const ChassisDescriptor& descriptor) noexcept {
    if (!knownEnumerator(descriptor.kinematics))
        return false;
    if (descriptor.baseFrameId.size() > kMaxTextLength || descriptor.odometryFrameId.size() > kMaxTextLength)
        return false;
    if (!std::isfinite(descriptor.maxLinearXMeterPerSec) || descriptor.maxLinearXMeterPerSec < 0.0 ||
        !std::isfinite(descriptor.maxLinearYMeterPerSec) || descriptor.maxLinearYMeterPerSec < 0.0 ||
        !std::isfinite(descriptor.maxAngularZRadPerSec) || descriptor.maxAngularZRadPerSec < 0.0)
        return false;
    if (descriptor.kinematics == DriveKinematics::kDifferential && descriptor.maxLinearYMeterPerSec != 0.0)
        return false;
    if (descriptor.defaultWatchdogTimeout <= std::chrono::nanoseconds::zero())
        return false;
    for (ChassisCapability cap : descriptor.supportedCapabilities)
        if (!knownEnumerator(cap))
            return false;
    return true;
}

} // namespace rosa::hardware::direct::detail
