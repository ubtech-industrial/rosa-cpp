#pragma once

#include <stddef.h>
#include <stdint.h>

#include <chrono>
#include <string>
#include <string_view>
#include <tl/expected.hpp>
#include <tl/optional.hpp>

#include "rosa/ErrorHandling.h"
#include "rosa/StateView.h"
#include "rosa/direct/Lease.h"
#include "rosa/direct/Reader.h"
#include "rosa/direct/Values.h"
#include "rosa/geometry/direct/Geometry.h"
#include "rosa/hardware/direct/Common.h"

// The on-board mobile base, with odometry kept in transport-owned memory end
// to end. Same vocabulary as rosa/hardware/Chassis.h (the cross-board RPC
// contract), without depending on it: every call is synchronous, odometry
// arrives as leases the chassis wrote in place, the low-rate status is a
// StateView.
namespace rosa::hardware::direct {

// Same names and values as in rosa/hardware/Chassis.h; checked by the contract tests.
enum class ChassisKinematicType {
    kDifferential = 0,
    kOmnidirectional = 1,
    kMecanum = 2,
    kAckermann = 3,
};
// Empty for a value that is not an enumerator.
inline constexpr std::string_view toString(ChassisKinematicType value) noexcept {
    switch (value) {
    case ChassisKinematicType::kDifferential:
        return "Differential";
    case ChassisKinematicType::kOmnidirectional:
        return "Omnidirectional";
    case ChassisKinematicType::kMecanum:
        return "Mecanum";
    case ChassisKinematicType::kAckermann:
        return "Ackermann";
    }
    return {};
}
// Differential and Ackermann bases cannot strafe.
inline constexpr bool holonomic(ChassisKinematicType value) noexcept {
    return value == ChassisKinematicType::kOmnidirectional || value == ChassisKinematicType::kMecanum;
}

enum class DriveError {
    kEStopped = 0,
    kFaulted = 1,
    kVelocityOutOfLimit = 2,
    kNonHolonomicConstraintViolation = 3,
};
inline constexpr std::string_view toString(DriveError value) noexcept {
    switch (value) {
    case DriveError::kEStopped:
        return "EStopped";
    case DriveError::kFaulted:
        return "Faulted";
    case DriveError::kVelocityOutOfLimit:
        return "VelocityOutOfLimit";
    case DriveError::kNonHolonomicConstraintViolation:
        return "NonHolonomicConstraintViolation";
    }
    return {};
}

enum class FreeDriveError {
    kEStopped = 0,
    kFaulted = 1,
};
inline constexpr std::string_view toString(FreeDriveError value) noexcept {
    switch (value) {
    case FreeDriveError::kEStopped:
        return "EStopped";
    case FreeDriveError::kFaulted:
        return "Faulted";
    }
    return {};
}

enum class ParkError {
    kMoving = 0,
    kFaulted = 1,
};
inline constexpr std::string_view toString(ParkError value) noexcept {
    switch (value) {
    case ParkError::kMoving:
        return "Moving";
    case ParkError::kFaulted:
        return "Faulted";
    }
    return {};
}

enum class ResetEstopError {
    kEstopPhysicalActive = 0,
    kFaulted = 1,
};
inline constexpr std::string_view toString(ResetEstopError value) noexcept {
    switch (value) {
    case ResetEstopError::kEstopPhysicalActive:
        return "EstopPhysicalActive";
    case ResetEstopError::kFaulted:
        return "Faulted";
    }
    return {};
}

enum class ResetOdometryError {
    kFaulted = 0,
};
inline constexpr std::string_view toString(ResetOdometryError value) noexcept {
    switch (value) {
    case ResetOdometryError::kFaulted:
        return "Faulted";
    }
    return {};
}

enum class ChassisMode {
    kAutonomous = 0,
    kFreeDrive = 1,
    kParked = 2,
    kEStopped = 3,
};
inline constexpr std::string_view toString(ChassisMode value) noexcept {
    switch (value) {
    case ChassisMode::kAutonomous:
        return "Autonomous";
    case ChassisMode::kFreeDrive:
        return "FreeDrive";
    case ChassisMode::kParked:
        return "Parked";
    case ChassisMode::kEStopped:
        return "EStopped";
    }
    return {};
}

// Transport limit of the chassis id; a longer one is rejected when served.
inline constexpr size_t kMaxChassisIdLength = 48;

struct ChassisDeviceInfo {
    std::string chassisId{};
    ChassisKinematicType kinematicType{};
    // m/s, m/s (0 for a non-holonomic base) and rad/s.
    double maxLinearSpeedX{};
    double maxLinearSpeedY{};
    double maxAngularSpeedZ{};
    // Meters.
    ::tl::optional<double> wheelBase{};
    ::tl::optional<double> trackWidth{};
};

// Base frame, REP 103: x forward (m/s), y left (m/s), z counter-clockwise yaw rate (rad/s).
struct ChassisVelocity {
    double linearX{};
    double linearY{};
    double angularZ{};
};

struct ChassisStatus {
    WallTimestamp timestamp{};
    ChassisMode mode{};
    bool moving{};
    bool estop{};
    bool fault{};
};

// One dead-reckoning estimate in transport memory, as nav_msgs/Odometry.
// Readers get it as `const Odometry` through a Lease; the chassis fills it in
// place through a Loan.
struct Odometry {
    WallTimestamp timestamp{};
    // Typically `odom`.
    FrameId frameId{};
    // Typically `base_link` or `base_footprint`.
    FrameId childFrameId{};
    // Relative to frameId.
    ::rosa::geometry::direct::PoseWithCovariance pose{};
    // In childFrameId.
    ::rosa::geometry::direct::TwistWithCovariance twist{};
    // Frame ids within their capacity and every number finite.
    bool valid() const noexcept;
};

using ChassisFailure = Failure<TransportError>;
using DriveResult = ::tl::expected<void, Failure<DriveError, TransportError>>;
using FreeDriveResult = ::tl::expected<void, Failure<FreeDriveError, TransportError>>;
using ParkResult = ::tl::expected<void, Failure<ParkError, TransportError>>;
using ResetEstopResult = ::tl::expected<void, Failure<ResetEstopError, TransportError>>;
using ResetOdometryResult = ::tl::expected<void, Failure<ResetOdometryError, TransportError>>;
// The status changes rarely and is copied: snapshot() is the latest value
// (stale with the reason while the chassis is unreachable), observe() follows
// changes.
using ChassisStatusView = ::rosa::StateView<ChassisStatus, ::rosa::Issue<TransportError>>;

// The robot's single mobile base. Thread-safe; the calls that act on the base
// are serialized. Readers and leases stay valid after the chassis object is
// destroyed. While the chassis is not there, every call fails with kUnavailable.
//
//            drive                 park (not moving)
//   Parked ────────► Autonomous ──────────────────► Parked
//     │ ▲  enterFreeDrive │ ▲ drive / stop
//     │ └── park ──── FreeDrive
//     └──── any ── estop / physical button ──► EStopped ── resetEstop ──► Parked
class Chassis {
   protected:
    Chassis() = default;

   public:
    using FailureType = ChassisFailure;
    Chassis(const Chassis&) = delete;
    Chassis& operator=(const Chassis&) = delete;
    Chassis(Chassis&&) = delete;
    Chassis& operator=(Chassis&&) = delete;
    virtual ~Chassis() = default;

    virtual ::tl::expected<ChassisDeviceInfo, FailureType> getDeviceInfo() = 0;
    // Takes the base out of Parked or FreeDrive into Autonomous. Without a
    // further drive within watchdogTimeout (nullopt: the chassis' default),
    // the chassis stops as by stop(). kInvalidArgument for a timeout that is
    // not positive. kNonHolonomicConstraintViolation for linearY on a base
    // that cannot strafe, kVelocityOutOfLimit for a component beyond the
    // device's limits or not finite.
    virtual DriveResult drive(const ChassisVelocity& velocity,
                              ::tl::optional<std::chrono::nanoseconds> watchdogTimeout = ::tl::nullopt) = 0;
    // Decelerates to zero and holds it with the drives active; from FreeDrive
    // it re-engages the drives into Autonomous. Parked and EStopped are left
    // as they are.
    virtual ::tl::expected<void, FailureType> stop() = 0;
    virtual FreeDriveResult enterFreeDrive() = 0;
    // From EStopped it succeeds and leaves the base emergency stopped.
    virtual ParkResult park() = 0;
    virtual ::tl::expected<void, FailureType> estop() = 0;
    // Back to Parked; succeeds without acting when not emergency stopped.
    virtual ResetEstopResult resetEstop() = 0;
    // nullopt resets to the origin; kInvalidArgument for a pose that is not
    // finite or an orientation of zero norm.
    virtual ResetOdometryResult resetOdometry(
        const ::tl::optional<::rosa::geometry::direct::Pose>& newPose = ::tl::nullopt) = 0;
    // The snapshot is current from the first value the chassis publishes.
    virtual ::tl::expected<ChassisStatusView, FailureType> observeStatus() = 0;
    // Every estimate from now on, in order, read in place.
    virtual ::tl::expected<::rosa::direct::Reader<Odometry>, FailureType> observeOdometry() = 0;
    // The estimate the chassis wrote last, read in place; an empty Lease when
    // it wrote none since it was served. A proxy learns of the first write
    // from the status, so a call right after it may still find none.
    virtual ::tl::expected<::rosa::direct::Lease<Odometry>, FailureType> getLatestOdometry() = 0;
};

} // namespace rosa::hardware::direct
