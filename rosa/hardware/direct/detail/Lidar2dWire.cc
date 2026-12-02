#include "rosa/hardware/direct/detail/Lidar2dWire.h"

#include <cmath>

#include "rosa/hardware/direct/detail/WireValues.h"

namespace rosa::hardware::direct::detail {
namespace {
using wire::assign;
using wire::flag;
using wire::read;

bool nonNegative(double value) noexcept {
    return std::isfinite(value) && value >= 0;
}
} // namespace

bool toWire(const Lidar2DDeviceInfo& value, Lidar2DDeviceInfoWire& wire) {
    wire = Lidar2DDeviceInfoWire{};
    wire.minFrequency = value.minFrequency;
    wire.maxFrequency = value.maxFrequency;
    wire.minRange = value.minRange;
    wire.maxRange = value.maxRange;
    wire.supportsIntensity = flag(value.supportsIntensity);
    return assign(wire.sensorId, value.sensorId) && assign(wire.vendor, value.vendor) &&
           assign(wire.model, value.model);
}

bool toWire(const Lidar2DStatus& value, bool scansWritten, Lidar2DStatusWire& wire) {
    wire = Lidar2DStatusWire{};
    wire.timestamp = value.timestamp;
    wire.state = value.state;
    wire.currentFrequency = value.currentFrequency;
    wire.motorRpm = value.motorRpm;
    wire.scansWritten = flag(scansWritten);
    return assign(wire.sensorId, value.sensorId);
}

::tl::optional<Lidar2DDeviceInfo> fromWire(const Lidar2DDeviceInfoWire& wire) {
    Lidar2DDeviceInfo value;
    value.minFrequency = wire.minFrequency;
    value.maxFrequency = wire.maxFrequency;
    value.minRange = wire.minRange;
    value.maxRange = wire.maxRange;
    if (!read(wire.sensorId, value.sensorId, true) || !read(wire.vendor, value.vendor) ||
        !read(wire.model, value.model) || !read(wire.supportsIntensity, value.supportsIntensity))
        return ::tl::nullopt;
    return value;
}

::tl::optional<Lidar2DStatus> fromWire(const Lidar2DStatusWire& wire) {
    Lidar2DStatus value;
    value.timestamp = wire.timestamp;
    value.state = wire.state;
    value.currentFrequency = wire.currentFrequency;
    if (!knownEnumerator(wire.state) || !read(wire.sensorId, value.sensorId, true) ||
        !read(wire.motorRpm, value.motorRpm) || wire.scansWritten > 1)
        return ::tl::nullopt;
    return value;
}

bool validInfo(const Lidar2DDeviceInfo& info) noexcept {
    Lidar2DDeviceInfoWire wire;
    return !info.sensorId.empty() && toWire(info, wire) && std::isfinite(info.minFrequency) &&
           std::isfinite(info.maxFrequency) && info.minFrequency > 0 && info.minFrequency <= info.maxFrequency &&
           nonNegative(info.minRange) && nonNegative(info.maxRange) && info.minRange <= info.maxRange;
}

bool validRotation(double frequency, const ::tl::optional<double>& motorRpm) noexcept {
    return nonNegative(frequency) && (!motorRpm || nonNegative(*motorRpm));
}

} // namespace rosa::hardware::direct::detail
