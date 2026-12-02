// ts2x-generated: DO NOT EDIT.
#pragma once

#include <async++.h>
#include <rosa/ErrorHandling.h>
#include <rosa/StateView.h>

#include <string_view>
#include <tl/expected.hpp>
#include <tl/optional.hpp>
#include <vector>

#include "rosa/behavior/SkillLifecycle.h"
#include "rosa/behavior/SkillTypes.h"

namespace rosa::behavior {

struct SkillStatus;
} // namespace rosa::behavior

namespace rosa::behavior::system {

enum class StartSkillError;
enum class RestoreSkillError;
enum class SkillSchedulingError;
enum class SkillObservationError;
/**
 * The robot-wide scheduler through which the system directly starts, restores and controls skills.
 *
 * @par Remarks
 * The scheduler owns every execution state and is the only creator of executions. Lifecycle
 * operations propagate to all descendants:
 * - Stopping is recursive across all descendants.
 * - Pausing cascades down the execution tree: descendants whose ancestor chain supports pausing
 *   are requested to pause, and any descendant that does not support pausing (along with its
 *   subtree) is stopped.
 * - Resuming a paused execution resumes only when explicitly requested; child skills are resumed
 *   by their parent skill as part of its own orchestration.
 * - A system failure of an execution recursively stops its in-flight descendants.
 */
class SkillScheduler {
   protected:
    SkillScheduler() = default;

   public:
    SkillScheduler(const SkillScheduler&) = delete;
    SkillScheduler& operator=(const SkillScheduler&) = delete;
    SkillScheduler(SkillScheduler&&) = delete;
    SkillScheduler& operator=(SkillScheduler&&) = delete;
    virtual ~SkillScheduler() = default;

    /**
     * Starts a root execution of a skill.
     *
     * @par Remarks
     * The execution is created as pending with `system` as its starter, a snapshot of the
     * instruction and `none` as its checkpoint, and becomes running after
     * @ref SkillLifecycle::onStart returns. In-flight executions are counted across all versions
     * of the same `(packageId, skillId)` against @ref SkillMetadata::maximumInstances.
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param skillRef The exact skill version to start.
     * @param instruction The instruction; ignored when the skill declares no instruction schema.
     * @return The created root execution.
     * @throws @ref StartSkillError::SkillNotAvailable The skill is not registered or has no
     * available host.
     * @throws @ref StartSkillError::InstructionValidationFailed The instruction is missing or
     * does not conform to the instruction schema.
     * @throws @ref StartSkillError::SkillConcurrencyConflict The skill has reached its
     * cross-version in-flight execution limit.
     */
    virtual ::async::task<
        ::tl::expected<::rosa::behavior::SkillExecution, ::rosa::Failure<StartSkillError, ::rosa::TransportError>>>
    startSkill(::rosa::behavior::SkillRef skillRef, ::tl::optional<::rosa::behavior::JsonDocument> instruction) = 0;
    /**
     * Restores a root execution of a skill from a checkpoint into @ref SkillState::Paused.
     *
     * @par Remarks
     * The execution is created as pending with `system` as its starter and snapshots of the
     * instruction and checkpoint, and becomes @ref SkillState::Paused after
     * @ref SkillLifecycle::onRestore returns. Call @ref SkillScheduler::resumeSkill to transition
     * the restored execution to @ref SkillState::Running.
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param skillRef The exact skill version to restore.
     * @param instruction The initial instruction; ignored when the skill declares no instruction schema.
     * @param checkpoint The checkpoint from which to restore the execution.
     * @return The created root execution.
     * @throws @ref RestoreSkillError::SkillNotAvailable The skill is not registered or has no
     * available host.
     * @throws @ref RestoreSkillError::RestoreNotSupported The skill does not declare
     * @ref SkillMetadata::supportsRestore.
     * @throws @ref RestoreSkillError::InstructionValidationFailed The instruction is missing or
     * does not conform to the instruction schema.
     * @throws @ref RestoreSkillError::SkillConcurrencyConflict The skill has reached its
     * cross-version in-flight execution limit.
     */
    virtual ::async::task<
        ::tl::expected<::rosa::behavior::SkillExecution, ::rosa::Failure<RestoreSkillError, ::rosa::TransportError>>>
    restoreSkill(::rosa::behavior::SkillRef skillRef, ::tl::optional<::rosa::behavior::JsonDocument> instruction,
                 ::rosa::behavior::JsonDocument checkpoint) = 0;
    /**
     * Requests an execution and its descendants to pause.
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param executionId Identifier of the execution.
     * @throws @ref SkillSchedulingError::SkillExecutionNotFound The execution is not in flight.
     * @throws @ref SkillSchedulingError::PauseNotSupported The skill does not support pausing.
     * @throws @ref SkillSchedulingError::InvalidSkillExecutionState The execution is not
     * running.
     */
    virtual ::async::task<::tl::expected<void, ::rosa::Failure<SkillSchedulingError, ::rosa::TransportError>>>
    pauseSkill(::rosa::behavior::SkillExecutionId executionId) = 0;
    /**
     * Requests a paused execution to resume.
     *
     * @par Remarks
     * Fails with @ref SkillSchedulingError::ResumeInterventionRequired when this execution or any
     * of its in-flight descendants requires human intervention before resuming. Clear the
     * requirement first via @ref SkillScheduler::clearResumeIntervention.
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param executionId Identifier of the execution.
     * @throws @ref SkillSchedulingError::SkillExecutionNotFound The execution is not in flight.
     * @throws @ref SkillSchedulingError::PauseNotSupported The skill does not support pausing.
     * @throws @ref SkillSchedulingError::InvalidSkillExecutionState The execution is not paused.
     * @throws @ref SkillSchedulingError::ResumeInterventionRequired Human intervention is required
     * before resuming this execution tree.
     */
    virtual ::async::task<::tl::expected<void, ::rosa::Failure<SkillSchedulingError, ::rosa::TransportError>>>
    resumeSkill(::rosa::behavior::SkillExecutionId executionId) = 0;
    /**
     * Clears resume intervention requirements across a paused execution and all its in-flight
     * descendants after the operator confirms manual intervention has been completed.
     *
     * @par Remarks
     * Lifting this scheduler gate relies on caller confirmation and does not independently verify
     * physical safety. Keeps the execution in @ref SkillState::Paused; callers subsequently
     * invoke @ref SkillScheduler::resumeSkill to resume execution. Idempotent when no
     * intervention is currently required.
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param executionId Identifier of the paused execution.
     * @throws @ref SkillSchedulingError::SkillExecutionNotFound The execution is not in flight.
     * @throws @ref SkillSchedulingError::PauseNotSupported The skill does not support pausing.
     * @throws @ref SkillSchedulingError::InvalidSkillExecutionState The execution is not paused.
     */
    virtual ::async::task<::tl::expected<void, ::rosa::Failure<SkillSchedulingError, ::rosa::TransportError>>>
    clearResumeIntervention(::rosa::behavior::SkillExecutionId executionId) = 0;
    /**
     * Requests an execution and all its descendants to stop.
     *
     * @par Remarks
     * Stopping preempts every non-terminal state. Idempotent: returns `ok` when the execution is
     * already @ref SkillState::Stopping or has already reached a terminal state.
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param executionId Identifier of the execution.
     * @throws @ref SkillSchedulingError::SkillExecutionNotFound The execution identifier is
     * unknown.
     */
    virtual ::async::task<::tl::expected<void, ::rosa::Failure<SkillSchedulingError, ::rosa::TransportError>>>
    stopSkill(::rosa::behavior::SkillExecutionId executionId) = 0;
    /**
     * Lists all currently in-flight skill executions (including root and descendant executions).
     *
     * @par Remarks
     * Results are ordered by @ref SkillExecution::startedAt ascending. Callers can reconstruct the
     * execution tree via @ref SkillExecution::id and @ref SkillExecution::starter.
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @return All in-flight executions.
     */
    virtual ::async::task<
        ::tl::expected<::std::vector<::rosa::behavior::SkillExecution>, ::rosa::Failure<::rosa::TransportError>>>
    listInFlightSkillExecutions() const = 0;
    /**
     * Gets an in-flight execution.
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param executionId Identifier of the execution.
     * @return The execution, or `none` when it is unknown or has terminated.
     */
    virtual ::async::task<
        ::tl::expected<::tl::optional<::rosa::behavior::SkillExecution>, ::rosa::Failure<::rosa::TransportError>>>
    getInFlightSkillExecution(::rosa::behavior::SkillExecutionId executionId) const = 0;
    /**
     * Observes the status of a skill execution.
     *
     * @par Remarks
     * Keeps the terminal status after the execution ends.
     * @param executionId Identifier of the execution.
     * @return The status view of the execution.
     */
    virtual ::rosa::StateView<::rosa::behavior::SkillStatus,
                              ::rosa::Issue<SkillObservationError, ::rosa::TransportError>>
    observeSkillStatus(::rosa::behavior::SkillExecutionId executionId) const = 0;
    /**
     * Queries whether an execution or any of its in-flight descendants currently requires human
     * intervention before resuming.
     *
     * @par Remarks
     * Returns `false` once the execution has terminated.
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param executionId Identifier of the execution.
     * @return `true` when this execution or any in-flight descendant has an active resume
     * intervention requirement; `false` otherwise.
     * @throws @ref SkillObservationError::SkillExecutionNotFound The execution identifier is
     * unknown.
     */
    virtual ::async::task<::tl::expected<bool, ::rosa::Failure<SkillObservationError, ::rosa::TransportError>>>
    queryResumeInterventionRequired(::rosa::behavior::SkillExecutionId executionId) const = 0;
};

/**
 * Errors of @ref SkillScheduler::startSkill.
 */
enum class StartSkillError {
    kSkillNotAvailable = 0,
    kInstructionValidationFailed = 1,
    kSkillConcurrencyConflict = 2,
};

inline constexpr ::std::string_view toString(StartSkillError value) noexcept {
    switch (value) {
    case StartSkillError::kSkillNotAvailable:
        return "SkillNotAvailable";
    case StartSkillError::kInstructionValidationFailed:
        return "InstructionValidationFailed";
    case StartSkillError::kSkillConcurrencyConflict:
        return "SkillConcurrencyConflict";
    }
    return {};
}

/**
 * Errors of @ref SkillScheduler::restoreSkill.
 */
enum class RestoreSkillError {
    kSkillNotAvailable = 0,
    kRestoreNotSupported = 1,
    kInstructionValidationFailed = 2,
    kSkillConcurrencyConflict = 3,
};

inline constexpr ::std::string_view toString(RestoreSkillError value) noexcept {
    switch (value) {
    case RestoreSkillError::kSkillNotAvailable:
        return "SkillNotAvailable";
    case RestoreSkillError::kRestoreNotSupported:
        return "RestoreNotSupported";
    case RestoreSkillError::kInstructionValidationFailed:
        return "InstructionValidationFailed";
    case RestoreSkillError::kSkillConcurrencyConflict:
        return "SkillConcurrencyConflict";
    }
    return {};
}

/**
 * Errors of controlling an execution through @ref SkillScheduler.
 */
enum class SkillSchedulingError {
    kSkillExecutionNotFound = 0,
    kSkillExecutionAlreadyTerminated = 1,
    kPauseNotSupported = 2,
    kInvalidSkillExecutionState = 3,
    kResumeInterventionRequired = 4,
};

inline constexpr ::std::string_view toString(SkillSchedulingError value) noexcept {
    switch (value) {
    case SkillSchedulingError::kSkillExecutionNotFound:
        return "SkillExecutionNotFound";
    case SkillSchedulingError::kSkillExecutionAlreadyTerminated:
        return "SkillExecutionAlreadyTerminated";
    case SkillSchedulingError::kPauseNotSupported:
        return "PauseNotSupported";
    case SkillSchedulingError::kInvalidSkillExecutionState:
        return "InvalidSkillExecutionState";
    case SkillSchedulingError::kResumeInterventionRequired:
        return "ResumeInterventionRequired";
    }
    return {};
}

/**
 * Errors of observing or querying a skill execution through @ref SkillScheduler.
 */
enum class SkillObservationError {
    kSkillExecutionNotFound = 0,
};

inline constexpr ::std::string_view toString(SkillObservationError value) noexcept {
    switch (value) {
    case SkillObservationError::kSkillExecutionNotFound:
        return "SkillExecutionNotFound";
    }
    return {};
}

} // namespace rosa::behavior::system
