#pragma once

#include <stdint.h>

#include <tl/optional.hpp>
#include <type_traits>

#include "rosa/direct/Values.h"
#include "rosa/hardware/direct/Chassis.h"

// Wire schema of the iceoryx2 direct chassis binding: fixed-size, pointer-free
// mirrors of the public chassis values; odometry travels as it is. Both ends
// must be built from the same revision; layouts change together with the v1
// prefix. Received bytes are untrusted: read them once into private memory,
// then convert with fromWire, which checks every length, enumerator and flag
// byte.
namespace rosa::hardware::direct::detail {

using ChassisId = ::rosa::direct::InplaceString<kMaxChassisIdLength>;

struct ChassisDeviceInfoWire {
    ChassisId chassisId{};
    ChassisKinematicType kinematicType{};
    double maxLinearSpeedX{};
    double maxLinearSpeedY{};
    double maxAngularSpeedZ{};
    ::rosa::direct::InplaceOptional<double> wheelBase{};
    ::rosa::direct::InplaceOptional<double> trackWidth{};
};
struct ChassisStatusWire {
    WallTimestamp timestamp{};
    ChassisMode mode{};
    uint8_t moving{};
    uint8_t estop{};
    uint8_t fault{};
    // Whether the chassis wrote odometry since it was served; not part of the
    // public status, it lets getLatestOdometry answer without waiting.
    uint8_t odometryWritten{};
};
struct DriveRequest {
    ChassisVelocity velocity{};
    ::rosa::direct::InplaceOptional<int64_t> watchdogTimeoutNs{};
};
using ResetOdometryRequest = ::rosa::direct::InplaceOptional<::rosa::geometry::direct::Pose>;

static_assert(std::is_trivially_copyable<ChassisDeviceInfoWire>::value, "wire type");
static_assert(std::is_trivially_copyable<ChassisStatusWire>::value, "wire type");
static_assert(std::is_trivially_copyable<DriveRequest>::value, "wire type");
static_assert(std::is_trivially_copyable<ResetOdometryRequest>::value, "wire type");
static_assert(std::is_trivially_copyable<Odometry>::value, "wire type");

// false when the chassis id exceeds the transport limit.
bool toWire(const ChassisDeviceInfo& value, ChassisDeviceInfoWire& wire);
void toWire(const ChassisStatus& value, bool odometryWritten, ChassisStatusWire& wire);
// nullopt unless every length, enumerator and flag byte is well formed.
::tl::optional<ChassisDeviceInfo> fromWire(const ChassisDeviceInfoWire& wire);
::tl::optional<ChassisStatus> fromWire(const ChassisStatusWire& wire);

// A description a chassis can be served with: an id within the transport
// limit, a known kinematic type, finite non-negative speed limits (no lateral
// one for a base that cannot strafe) and finite positive dimensions.
bool validInfo(const ChassisDeviceInfo& info) noexcept;

} // namespace rosa::hardware::direct::detail
