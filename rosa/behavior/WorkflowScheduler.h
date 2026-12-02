// ts2x-generated: DO NOT EDIT.
#pragma once

#include <async++.h>
#include <rosa/ErrorHandling.h>
#include <rosa/StateView.h>

#include <string_view>
#include <tl/expected.hpp>
#include <tl/optional.hpp>

#include "rosa/behavior/SkillLifecycle.h"
#include "rosa/behavior/SkillTypes.h"

namespace rosa::behavior {

struct WorkflowStatus;
enum class StartWorkflowError;
enum class WorkflowSchedulingError;
enum class WorkflowObservationError;
/**
 * Executes workflows on behalf of users and persists workflow checkpoints across restarts.
 *
 * @par Remarks
 * Starting a workflow initiates execution from an immutable snapshot of its @ref WorkflowSpec.
 * At most one workflow execution is in flight on the robot at a time; a
 * @ref WorkflowState::Paused or @ref WorkflowState::Interrupted execution is still in flight.
 * Lifecycle operations propagate to all descendants.
 *
 * While a workflow is executing, the latest checkpoint reported by its active root skill execution
 * through @ref SkillContext::reportCheckpoint is persisted by the workflow scheduler. When the
 * control plane or robot restarts:
 * - An in-flight workflow with a persisted checkpoint survives the restart as
 *   @ref WorkflowState::Interrupted (no active in-memory skill execution yet). It can be
 *   restored into @ref WorkflowState::Paused via @ref WorkflowScheduler::restoreWorkflow, or
 *   restored and resumed in one step via @ref WorkflowScheduler::resumeWorkflow.
 * - An in-flight workflow without a persisted checkpoint retains no state across the restart and
 *   returns to its initial unstarted state.
 *
 * Any persisted checkpoint is cleared when the workflow reaches a terminal state
 * (@ref WorkflowState::Succeeded, @ref WorkflowState::Failed or
 * @ref WorkflowState::Stopped).
 */
class WorkflowScheduler {
   protected:
    WorkflowScheduler() = default;

   public:
    WorkflowScheduler(const WorkflowScheduler&) = delete;
    WorkflowScheduler& operator=(const WorkflowScheduler&) = delete;
    WorkflowScheduler(WorkflowScheduler&&) = delete;
    WorkflowScheduler& operator=(WorkflowScheduler&&) = delete;
    virtual ~WorkflowScheduler() = default;

    /**
     * Status of the workflow whose execution is currently in flight (including
     * @ref WorkflowState::Paused and @ref WorkflowState::Interrupted); `none` when there is
     * none.
     */
    virtual ::rosa::StateView<::tl::optional<WorkflowStatus>, ::rosa::Issue<::rosa::TransportError>>
    inFlightWorkflowStatus() const = 0;

    /**
     * Starts a workflow from its initial specification.
     *
     * @par Remarks
     * Root skill executions started by the workflow carry `workflow` as their starter kind,
     * `some(workflowId)` as their starter `actorId`, and `none` as their
     * @ref SkillExecution::checkpoint.
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param workflowId Identifier of the workflow.
     * @throws @ref StartWorkflowError::WorkflowNotFound The workflow does not exist.
     * @throws @ref StartWorkflowError::WorkflowExecutionConcurrencyConflict A workflow execution
     * is already in flight.
     * @throws @ref StartWorkflowError::SkillNotAvailable A required skill is not registered or
     * has no available host.
     * @throws @ref StartWorkflowError::InstructionValidationFailed An initial instruction is
     * missing or does not conform to the instruction schema.
     * @throws @ref StartWorkflowError::SkillConcurrencyConflict A required skill has reached its
     * cross-version in-flight execution limit.
     */
    virtual ::async::task<::tl::expected<void, ::rosa::Failure<StartWorkflowError, ::rosa::TransportError>>>
    startWorkflow(WorkflowId workflowId) = 0;
    /**
     * Pauses the in-flight execution of a workflow.
     *
     * @par Remarks
     * The active root skill execution becomes pausing; descendants whose ancestor chain
     * supports pausing are paused, and descendants that do not support pausing are stopped.
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param workflowId Identifier of the workflow.
     * @throws @ref WorkflowSchedulingError::WorkflowExecutionNotFound The workflow has no
     * in-flight execution.
     * @throws @ref WorkflowSchedulingError::OperationNotSupported The active skill does not
     * support pausing.
     * @throws @ref WorkflowSchedulingError::InvalidWorkflowExecutionState The workflow is not
     * @ref WorkflowState::Running.
     */
    virtual ::async::task<::tl::expected<void, ::rosa::Failure<WorkflowSchedulingError, ::rosa::TransportError>>>
    pauseWorkflow(WorkflowId workflowId) = 0;
    /**
     * Restores an @ref WorkflowState::Interrupted workflow from its persisted checkpoint into
     * @ref WorkflowState::Paused.
     *
     * @par Remarks
     * Creates a new skill execution carrying the initial instruction snapshot and the persisted
     * checkpoint, and invokes @ref SkillLifecycle::onRestore. Once restoration completes, both the
     * workflow and its root skill execution are in @ref WorkflowState::Paused /
     * @ref SkillState::Paused in memory, waiting for @ref WorkflowScheduler::resumeWorkflow or
     * @ref WorkflowScheduler::stopWorkflow.
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param workflowId Identifier of the workflow.
     * @throws @ref WorkflowSchedulingError::WorkflowExecutionNotFound The workflow has no
     * in-flight execution.
     * @throws @ref WorkflowSchedulingError::OperationNotSupported The workflow or skill does not
     * support restore.
     * @throws @ref WorkflowSchedulingError::InvalidWorkflowExecutionState The workflow is not
     * @ref WorkflowState::Interrupted.
     * @throws @ref WorkflowSchedulingError::SkillNotAvailable A skill required to restore the
     * workflow is not registered or has no available host.
     * @throws @ref WorkflowSchedulingError::SkillConcurrencyConflict A skill required to restore
     * the workflow has reached its cross-version in-flight execution limit.
     */
    virtual ::async::task<::tl::expected<void, ::rosa::Failure<WorkflowSchedulingError, ::rosa::TransportError>>>
    restoreWorkflow(WorkflowId workflowId) = 0;
    /**
     * Resumes a @ref WorkflowState::Paused or @ref WorkflowState::Interrupted workflow into
     * @ref WorkflowState::Running.
     *
     * @par Remarks
     * When the workflow is already @ref WorkflowState::Paused in memory, the paused skill
     * execution is resumed directly through @ref SkillLifecycle::onResume. When the workflow is
     * @ref WorkflowState::Interrupted (not yet restored into memory after a restart), this method
     * automatically restores the root skill's state into @ref WorkflowState::Paused through
     * @ref SkillLifecycle::onRestore and immediately resumes it through
     * @ref SkillLifecycle::onResume.
     * If any execution in the workflow tree requires human intervention before resuming (including
     * a requirement reported during @ref SkillLifecycle::onRestore when resuming from
     * @ref WorkflowState::Interrupted), the workflow remains in @ref WorkflowState::Paused and
     * returns @ref WorkflowSchedulingError::ResumeInterventionRequired without invoking
     * @ref SkillLifecycle::onResume.
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param workflowId Identifier of the workflow.
     * @throws @ref WorkflowSchedulingError::WorkflowExecutionNotFound The workflow has no
     * in-flight execution.
     * @throws @ref WorkflowSchedulingError::OperationNotSupported The workflow or skill does not
     * support the operation.
     * @throws @ref WorkflowSchedulingError::InvalidWorkflowExecutionState The workflow is neither
     * @ref WorkflowState::Paused nor @ref WorkflowState::Interrupted.
     * @throws @ref WorkflowSchedulingError::SkillNotAvailable A skill required to restore and
     * resume the workflow is not registered or has no available host.
     * @throws @ref WorkflowSchedulingError::SkillConcurrencyConflict A skill required to restore
     * and resume the workflow has reached its cross-version in-flight execution limit.
     * @throws @ref WorkflowSchedulingError::ResumeInterventionRequired Human intervention is
     * required before resuming; clear it via
     * @ref WorkflowScheduler::clearWorkflowResumeIntervention and call resume again.
     */
    virtual ::async::task<::tl::expected<void, ::rosa::Failure<WorkflowSchedulingError, ::rosa::TransportError>>>
    resumeWorkflow(WorkflowId workflowId) = 0;
    /**
     * Clears resume intervention requirements across the execution tree of a paused workflow after
     * the operator confirms manual intervention has been completed.
     *
     * @par Remarks
     * Lifting this scheduler gate relies on caller confirmation and does not independently verify
     * physical safety. Keeps the workflow in @ref WorkflowState::Paused; callers subsequently
     * invoke @ref WorkflowScheduler::resumeWorkflow to resume execution. Not allowed in
     * @ref WorkflowState::Interrupted (restore the workflow first). Idempotent when no
     * intervention is currently required.
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param workflowId Identifier of the workflow.
     * @throws @ref WorkflowSchedulingError::WorkflowExecutionNotFound The workflow has no
     * in-flight execution.
     * @throws @ref WorkflowSchedulingError::OperationNotSupported The active skill does not
     * support pausing.
     * @throws @ref WorkflowSchedulingError::InvalidWorkflowExecutionState The workflow is not
     * @ref WorkflowState::Paused.
     */
    virtual ::async::task<::tl::expected<void, ::rosa::Failure<WorkflowSchedulingError, ::rosa::TransportError>>>
    clearWorkflowResumeIntervention(WorkflowId workflowId) = 0;
    /**
     * Stops the in-flight execution of a workflow, stops all in-flight descendants, and clears any
     * persisted checkpoint.
     *
     * @par Remarks
     * Root executions started by other actors cannot be stopped through this method. When the
     * workflow is @ref WorkflowState::Interrupted with no active in-memory skill execution, it
     * transitions immediately to @ref WorkflowState::Stopped. Idempotent: returns `ok` when the
     * workflow is already @ref WorkflowState::Stopping or has already reached a terminal state.
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param workflowId Identifier of the workflow.
     * @throws @ref WorkflowSchedulingError::WorkflowExecutionNotFound The workflow does not exist
     * or has never been started.
     */
    virtual ::async::task<::tl::expected<void, ::rosa::Failure<WorkflowSchedulingError, ::rosa::TransportError>>>
    stopWorkflow(WorkflowId workflowId) = 0;
    /**
     * Observes the status of the latest execution of a workflow.
     *
     * @par Remarks
     * The view keeps the terminal status after the execution ends. It is unavailable
     * before the workflow is first started (or after a restart when the workflow had no persisted
     * checkpoint) and completes when the workflow is deleted.
     * @param workflowId Identifier of the workflow.
     * @return The status view of the workflow.
     */
    virtual ::rosa::StateView<WorkflowStatus, ::rosa::Issue<WorkflowObservationError, ::rosa::TransportError>>
    observeWorkflowStatus(WorkflowId workflowId) const = 0;
};

/**
 * All observable lifecycle states of a workflow execution.
 */
enum class WorkflowState {
    kPending = 0,
    kRunning = 1,
    kPausing = 2,
    kPaused = 3,
    kRestoring = 4,
    kResuming = 5,
    kStopping = 6,
    kInterrupted = 7,
    kSucceeded = 8,
    kFailed = 9,
    kStopped = 10,
};

inline constexpr ::std::string_view toString(WorkflowState value) noexcept {
    switch (value) {
    case WorkflowState::kPending:
        return "Pending";
    case WorkflowState::kRunning:
        return "Running";
    case WorkflowState::kPausing:
        return "Pausing";
    case WorkflowState::kPaused:
        return "Paused";
    case WorkflowState::kRestoring:
        return "Restoring";
    case WorkflowState::kResuming:
        return "Resuming";
    case WorkflowState::kStopping:
        return "Stopping";
    case WorkflowState::kInterrupted:
        return "Interrupted";
    case WorkflowState::kSucceeded:
        return "Succeeded";
    case WorkflowState::kFailed:
        return "Failed";
    case WorkflowState::kStopped:
        return "Stopped";
    }
    return {};
}

/**
 * Status of the latest execution of a workflow.
 */
struct WorkflowStatus {
    /**
     * Identifier of the workflow.
     */
    WorkflowId workflowId{};
    /**
     * Current lifecycle state of the workflow execution.
     */
    WorkflowState state{};
    /**
     * Status of the currently active skill execution in memory.
     *
     * @par Remarks
     * `none` when the workflow is @ref WorkflowState::Interrupted (before
     * @ref WorkflowScheduler::restoreWorkflow or @ref WorkflowScheduler::resumeWorkflow has
     * restored the execution into memory) or between orchestrated steps.
     */
    ::tl::optional<SkillStatus> activeSkillStatus{};
    /**
     * Present when @ref WorkflowStatus::state is @ref WorkflowState::Failed.
     */
    ::tl::optional<SkillFailure> failure{};
    /**
     * Whether any execution in the workflow's execution tree currently requires human intervention
     * before resuming.
     */
    bool resumeInterventionRequired{};
};

/**
 * Errors of @ref WorkflowScheduler::startWorkflow.
 */
enum class StartWorkflowError {
    kWorkflowNotFound = 0,
    kWorkflowExecutionConcurrencyConflict = 1,
    kSkillNotAvailable = 2,
    kInstructionValidationFailed = 3,
    kSkillConcurrencyConflict = 4,
};

inline constexpr ::std::string_view toString(StartWorkflowError value) noexcept {
    switch (value) {
    case StartWorkflowError::kWorkflowNotFound:
        return "WorkflowNotFound";
    case StartWorkflowError::kWorkflowExecutionConcurrencyConflict:
        return "WorkflowExecutionConcurrencyConflict";
    case StartWorkflowError::kSkillNotAvailable:
        return "SkillNotAvailable";
    case StartWorkflowError::kInstructionValidationFailed:
        return "InstructionValidationFailed";
    case StartWorkflowError::kSkillConcurrencyConflict:
        return "SkillConcurrencyConflict";
    }
    return {};
}

/**
 * Errors of controlling the in-flight execution of a workflow.
 */
enum class WorkflowSchedulingError {
    kWorkflowExecutionNotFound = 0,
    kOperationNotSupported = 1,
    kInvalidWorkflowExecutionState = 2,
    kSkillNotAvailable = 3,
    kSkillConcurrencyConflict = 4,
    kResumeInterventionRequired = 5,
};

inline constexpr ::std::string_view toString(WorkflowSchedulingError value) noexcept {
    switch (value) {
    case WorkflowSchedulingError::kWorkflowExecutionNotFound:
        return "WorkflowExecutionNotFound";
    case WorkflowSchedulingError::kOperationNotSupported:
        return "OperationNotSupported";
    case WorkflowSchedulingError::kInvalidWorkflowExecutionState:
        return "InvalidWorkflowExecutionState";
    case WorkflowSchedulingError::kSkillNotAvailable:
        return "SkillNotAvailable";
    case WorkflowSchedulingError::kSkillConcurrencyConflict:
        return "SkillConcurrencyConflict";
    case WorkflowSchedulingError::kResumeInterventionRequired:
        return "ResumeInterventionRequired";
    }
    return {};
}

/**
 * Errors of @ref WorkflowScheduler::observeWorkflowStatus.
 */
enum class WorkflowObservationError {
    kWorkflowNotFound = 0,
};

inline constexpr ::std::string_view toString(WorkflowObservationError value) noexcept {
    switch (value) {
    case WorkflowObservationError::kWorkflowNotFound:
        return "WorkflowNotFound";
    }
    return {};
}

} // namespace rosa::behavior
