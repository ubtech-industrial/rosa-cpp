#pragma once

#include <stdint.h>

#include <tl/optional.hpp>
#include <type_traits>

#include "rosa/direct/Values.h"
#include "rosa/hardware/direct/Imu.h"
#include "rosa/hardware/direct/detail/Lidar2dWire.h"

// Wire schema of the iceoryx2 direct IMU binding: fixed-size, pointer-free
// mirrors of the public IMU values; measurements travel as they are. Both
// ends must be built from the same revision; layouts change together with the
// v1 prefix. Received bytes are untrusted: read them once into private memory,
// then convert with fromWire, which checks every length, enumerator and flag
// byte.
namespace rosa::hardware::direct::detail {

struct ImuDeviceInfoWire {
    SensorId sensorId{};
    ::rosa::direct::InplaceOptional<SensorText> vendor{};
    ::rosa::direct::InplaceOptional<SensorText> model{};
    double nominalRateHz{};
    uint8_t supportsOrientation{};
    uint8_t supportsMagnetometer{};
    uint8_t supportsTemperature{};
};
struct ImuSensorStatusWire {
    SensorId sensorId{};
    WallTimestamp timestamp{};
    ImuSensorState state{};
    // Whether the unit wrote measurements since it was served; not part of
    // the public status, it lets getLatestMeasurement answer without waiting.
    uint8_t measurementsWritten{};
};
struct CalibrateRequest {
    int64_t durationNs{};
};

static_assert(std::is_trivially_copyable<ImuDeviceInfoWire>::value, "wire type");
static_assert(std::is_trivially_copyable<ImuSensorStatusWire>::value, "wire type");
static_assert(std::is_trivially_copyable<CalibrateRequest>::value, "wire type");
static_assert(std::is_trivially_copyable<ImuMeasurement>::value, "wire type");

// false when a string exceeds the transport limits.
bool toWire(const ImuDeviceInfo& value, ImuDeviceInfoWire& wire);
bool toWire(const ImuSensorStatus& value, bool measurementsWritten, ImuSensorStatusWire& wire);
// nullopt unless every length, enumerator and flag byte is well formed.
::tl::optional<ImuDeviceInfo> fromWire(const ImuDeviceInfoWire& wire);
::tl::optional<ImuSensorStatus> fromWire(const ImuSensorStatusWire& wire);

// A description a unit can be served with: an id and texts within the
// transport limits and a finite positive nominal rate.
bool validInfo(const ImuDeviceInfo& info) noexcept;
// A measurement the unit can produce: valid(), and only the modalities it supports.
bool supportedBy(const ImuMeasurement& measurement, const ImuDeviceInfo& info) noexcept;

} // namespace rosa::hardware::direct::detail
