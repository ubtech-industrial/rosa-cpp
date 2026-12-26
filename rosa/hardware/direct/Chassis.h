#pragma once

#include <stdint.h>

#include <chrono>
#include <string>
#include <string_view>
#include <tl/expected.hpp>
#include <tl/optional.hpp>
#include <type_traits>
#include <unordered_set>

#include "rosa/ErrorHandling.h"
#include "rosa/StateView.h"
#include "rosa/direct/Layout.h"
#include "rosa/direct/Payload.h"
#include "rosa/hardware/direct/Common.h"
#include "rosa/hardware/direct/DirectChannel.h"
#include "rosa/remote/TransportError.h"
#include "rosa/spatial/direct/Geometry.h"

// On-board wheeled chassis with zero-copy odometry in transport-owned memory.
// Same vocabulary as rosa/hardware/Chassis.h (the cross-board RPC contract),
// without depending on it.
namespace rosa::hardware::direct {

// Same names and values as in rosa/hardware/Chassis.h; checked by the contract tests.
enum class ChassisState {
    kStandby = 0,
    kActive = 1,
    kSafetyStopActive = 2,
    kFaulted = 3,
};
inline constexpr std::string_view toString(ChassisState value) noexcept {
    switch (value) {
    case ChassisState::kStandby:
        return "Standby";
    case ChassisState::kActive:
        return "Active";
    case ChassisState::kSafetyStopActive:
        return "SafetyStopActive";
    case ChassisState::kFaulted:
        return "Faulted";
    }
    return {};
}

enum class ChassisDriveMode {
    kPowered = 0,
    kFreeDrive = 1,
    kParked = 2,
};
inline constexpr std::string_view toString(ChassisDriveMode value) noexcept {
    switch (value) {
    case ChassisDriveMode::kPowered:
        return "Powered";
    case ChassisDriveMode::kFreeDrive:
        return "FreeDrive";
    case ChassisDriveMode::kParked:
        return "Parked";
    }
    return {};
}

enum class DriveKinematics {
    kDifferential = 0,
    kHolonomic = 1,
};
inline constexpr std::string_view toString(DriveKinematics value) noexcept {
    switch (value) {
    case DriveKinematics::kDifferential:
        return "Differential";
    case DriveKinematics::kHolonomic:
        return "Holonomic";
    }
    return {};
}

enum class ChassisCapability {
    kFreeDrive = 0,
    kParkingBrake = 1,
};
inline constexpr std::string_view toString(ChassisCapability value) noexcept {
    switch (value) {
    case ChassisCapability::kFreeDrive:
        return "FreeDrive";
    case ChassisCapability::kParkingBrake:
        return "ParkingBrake";
    }
    return {};
}

enum class ChassisError {
    kSafetyStopActive = 0,
    kHardwareFault = 1,
    kInvalidParameters = 2,
    kParameterOutOfRange = 3,
    kNonHolonomicConstraintViolation = 4,
    kUnsupportedCapability = 5,
    kChassisMoving = 6,
    kInvalidDriveMode = 7,
    kControlConflict = 8,
    kUnknown = 9,
};
inline constexpr std::string_view toString(ChassisError value) noexcept {
    switch (value) {
    case ChassisError::kSafetyStopActive:
        return "SafetyStopActive";
    case ChassisError::kHardwareFault:
        return "HardwareFault";
    case ChassisError::kInvalidParameters:
        return "InvalidParameters";
    case ChassisError::kParameterOutOfRange:
        return "ParameterOutOfRange";
    case ChassisError::kNonHolonomicConstraintViolation:
        return "NonHolonomicConstraintViolation";
    case ChassisError::kUnsupportedCapability:
        return "UnsupportedCapability";
    case ChassisError::kChassisMoving:
        return "ChassisMoving";
    case ChassisError::kInvalidDriveMode:
        return "InvalidDriveMode";
    case ChassisError::kControlConflict:
        return "ControlConflict";
    case ChassisError::kUnknown:
        return "Unknown";
    }
    return {};
}

struct ChassisDescriptor {
    DriveKinematics kinematics{};
    std::string baseFrameId{};
    std::string odometryFrameId{};
    double maxLinearXMeterPerSec{};
    double maxLinearYMeterPerSec{};
    double maxAngularZRadPerSec{};
    std::chrono::nanoseconds defaultWatchdogTimeout{};
    std::unordered_set<ChassisCapability> supportedCapabilities{};
};

struct ChassisStatus {
    Uptime sampledAt{};
    ChassisState state{};
    ChassisDriveMode driveMode{};
    bool moving{};
};

// One dead-reckoning odometry estimate in transport memory (nav_msgs/Odometry).
struct Odometry {
    Odometry() noexcept {
    }
    Uptime sampledAt{};
    FrameId frameId{};
    FrameId childFrameId{};
    ::rosa::spatial::direct::Pose3WithCovariance pose{};
    ::rosa::spatial::direct::Twist3WithCovariance twist{};

    bool valid() const noexcept;
};

using ChassisFailure = ::rosa::ErrorInfo<::rosa::remote::TransportError>;
using ChassisOpFailure = ::rosa::ErrorInfo<::rosa::ErrorSet<ChassisError, ::rosa::remote::TransportError>>;
using ChassisResult = ::tl::expected<void, ChassisOpFailure>;
using ChassisStatusView = ::rosa::StateView<ChassisStatus, ::rosa::remote::TransportError>;

// The on-board wheeled chassis. Thread-safe; commands are serialized. Readers,
// leases and views stay valid after the interface object is destroyed.
class Chassis {
   protected:
    Chassis() = default;

   public:
    using FailureType = ChassisFailure;
    using OpFailureType = ChassisOpFailure;
    Chassis(const Chassis&) = delete;
    Chassis& operator=(const Chassis&) = delete;
    Chassis(Chassis&&) = delete;
    Chassis& operator=(Chassis&&) = delete;
    virtual ~Chassis() = default;

    virtual ::tl::expected<ChassisDescriptor, FailureType> queryDescriptor() const = 0;
    virtual ChassisResult drive(const ::rosa::spatial::direct::Twist2& velocity,
                                ::tl::optional<std::chrono::nanoseconds> watchdogTimeout = ::tl::nullopt) = 0;
    virtual ChassisResult stopControlled() = 0;
    virtual ChassisResult setDriveMode(ChassisDriveMode mode) = 0;
    virtual ChassisResult resetOdometry(
        const ::tl::optional<::rosa::spatial::direct::Pose2>& newPose = ::tl::nullopt) = 0;
    virtual ::tl::expected<ChassisStatusView, FailureType> observeStatus() const = 0;
    // Retained history-1 stream: call latestRetained() for the latest snapshot
    // and read()/listen() for live updates.
    virtual ::tl::expected<::rosa::hardware::direct::Reader<Odometry>, FailureType> observeOdometry() const = 0;
};

} // namespace rosa::hardware::direct

namespace rosa::direct {
template <>
struct LayoutTraits<::rosa::hardware::direct::Odometry> {
    static constexpr uint64_t id = 0x524f534100140004ULL;
};
} // namespace rosa::direct
static_assert(std::is_trivially_copyable_v<::rosa::hardware::direct::Odometry>);
