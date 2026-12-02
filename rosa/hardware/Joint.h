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
#include <vector>

namespace rosa::hardware {

enum class EnableJointError;
struct JointStatusGroup;
struct JointStatus;
struct JointStateGroup;
struct JointState;
enum class SetJointTargetError;
struct JointTarget;
/**
 * A named group of joints controlled together, such as `left_arm`.
 *
 * @par Remarks
 * Positions, velocities and efforts are in rad, rad/s and N·m for revolute joints, and in m, m/s
 * and N for prismatic joints. Status and state groups list joints in the order of
 * @ref JointGroupController::jointIds.
 */
class JointGroupController {
   protected:
    JointGroupController() = default;

   public:
    JointGroupController(const JointGroupController&) = delete;
    JointGroupController& operator=(const JointGroupController&) = delete;
    JointGroupController(JointGroupController&&) = delete;
    JointGroupController& operator=(JointGroupController&&) = delete;
    virtual ~JointGroupController() = default;

    /**
     * Name of the group.
     */
    virtual const ::std::string& name() const = 0;
    /**
     * Identifiers of the joints in the group, in reporting order.
     */
    virtual const ::std::vector<::std::string>& jointIds() const = 0;

    /**
     * Powers the drives of all joints in the group, holding their current positions.
     *
     * @par Remarks
     * Atomic; when any joint cannot be enabled, none is enabled.
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @throws @ref EnableJointError::JointNotFound A joint does not exist.
     * @throws @ref EnableJointError::EStopped An emergency stop is engaged on a joint.
     * @throws @ref EnableJointError::Faulted A joint drive is faulted.
     */
    virtual ::async::task<::tl::expected<void, ::rosa::Failure<EnableJointError, ::rosa::TransportError>>> enable() = 0;
    /**
     * Cuts the drive output of all joints in the group.
     *
     * @par Remarks
     * Idempotent. Whether a brake engages is product-specific.
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     */
    virtual ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>> disable() = 0;
    /**
     * Observes the drive status of the joints in the group.
     */
    virtual ::rosa::StateView<JointStatusGroup, ::rosa::Issue<::rosa::TransportError>> observeStatuses() = 0;
    /**
     * Observes the measured motion state of the joints in the group.
     */
    virtual ::rosa::StateView<JointStateGroup, ::rosa::Issue<::rosa::TransportError>> observeStates() = 0;
    /**
     * Commands new targets for joints in the group.
     *
     * @par Remarks
     * Atomic; all targets are validated before any is applied. A target holds until it is replaced.
     * With a position the joint is position-controlled, with velocity and effort as feed-forward.
     * Without a position but with a velocity the joint is velocity-controlled, with effort as
     * feed-forward. With only an effort the joint is effort-controlled. Out-of-limit targets are
     * rejected, never clamped.
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param targets At most one target per joint; an empty list has no effect.
     * @throws @ref SetJointTargetError::InvalidTarget A target sets no field, or a joint appears
     * more than once.
     * @throws @ref SetJointTargetError::JointNotFound A joint is not in the group.
     * @throws @ref SetJointTargetError::TargetOutOfLimit A value exceeds the limits of its joint.
     * @throws @ref SetJointTargetError::Disabled A joint is not enabled.
     * @throws @ref SetJointTargetError::Faulted A joint drive is faulted.
     * @throws @ref SetJointTargetError::EStopped An emergency stop is engaged on a joint.
     */
    virtual ::async::task<::tl::expected<void, ::rosa::Failure<SetJointTargetError, ::rosa::TransportError>>>
    setTargets(::std::vector<JointTarget> targets) = 0;
};

/**
 * Errors of enabling joints.
 */
enum class EnableJointError {
    kJointNotFound = 0,
    kEStopped = 1,
    kFaulted = 2,
};

inline constexpr ::std::string_view toString(EnableJointError value) noexcept {
    switch (value) {
    case EnableJointError::kJointNotFound:
        return "JointNotFound";
    case EnableJointError::kEStopped:
        return "EStopped";
    case EnableJointError::kFaulted:
        return "Faulted";
    }
    return {};
}

/**
 * Drive status of several joints sampled at the same moment.
 */
struct JointStatusGroup {
    /**
     * Sample counter of the observation, incremented by one per sample; gaps mean lost samples.
     */
    uint64_t sequence{};
    /**
     * Status of each observed joint, in the requested order.
     */
    ::std::vector<JointStatus> statuses{};
    /**
     * Time at which the sample was taken.
     */
    ::std::chrono::time_point<::std::chrono::steady_clock, ::std::chrono::duration<int64_t, ::std::nano>> timestamp{};
};

/**
 * Drive status of one joint.
 */
struct JointStatus {
    /**
     * Identifier of the joint.
     */
    ::std::string jointId{};
    /**
     * Whether the joint drive is powered.
     */
    bool enabled{};
    /**
     * Whether the joint is moving.
     */
    bool moving{};
    /**
     * Whether an emergency stop is engaged on the joint.
     */
    bool estop{};
    /**
     * Whether the joint drive is faulted.
     */
    bool fault{};
};

/**
 * Measured motion state of several joints sampled at the same moment.
 */
struct JointStateGroup {
    /**
     * Sample counter of the observation, incremented by one per sample; gaps mean lost samples.
     */
    uint64_t sequence{};
    /**
     * State of each observed joint, in the requested order.
     */
    ::std::vector<JointState> states{};
    /**
     * Time at which the sample was taken.
     */
    ::std::chrono::time_point<::std::chrono::steady_clock, ::std::chrono::duration<int64_t, ::std::nano>> timestamp{};
};

/**
 * Measured motion state of one joint.
 */
struct JointState {
    /**
     * Identifier of the joint.
     */
    ::std::string jointId{};
    /**
     * Position in rad or m.
     */
    double position{};
    /**
     * Velocity in rad/s or m/s; `none` when not measured.
     */
    ::tl::optional<double> velocity{};
    /**
     * Effort in N·m or N; `none` when not measured.
     */
    ::tl::optional<double> effort{};
};

/**
 * Errors of commanding joint targets.
 */
enum class SetJointTargetError {
    kInvalidTarget = 0,
    kJointNotFound = 1,
    kTargetOutOfLimit = 2,
    kDisabled = 3,
    kFaulted = 4,
    kEStopped = 5,
};

inline constexpr ::std::string_view toString(SetJointTargetError value) noexcept {
    switch (value) {
    case SetJointTargetError::kInvalidTarget:
        return "InvalidTarget";
    case SetJointTargetError::kJointNotFound:
        return "JointNotFound";
    case SetJointTargetError::kTargetOutOfLimit:
        return "TargetOutOfLimit";
    case SetJointTargetError::kDisabled:
        return "Disabled";
    case SetJointTargetError::kFaulted:
        return "Faulted";
    case SetJointTargetError::kEStopped:
        return "EStopped";
    }
    return {};
}

/**
 * Commanded target of one joint; at least one field must be set.
 */
struct JointTarget {
    /**
     * Identifier of the joint.
     */
    ::std::string jointId{};
    /**
     * Target position in rad or m; selects position control when set.
     */
    ::tl::optional<double> position{};
    /**
     * Target or feed-forward velocity in rad/s or m/s.
     */
    ::tl::optional<double> velocity{};
    /**
     * Target or feed-forward effort in N·m or N.
     */
    ::tl::optional<double> effort{};
};

/**
 * Remote control of arbitrary joints of the robot.
 *
 * @par Remarks
 * Each operation behaves as the @ref JointGroupController method of the same name for
 * the given joints. Unknown joints fail enabling and commanding with `JointNotFound`, are ignored
 * by disabling, and make observations unavailable.
 */
class JointControlService {
   protected:
    JointControlService() = default;

   public:
    JointControlService(const JointControlService&) = delete;
    JointControlService& operator=(const JointControlService&) = delete;
    JointControlService(JointControlService&&) = delete;
    JointControlService& operator=(JointControlService&&) = delete;
    virtual ~JointControlService() = default;

    /**
     * Lists all joints of the robot.
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @return The identifiers of every joint.
     */
    virtual ::async::task<::tl::expected<::std::vector<::std::string>, ::rosa::Failure<::rosa::TransportError>>>
    getJointIds() = 0;
    /**
     * Powers joint drives atomically; see @ref JointGroupController::enable.
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param jointIds Identifiers of the joints; an empty list has no effect.
     * @throws @ref EnableJointError::JointNotFound A joint does not exist.
     * @throws @ref EnableJointError::EStopped An emergency stop is engaged on a joint.
     * @throws @ref EnableJointError::Faulted A joint drive is faulted.
     */
    virtual ::async::task<::tl::expected<void, ::rosa::Failure<EnableJointError, ::rosa::TransportError>>> enable(
        ::std::vector<::std::string> jointIds) = 0;
    /**
     * Cuts joint drive output; see @ref JointGroupController::disable.
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param jointIds Identifiers of the joints; an empty list has no effect.
     */
    virtual ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>> disable(
        ::std::vector<::std::string> jointIds) = 0;
    /**
     * Observes the drive status of joints; see @ref JointGroupController::observeStatuses.
     * @param jointIds Identifiers of the joints, in reporting order.
     * @return The status view of the joints.
     */
    virtual ::rosa::StateView<JointStatusGroup, ::rosa::Issue<::rosa::TransportError>> observeStatuses(
        ::std::vector<::std::string> jointIds) = 0;
    /**
     * Observes the measured motion state of joints; see @ref JointGroupController::observeStates.
     * @param jointIds Identifiers of the joints, in reporting order.
     * @return The state view of the joints.
     */
    virtual ::rosa::StateView<JointStateGroup, ::rosa::Issue<::rosa::TransportError>> observeStates(
        ::std::vector<::std::string> jointIds) = 0;
    /**
     * Commands new joint targets atomically; see @ref JointGroupController::setTargets.
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param targets At most one target per joint; an empty list has no effect.
     * @throws @ref SetJointTargetError::InvalidTarget A target sets no field, or a joint appears
     * more than once.
     * @throws @ref SetJointTargetError::JointNotFound A joint does not exist.
     * @throws @ref SetJointTargetError::TargetOutOfLimit A value exceeds the limits of its joint.
     * @throws @ref SetJointTargetError::Disabled A joint is not enabled.
     * @throws @ref SetJointTargetError::Faulted A joint drive is faulted.
     * @throws @ref SetJointTargetError::EStopped An emergency stop is engaged on a joint.
     */
    virtual ::async::task<::tl::expected<void, ::rosa::Failure<SetJointTargetError, ::rosa::TransportError>>>
    setTargets(::std::vector<JointTarget> targets) = 0;
};

} // namespace rosa::hardware
