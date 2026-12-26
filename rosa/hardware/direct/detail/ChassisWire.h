#pragma once

#include <stdint.h>

#include <tl/optional.hpp>
#include <type_traits>

#include "rosa/direct/Layout.h"
#include "rosa/direct/Payload.h"
#include "rosa/hardware/direct/Chassis.h"
#include "rosa/hardware/direct/detail/WireValues.h"

namespace rosa::hardware::direct::detail {

struct ChassisDescriptorWire {
    DriveKinematics kinematics{};
    FrameId baseFrameId{};
    FrameId odometryFrameId{};
    double maxLinearXMeterPerSec{};
    double maxLinearYMeterPerSec{};
    double maxAngularZRadPerSec{};
    int64_t defaultWatchdogTimeoutNs{};
    uint8_t capabilitiesMask{};
};

struct ChassisStatusWire {
    ChassisStatusWire() noexcept {
    }
    Uptime sampledAt{};
    ChassisState state{};
    ChassisDriveMode driveMode{};
    uint8_t moving{};
};

struct DriveRequest {
    ::rosa::spatial::direct::Twist2 velocity{};
    ::rosa::direct::InlineOptional<int64_t> watchdogTimeoutNs{};
};

struct SetDriveModeRequest {
    ChassisDriveMode mode{};
};

using ResetOdometryRequest = ::rosa::direct::InlineOptional<::rosa::spatial::direct::Pose2>;

static_assert(std::is_trivially_copyable<ChassisDescriptorWire>::value, "wire type");
static_assert(std::is_trivially_copyable<ChassisStatusWire>::value, "wire type");
static_assert(std::is_trivially_copyable<DriveRequest>::value, "wire type");
static_assert(std::is_trivially_copyable<SetDriveModeRequest>::value, "wire type");
static_assert(std::is_trivially_copyable<ResetOdometryRequest>::value, "wire type");
static_assert(std::is_trivially_copyable<Odometry>::value, "wire type");

bool toWire(const ChassisDescriptor& value, ChassisDescriptorWire& wire);
void toWire(const ChassisStatus& value, ChassisStatusWire& wire);
::tl::optional<ChassisDescriptor> fromWire(const ChassisDescriptorWire& wire);
::tl::optional<ChassisStatus> fromWire(const ChassisStatusWire& wire);

bool validDescriptor(const ChassisDescriptor& descriptor) noexcept;

} // namespace rosa::hardware::direct::detail

namespace rosa::direct {
template <>
struct LayoutTraits<::rosa::hardware::direct::detail::ChassisDescriptorWire> {
    static constexpr uint64_t id = 0x524f534100140001ULL;
};
template <>
struct LayoutTraits<::rosa::hardware::direct::detail::ChassisStatusWire> {
    static constexpr uint64_t id = 0x524f534100140002ULL;
};
template <>
struct LayoutTraits<::rosa::hardware::direct::detail::DriveRequest> {
    static constexpr uint64_t id = 0x524f534100140003ULL;
};
template <>
struct LayoutTraits<::rosa::hardware::direct::detail::SetDriveModeRequest> {
    static constexpr uint64_t id = 0x524f534100140005ULL;
};
} // namespace rosa::direct
