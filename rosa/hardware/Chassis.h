// ts2x-generated: DO NOT EDIT.
#pragma once

#include <async++.h>
#include <rosa/ErrorHandling.h>
#include <rosa/StateView.h>
#include <stdint.h>

#include <chrono>
#include <string>
#include <string_view>
#include <tl/expected.hpp>
#include <tl/optional.hpp>

#include "rosa/geometry/GeometryTypes.h"

namespace rosa::hardware {

struct ChassisDeviceInfo;
enum class DriveError;
struct ChassisVelocity;
enum class FreeDriveError;
enum class ParkError;
enum class ResetEstopError;
enum class ResetOdometryError;
struct ChassisStatus;
struct Odometry;
/**
 * The single mobile base / chassis of the robot.
 *
 * @par Remarks
 * Controls robot planar locomotion, parking brakes, human push mode, and dead-reckoning odometry.
 * As a singular robot subsystem, this interface is exposed directly across process boundaries.
 */
class Chassis {
   protected:
    Chassis() = default;

   public:
    Chassis(const Chassis&) = delete;
    Chassis& operator=(const Chassis&) = delete;
    Chassis(Chassis&&) = delete;
    Chassis& operator=(Chassis&&) = delete;
    virtual ~Chassis() = default;

    /**
     * Gets mechanical kinematics specifications and velocity constraints.
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     */
    virtual ::async::task<::tl::expected<ChassisDeviceInfo, ::rosa::Failure<::rosa::TransportError>>>
    getDeviceInfo() = 0;
    /**
     * Commands target planar velocities with a safety watchdog timeout.
     *
     * @par Remarks
     * Automatically switches the chassis from `Parked` to `Autonomous` if drives are ready.
     * If no subsequent motion command arrives within `watchdogTimeout`, the chassis smoothly stops.
     * When `watchdogTimeout` is `none`, the system default timeout applies.
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param velocity Commanded velocity (x forward, y strafe, z yaw rate).
     * @param watchdogTimeout Valid duration before stopping automatically.
     * @throws @ref DriveError::EStopped Emergency stop is engaged.
     * @throws @ref DriveError::Faulted Powertrain or motor drive faulted.
     * @throws @ref DriveError::VelocityOutOfLimit Commanded speed exceeds limits.
     * @throws @ref DriveError::NonHolonomicConstraintViolation Lateral speed commanded on a non-holonomic base.
     */
    virtual ::async::task<::tl::expected<void, ::rosa::Failure<DriveError, ::rosa::TransportError>>> drive(
        ChassisVelocity velocity, ::tl::optional<::std::chrono::duration<int64_t, ::std::nano>> watchdogTimeout) = 0;
    /**
     * Smoothly decelerates the chassis to a complete stop and maintains zero velocity.
     *
     * @par Remarks
     * Keeps servo drives active and holding zero speed without locking mechanical brakes.
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     */
    virtual ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>> stop() = 0;
    /**
     * Enters manual push / free-drive mode.
     *
     * @par Remarks
     * Disengages mechanical brakes and puts wheel drives into zero-torque / free-wheeling state,
     * enabling humans to push the robot smoothly by hand.
     * Wheel encoders and dead-reckoning odometry continue accumulating and publishing.
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @throws @ref FreeDriveError::EStopped Cannot release brakes while emergency stop is active.
     * @throws @ref FreeDriveError::Faulted Hardware fault prevents releasing brakes.
     */
    virtual ::async::task<::tl::expected<void, ::rosa::Failure<FreeDriveError, ::rosa::TransportError>>>
    enterFreeDrive() = 0;
    /**
     * Engages mechanical parking brakes to prevent slippage and unintended motion.
     *
     * @par Remarks
     * Shuts down active driving and enters `Parked` mode.
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @throws @ref ParkError::Moving Cannot engage parking brakes while chassis is in motion.
     * @throws @ref ParkError::Faulted Brake engagement failed.
     */
    virtual ::async::task<::tl::expected<void, ::rosa::Failure<ParkError, ::rosa::TransportError>>> park() = 0;
    /**
     * Triggers an immediate emergency stop, engaging maximum braking.
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     */
    virtual ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>> estop() = 0;
    /**
     * Clears the emergency stop latch.
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @throws @ref ResetEstopError::EstopPhysicalActive Physical emergency button remains depressed.
     * @throws @ref ResetEstopError::Faulted Hardware fault prevents clearing emergency stop.
     */
    virtual ::async::task<::tl::expected<void, ::rosa::Failure<ResetEstopError, ::rosa::TransportError>>>
    resetEstop() = 0;
    /**
     * Resets the dead-reckoning odometry accumulator.
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param newPose Target reference pose. When `none`, resets odometry origin to zero.
     * @throws @ref ResetOdometryError::Faulted Failed to reset state estimators.
     */
    virtual ::async::task<::tl::expected<void, ::rosa::Failure<ResetOdometryError, ::rosa::TransportError>>>
    resetOdometry(::tl::optional<::rosa::geometry::Pose> newPose) = 0;
    /**
     * Observes operational mode, brake status, and safety state.
     */
    virtual ::rosa::StateView<ChassisStatus, ::rosa::Issue<::rosa::TransportError>> observeStatus() = 0;
    /**
     * Observes estimated odometric position, orientation, and spatial twist.
     */
    virtual ::rosa::StateView<Odometry, ::rosa::Issue<::rosa::TransportError>> observeOdometry() = 0;
};

/**
 * Drive kinematics categories.
 */
enum class ChassisKinematicType {
    kDifferential = 0,
    kOmnidirectional = 1,
    kMecanum = 2,
    kAckermann = 3,
};

inline constexpr ::std::string_view toString(ChassisKinematicType value) noexcept {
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

/**
 * Mechanical and kinematic specifications of the chassis.
 */
struct ChassisDeviceInfo {
    /**
     * Logical chassis identifier.
     */
    ::std::string chassisId{};
    /**
     * Drive kinematics type.
     */
    ChassisKinematicType kinematicType{};
    /**
     * Maximum supported forward speed in m/s.
     */
    double maxLinearSpeedX{};
    /**
     * Maximum supported lateral strafing speed in m/s (0 for non-holonomic bases).
     */
    double maxLinearSpeedY{};
    /**
     * Maximum supported angular yaw rate in rad/s.
     */
    double maxAngularSpeedZ{};
    /**
     * Distance between front and rear axle centers in meters, if applicable.
     */
    ::tl::optional<double> wheelBase{};
    /**
     * Distance between left and right wheel contacts in meters, if applicable.
     */
    ::tl::optional<double> trackWidth{};
};

/**
 * Errors of driving the chassis.
 */
enum class DriveError {
    kEStopped = 0,
    kFaulted = 1,
    kVelocityOutOfLimit = 2,
    kNonHolonomicConstraintViolation = 3,
};

inline constexpr ::std::string_view toString(DriveError value) noexcept {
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

/**
 * Planar velocity vector commanding mobile base motion in the base frame (REP 103).
 */
struct ChassisVelocity {
    /**
     * Forward linear speed in meters per second (m/s). Positive is forward.
     */
    double linearX{};
    /**
     * Lateral strafing speed in meters per second (m/s). Positive is left. Zero for differential bases.
     */
    double linearY{};
    /**
     * Rotational yaw rate in radians per second (rad/s). Positive is counter-clockwise.
     */
    double angularZ{};
};

/**
 * Errors of entering free-drive / human push mode.
 */
enum class FreeDriveError {
    kEStopped = 0,
    kFaulted = 1,
};

inline constexpr ::std::string_view toString(FreeDriveError value) noexcept {
    switch (value) {
    case FreeDriveError::kEStopped:
        return "EStopped";
    case FreeDriveError::kFaulted:
        return "Faulted";
    }
    return {};
}

/**
 * Errors of parking the chassis.
 */
enum class ParkError {
    kMoving = 0,
    kFaulted = 1,
};

inline constexpr ::std::string_view toString(ParkError value) noexcept {
    switch (value) {
    case ParkError::kMoving:
        return "Moving";
    case ParkError::kFaulted:
        return "Faulted";
    }
    return {};
}

/**
 * Errors of resetting emergency stop.
 */
enum class ResetEstopError {
    kEstopPhysicalActive = 0,
    kFaulted = 1,
};

inline constexpr ::std::string_view toString(ResetEstopError value) noexcept {
    switch (value) {
    case ResetEstopError::kEstopPhysicalActive:
        return "EstopPhysicalActive";
    case ResetEstopError::kFaulted:
        return "Faulted";
    }
    return {};
}

/**
 * Errors of resetting odometry.
 */
enum class ResetOdometryError {
    kFaulted = 0,
};

inline constexpr ::std::string_view toString(ResetOdometryError value) noexcept {
    switch (value) {
    case ResetOdometryError::kFaulted:
        return "Faulted";
    }
    return {};
}

/**
 * High-level operational mode of the mobile base.
 */
enum class ChassisMode {
    kAutonomous = 0,
    kFreeDrive = 1,
    kParked = 2,
    kEStopped = 3,
};

inline constexpr ::std::string_view toString(ChassisMode value) noexcept {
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

/**
 * Operational status and safety state of the chassis.
 */
struct ChassisStatus {
    /**
     * Timestamp of status sampling.
     */
    ::std::chrono::time_point<::std::chrono::system_clock, ::std::chrono::nanoseconds> timestamp{};
    /**
     * Current operating mode.
     */
    ChassisMode mode{};
    /**
     * Whether the robot base is actively in motion.
     */
    bool moving{};
    /**
     * Whether emergency stop is currently engaged.
     */
    bool estop{};
    /**
     * Whether any motor driver or hardware fault is present.
     */
    bool fault{};
};

/**
 * Dead-reckoning odometry measurement, conforming to ROS 2 `nav_msgs/Odometry`.
 */
struct Odometry {
    /**
     * Timestamp of the odometry measurement.
     */
    ::std::chrono::time_point<::std::chrono::system_clock, ::std::chrono::nanoseconds> timestamp{};
    /**
     * World odometry reference frame ID (typically `odom`).
     */
    ::std::string frameId{};
    /**
     * Moving robot base frame ID (typically `base_link` or `base_footprint`).
     */
    ::std::string childFrameId{};
    /**
     * Estimated robot pose relative to `frameId`.
     */
    ::rosa::geometry::PoseWithCovariance pose{};
    /**
     * Estimated robot spatial velocity relative to `childFrameId`.
     */
    ::rosa::geometry::TwistWithCovariance twist{};
};

} // namespace rosa::hardware
