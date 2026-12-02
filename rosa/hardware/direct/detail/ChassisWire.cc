#include "rosa/hardware/direct/detail/ChassisWire.h"

#include <cmath>

#include "rosa/hardware/direct/detail/WireValues.h"

namespace rosa::hardware::direct::detail {
namespace {
using wire::assign;
using wire::flag;
using wire::read;

bool positive(const ::tl::optional<double>& value) noexcept {
    return !value || (std::isfinite(*value) && *value > 0);
}
bool limit(double value) noexcept {
    return std::isfinite(value) && value >= 0;
}
} // namespace

bool toWire(const ChassisDeviceInfo& value, ChassisDeviceInfoWire& wire) {
    wire = ChassisDeviceInfoWire{};
    wire.kinematicType = value.kinematicType;
    wire.maxLinearSpeedX = value.maxLinearSpeedX;
    wire.maxLinearSpeedY = value.maxLinearSpeedY;
    wire.maxAngularSpeedZ = value.maxAngularSpeedZ;
    wire.wheelBase = value.wheelBase;
    wire.trackWidth = value.trackWidth;
    return assign(wire.chassisId, value.chassisId);
}

void toWire(const ChassisStatus& value, bool odometryWritten, ChassisStatusWire& wire) {
    wire = ChassisStatusWire{};
    wire.timestamp = value.timestamp;
    wire.mode = value.mode;
    wire.moving = flag(value.moving);
    wire.estop = flag(value.estop);
    wire.fault = flag(value.fault);
    wire.odometryWritten = flag(odometryWritten);
}

::tl::optional<ChassisDeviceInfo> fromWire(const ChassisDeviceInfoWire& wire) {
    ChassisDeviceInfo value;
    value.kinematicType = wire.kinematicType;
    value.maxLinearSpeedX = wire.maxLinearSpeedX;
    value.maxLinearSpeedY = wire.maxLinearSpeedY;
    value.maxAngularSpeedZ = wire.maxAngularSpeedZ;
    if (!knownEnumerator(wire.kinematicType) || !read(wire.chassisId, value.chassisId, true) ||
        !read(wire.wheelBase, value.wheelBase) || !read(wire.trackWidth, value.trackWidth))
        return ::tl::nullopt;
    return value;
}

::tl::optional<ChassisStatus> fromWire(const ChassisStatusWire& wire) {
    ChassisStatus value;
    value.timestamp = wire.timestamp;
    value.mode = wire.mode;
    if (!knownEnumerator(wire.mode) || !read(wire.moving, value.moving) || !read(wire.estop, value.estop) ||
        !read(wire.fault, value.fault) || wire.odometryWritten > 1)
        return ::tl::nullopt;
    return value;
}

bool validInfo(const ChassisDeviceInfo& info) noexcept {
    return !info.chassisId.empty() && info.chassisId.size() <= kMaxChassisIdLength &&
           knownEnumerator(info.kinematicType) && limit(info.maxLinearSpeedX) && limit(info.maxLinearSpeedY) &&
           limit(info.maxAngularSpeedZ) && (holonomic(info.kinematicType) || info.maxLinearSpeedY == 0) &&
           positive(info.wheelBase) && positive(info.trackWidth);
}

} // namespace rosa::hardware::direct::detail
