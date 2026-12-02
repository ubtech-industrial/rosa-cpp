#include "rosa/hardware/direct/detail/ImuWire.h"

#include <cmath>

#include "rosa/hardware/direct/detail/WireValues.h"

namespace rosa::hardware::direct::detail {
namespace {
using wire::assign;
using wire::flag;
using wire::read;
} // namespace

bool toWire(const ImuDeviceInfo& value, ImuDeviceInfoWire& wire) {
    wire = ImuDeviceInfoWire{};
    wire.nominalRateHz = value.nominalRateHz;
    wire.supportsOrientation = flag(value.supportsOrientation);
    wire.supportsMagnetometer = flag(value.supportsMagnetometer);
    wire.supportsTemperature = flag(value.supportsTemperature);
    return assign(wire.sensorId, value.sensorId) && assign(wire.vendor, value.vendor) &&
           assign(wire.model, value.model);
}

bool toWire(const ImuSensorStatus& value, bool measurementsWritten, ImuSensorStatusWire& wire) {
    wire = ImuSensorStatusWire{};
    wire.timestamp = value.timestamp;
    wire.state = value.state;
    wire.measurementsWritten = flag(measurementsWritten);
    return assign(wire.sensorId, value.sensorId);
}

::tl::optional<ImuDeviceInfo> fromWire(const ImuDeviceInfoWire& wire) {
    ImuDeviceInfo value;
    value.nominalRateHz = wire.nominalRateHz;
    if (!read(wire.sensorId, value.sensorId, true) || !read(wire.vendor, value.vendor) ||
        !read(wire.model, value.model) || !read(wire.supportsOrientation, value.supportsOrientation) ||
        !read(wire.supportsMagnetometer, value.supportsMagnetometer) ||
        !read(wire.supportsTemperature, value.supportsTemperature))
        return ::tl::nullopt;
    return value;
}

::tl::optional<ImuSensorStatus> fromWire(const ImuSensorStatusWire& wire) {
    ImuSensorStatus value;
    value.timestamp = wire.timestamp;
    value.state = wire.state;
    if (!knownEnumerator(wire.state) || !read(wire.sensorId, value.sensorId, true) || wire.measurementsWritten > 1)
        return ::tl::nullopt;
    return value;
}

bool validInfo(const ImuDeviceInfo& info) noexcept {
    ImuDeviceInfoWire wire;
    return !info.sensorId.empty() && toWire(info, wire) && std::isfinite(info.nominalRateHz) && info.nominalRateHz > 0;
}

bool supportedBy(const ImuMeasurement& measurement, const ImuDeviceInfo& info) noexcept {
    return measurement.valid() && (info.supportsOrientation || !measurement.orientation) &&
           (info.supportsMagnetometer || !measurement.magneticField) &&
           (info.supportsTemperature || !measurement.temperature);
}

} // namespace rosa::hardware::direct::detail
