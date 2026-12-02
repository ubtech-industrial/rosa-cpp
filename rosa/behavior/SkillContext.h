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

enum class SkillReportingError;
enum class StartChildSkillError;
enum class ChildSkillSchedulingError;
enum class ChildSkillObservationError;
struct SkillStatus;
/**
 * A scheduler-owned port scoped to the current execution of one skill instance.
 *
 * @par Remarks
 * Skills report lifecycle completion, progress, checkpoints and results, and orchestrate direct
 * child executions, only through this port. Once the execution has terminated every operation
 * returns `SkillExecutionAlreadyTerminated`. A report that violates the skill metadata or
 * lifecycle protocol returns @ref SkillReportingError and terminates the execution as failed
 * with @ref SkillSystemFailureReason::ProtocolViolation.
 */
class SkillContext {
   protected:
    SkillContext() = default;

   public:
    SkillContext(const SkillContext&) = delete;
    SkillContext& operator=(const SkillContext&) = delete;
    SkillContext(SkillContext&&) = delete;
    SkillContext& operator=(SkillContext&&) = delete;
    virtual ~SkillContext() = default;

    /**
     * Immutable snapshot of the execution served by this context.
     */
    virtual SkillExecution execution() const = 0;

    /**
     * Reports intermediate progress of the execution.
     *
     * @par Remarks
     * Allowed while the execution is starting (@ref SkillState::Pending during
     * @ref SkillLifecycle::onStart), @ref SkillState::Running or @ref SkillState::Resuming.
     * The skill must declare @ref SkillMetadata::progressSchema and the progress must conform to
     * it.
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param progress The progress document.
     * @throws @ref SkillReportingError::SkillExecutionAlreadyTerminated The execution has
     * terminated.
     * @throws @ref SkillReportingError::InvalidSkillExecutionState The execution is paused,
     * pausing, stopping or restoring.
     * @throws @ref SkillReportingError::ProtocolViolation The skill declares no progress schema
     * or the document does not conform to it.
     * @throws @ref SkillReportingError::InternalSystemError The scheduler failed to record the
     * report.
     */
    virtual ::async::task<::tl::expected<void, ::rosa::Failure<SkillReportingError, ::rosa::TransportError>>>
    reportProgress(JsonDocument progress) = 0;
    /**
     * Reports a checkpoint of the execution for later restoration through
     * @ref SkillLifecycle::onRestore.
     *
     * @par Remarks
     * Allowed while the execution is starting (@ref SkillState::Pending during
     * @ref SkillLifecycle::onStart), @ref SkillState::Running, @ref SkillState::Pausing or
     * @ref SkillState::Resuming. The skill must declare @ref SkillMetadata::supportsRestore.
     * Each report overwrites the previous checkpoint of this execution. The checkpoint document is
     * opaque to the scheduler and consumed only by @ref SkillLifecycle::onRestore of the same
     * @ref SkillRef. When the execution is orchestrated by a workflow, the workflow scheduler
     * persists the latest checkpoint across restarts.
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param checkpoint The checkpoint document produced by the skill.
     * @throws @ref SkillReportingError::SkillExecutionAlreadyTerminated The execution has
     * terminated.
     * @throws @ref SkillReportingError::InvalidSkillExecutionState The execution is paused,
     * stopping or restoring.
     * @throws @ref SkillReportingError::ProtocolViolation The skill does not declare
     * @ref SkillMetadata::supportsRestore.
     * @throws @ref SkillReportingError::InternalSystemError The scheduler failed to record the
     * report.
     */
    virtual ::async::task<::tl::expected<void, ::rosa::Failure<SkillReportingError, ::rosa::TransportError>>>
    reportCheckpoint(JsonDocument checkpoint) = 0;
    /**
     * Reports that pausing requested through @ref SkillLifecycle::onPause has completed.
     *
     * @par Remarks
     * The execution must be @ref SkillState::Pausing and all its descendants must already be
     * @ref SkillState::Paused or in a terminal state. The execution moves from
     * @ref SkillState::Pausing to @ref SkillState::Paused.
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @throws @ref SkillReportingError::SkillExecutionAlreadyTerminated The execution has
     * terminated.
     * @throws @ref SkillReportingError::InvalidSkillExecutionState The execution is not
     * @ref SkillState::Pausing.
     * @throws @ref SkillReportingError::InFlightDescendantsRemaining One or more descendants are
     * still actively running, pausing, resuming or stopping.
     * @throws @ref SkillReportingError::InternalSystemError The scheduler failed to record the
     * report.
     */
    virtual ::async::task<::tl::expected<void, ::rosa::Failure<SkillReportingError, ::rosa::TransportError>>>
    reportPaused() = 0;
    /**
     * Marks this execution as requiring human intervention before resuming.
     *
     * @par Remarks
     * Allowed while the execution is @ref SkillState::Restoring (during
     * @ref SkillLifecycle::onRestore), @ref SkillState::Pausing, or @ref SkillState::Paused
     * (including during @ref SkillLifecycle::onEStop with @ref EStopAction::Paused).
     * Idempotent: repeated calls keep the requirement active. When calling during
     * @ref SkillState::Pausing, await this report before calling @ref SkillContext::reportPaused.
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @throws @ref SkillReportingError::SkillExecutionAlreadyTerminated The execution has
     * terminated.
     * @throws @ref SkillReportingError::InvalidSkillExecutionState The execution is not restoring,
     * pausing, or paused.
     * @throws @ref SkillReportingError::ProtocolViolation The skill does not declare
     * @ref SkillMetadata::supportsPause.
     * @throws @ref SkillReportingError::InternalSystemError The scheduler failed to record the
     * report.
     */
    virtual ::async::task<::tl::expected<void, ::rosa::Failure<SkillReportingError, ::rosa::TransportError>>>
    reportResumeIntervention() = 0;
    /**
     * Clears the resume intervention requirement previously reported by this execution.
     *
     * @par Remarks
     * Allowed while the execution is @ref SkillState::Restoring, @ref SkillState::Pausing, or
     * @ref SkillState::Paused. Idempotent: returns `ok` when no requirement is active.
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @throws @ref SkillReportingError::SkillExecutionAlreadyTerminated The execution has
     * terminated.
     * @throws @ref SkillReportingError::InvalidSkillExecutionState The execution is not restoring,
     * pausing, or paused.
     * @throws @ref SkillReportingError::ProtocolViolation The skill does not declare
     * @ref SkillMetadata::supportsPause.
     * @throws @ref SkillReportingError::InternalSystemError The scheduler failed to clear the
     * report.
     */
    virtual ::async::task<::tl::expected<void, ::rosa::Failure<SkillReportingError, ::rosa::TransportError>>>
    clearResumeIntervention() = 0;
    /**
     * Terminates the execution as succeeded.
     *
     * @par Remarks
     * The execution must have no in-flight descendants. The result must be `none` when the skill
     * declares no @ref SkillMetadata::successResultSchema, and must conform to it otherwise.
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param result The success result.
     * @throws @ref SkillReportingError::SkillExecutionAlreadyTerminated The execution has
     * terminated.
     * @throws @ref SkillReportingError::InvalidSkillExecutionState The execution is paused or
     * restoring.
     * @throws @ref SkillReportingError::InFlightDescendantsRemaining The execution still has
     * in-flight descendants (including paused descendants).
     * @throws @ref SkillReportingError::ProtocolViolation The result violates
     * @ref SkillMetadata::successResultSchema.
     * @throws @ref SkillReportingError::InternalSystemError The scheduler failed to record the
     * report.
     */
    virtual ::async::task<::tl::expected<void, ::rosa::Failure<SkillReportingError, ::rosa::TransportError>>>
    reportSucceeded(::tl::optional<JsonDocument> result) = 0;
    /**
     * Terminates the execution as failed with a skill-declared failure.
     *
     * @par Remarks
     * The execution must have no in-flight descendants. The failure must conform to
     * @ref SkillMetadata::failureResultSchema, or to the fixed failure structure when none is
     * declared.
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param failure The failure result.
     * @throws @ref SkillReportingError::SkillExecutionAlreadyTerminated The execution has
     * terminated.
     * @throws @ref SkillReportingError::InFlightDescendantsRemaining The execution still has
     * in-flight descendants (including paused descendants).
     * @throws @ref SkillReportingError::ProtocolViolation The failure document violates
     * @ref SkillMetadata::failureResultSchema.
     * @throws @ref SkillReportingError::InternalSystemError The scheduler failed to record the
     * report.
     */
    virtual ::async::task<::tl::expected<void, ::rosa::Failure<SkillReportingError, ::rosa::TransportError>>>
    reportFailed(JsonDocument failure) = 0;
    /**
     * Reports that stopping requested through @ref SkillLifecycle::onStop has completed.
     *
     * @par Remarks
     * The execution must be @ref SkillState::Stopping and have no in-flight descendants. The
     * execution terminates as @ref SkillState::Stopped. A report arriving after the stop deadline
     * does not change the terminal state.
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @throws @ref SkillReportingError::SkillExecutionAlreadyTerminated The execution has
     * terminated.
     * @throws @ref SkillReportingError::InvalidSkillExecutionState The execution is not
     * @ref SkillState::Stopping.
     * @throws @ref SkillReportingError::InFlightDescendantsRemaining The execution still has
     * in-flight descendants.
     * @throws @ref SkillReportingError::InternalSystemError The scheduler failed to record the
     * report.
     */
    virtual ::async::task<::tl::expected<void, ::rosa::Failure<SkillReportingError, ::rosa::TransportError>>>
    reportStopped() = 0;
    /**
     * Starts a direct child execution of this execution.
     *
     * @par Remarks
     * The scheduler sets the parent relationship; the skill cannot specify or alter it. Allowed
     * only while this execution is starting (@ref SkillState::Pending during
     * @ref SkillLifecycle::onStart), @ref SkillState::Running or @ref SkillState::Resuming.
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param skillRef The exact skill version to start.
     * @param instruction The instruction for the child execution.
     * @return The created child execution.
     * @throws @ref StartChildSkillError::SkillExecutionAlreadyTerminated This execution has
     * terminated.
     * @throws @ref StartChildSkillError::InvalidParentSkillExecutionState This execution is
     * restoring, paused, pausing or stopping.
     * @throws @ref StartChildSkillError::SkillCallCycleDetected The skill, in any version,
     * already appears in the call chain of this execution.
     * @throws @ref StartChildSkillError::SkillNotAvailable The skill is not registered or has
     * no available host.
     * @throws @ref StartChildSkillError::InstructionValidationFailed The instruction is missing
     * or does not conform to the instruction schema.
     * @throws @ref StartChildSkillError::SkillConcurrencyConflict The skill has reached its
     * cross-version in-flight execution limit.
     */
    virtual ::async::task<::tl::expected<SkillExecution, ::rosa::Failure<StartChildSkillError, ::rosa::TransportError>>>
    startChild(SkillRef skillRef, ::tl::optional<JsonDocument> instruction) = 0;
    /**
     * Requests a direct child execution to pause.
     *
     * @par Remarks
     * Allowed while this execution is starting (@ref SkillState::Pending during
     * @ref SkillLifecycle::onStart), @ref SkillState::Running, @ref SkillState::Resuming or
     * @ref SkillState::Pausing.
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param childExecutionId Identifier of a direct child execution.
     * @throws @ref ChildSkillSchedulingError::SkillExecutionAlreadyTerminated This execution has
     * terminated.
     * @throws @ref ChildSkillSchedulingError::InvalidParentSkillExecutionState This execution is
     * restoring, paused or stopping.
     * @throws @ref ChildSkillSchedulingError::ChildSkillNotFound The target is not a direct child
     * of this execution.
     * @throws @ref ChildSkillSchedulingError::ChildSkillExecutionAlreadyTerminated The child
     * execution has terminated.
     * @throws @ref ChildSkillSchedulingError::PauseNotSupported The child skill does not support
     * pausing.
     * @throws @ref ChildSkillSchedulingError::InvalidChildSkillExecutionState The child execution
     * is not @ref SkillState::Running.
     */
    virtual ::async::task<::tl::expected<void, ::rosa::Failure<ChildSkillSchedulingError, ::rosa::TransportError>>>
    pauseChild(SkillExecutionId childExecutionId) = 0;
    /**
     * Requests a paused direct child execution to resume.
     *
     * @par Remarks
     * Allowed while this execution is starting (@ref SkillState::Pending during
     * @ref SkillLifecycle::onStart), @ref SkillState::Running or @ref SkillState::Resuming.
     * Not blocked by a child's resume intervention requirement; resuming the child clears its
     * active resume intervention requirement.
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param childExecutionId Identifier of a direct child execution.
     * @throws @ref ChildSkillSchedulingError::SkillExecutionAlreadyTerminated This execution has
     * terminated.
     * @throws @ref ChildSkillSchedulingError::InvalidParentSkillExecutionState This execution is
     * restoring, paused, pausing or stopping.
     * @throws @ref ChildSkillSchedulingError::ChildSkillNotFound The target is not a direct child
     * of this execution.
     * @throws @ref ChildSkillSchedulingError::ChildSkillExecutionAlreadyTerminated The child
     * execution has terminated.
     * @throws @ref ChildSkillSchedulingError::PauseNotSupported The child skill does not support
     * pausing.
     * @throws @ref ChildSkillSchedulingError::InvalidChildSkillExecutionState The child execution
     * is not @ref SkillState::Paused.
     */
    virtual ::async::task<::tl::expected<void, ::rosa::Failure<ChildSkillSchedulingError, ::rosa::TransportError>>>
    resumeChild(SkillExecutionId childExecutionId) = 0;
    /**
     * Requests a direct child execution and all its descendants to stop.
     *
     * @par Remarks
     * Allowed while this execution is starting (@ref SkillState::Pending during
     * @ref SkillLifecycle::onStart), @ref SkillState::Running, @ref SkillState::Resuming,
     * @ref SkillState::Pausing or @ref SkillState::Stopping. Idempotent: returns `ok` when the
     * direct child is already @ref SkillState::Stopping or has already reached a terminal state.
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param childExecutionId Identifier of a direct child execution.
     * @throws @ref ChildSkillSchedulingError::SkillExecutionAlreadyTerminated This execution has
     * terminated.
     * @throws @ref ChildSkillSchedulingError::InvalidParentSkillExecutionState This execution is
     * restoring or paused.
     * @throws @ref ChildSkillSchedulingError::ChildSkillNotFound The target is not a direct child
     * of this execution.
     */
    virtual ::async::task<::tl::expected<void, ::rosa::Failure<ChildSkillSchedulingError, ::rosa::TransportError>>>
    stopChild(SkillExecutionId childExecutionId) = 0;
    virtual ::rosa::StateView<SkillStatus, ::rosa::Issue<ChildSkillObservationError, ::rosa::TransportError>>
    observeChildStatus(SkillExecutionId childExecutionId) const = 0;
};

/**
 * Errors of reports made through @ref SkillContext.
 */
enum class SkillReportingError {
    kSkillExecutionAlreadyTerminated = 0,
    kInvalidSkillExecutionState = 1,
    kInFlightDescendantsRemaining = 2,
    kProtocolViolation = 3,
    kInternalSystemError = 4,
};

inline constexpr ::std::string_view toString(SkillReportingError value) noexcept {
    switch (value) {
    case SkillReportingError::kSkillExecutionAlreadyTerminated:
        return "SkillExecutionAlreadyTerminated";
    case SkillReportingError::kInvalidSkillExecutionState:
        return "InvalidSkillExecutionState";
    case SkillReportingError::kInFlightDescendantsRemaining:
        return "InFlightDescendantsRemaining";
    case SkillReportingError::kProtocolViolation:
        return "ProtocolViolation";
    case SkillReportingError::kInternalSystemError:
        return "InternalSystemError";
    }
    return {};
}

/**
 * Errors of @ref SkillContext::startChild.
 */
enum class StartChildSkillError {
    kSkillExecutionAlreadyTerminated = 0,
    kInvalidParentSkillExecutionState = 1,
    kSkillCallCycleDetected = 2,
    kSkillNotAvailable = 3,
    kInstructionValidationFailed = 4,
    kSkillConcurrencyConflict = 5,
};

inline constexpr ::std::string_view toString(StartChildSkillError value) noexcept {
    switch (value) {
    case StartChildSkillError::kSkillExecutionAlreadyTerminated:
        return "SkillExecutionAlreadyTerminated";
    case StartChildSkillError::kInvalidParentSkillExecutionState:
        return "InvalidParentSkillExecutionState";
    case StartChildSkillError::kSkillCallCycleDetected:
        return "SkillCallCycleDetected";
    case StartChildSkillError::kSkillNotAvailable:
        return "SkillNotAvailable";
    case StartChildSkillError::kInstructionValidationFailed:
        return "InstructionValidationFailed";
    case StartChildSkillError::kSkillConcurrencyConflict:
        return "SkillConcurrencyConflict";
    }
    return {};
}

/**
 * Errors of controlling a direct child execution through @ref SkillContext.
 */
enum class ChildSkillSchedulingError {
    kSkillExecutionAlreadyTerminated = 0,
    kInvalidParentSkillExecutionState = 1,
    kChildSkillNotFound = 2,
    kChildSkillExecutionAlreadyTerminated = 3,
    kPauseNotSupported = 4,
    kInvalidChildSkillExecutionState = 5,
};

inline constexpr ::std::string_view toString(ChildSkillSchedulingError value) noexcept {
    switch (value) {
    case ChildSkillSchedulingError::kSkillExecutionAlreadyTerminated:
        return "SkillExecutionAlreadyTerminated";
    case ChildSkillSchedulingError::kInvalidParentSkillExecutionState:
        return "InvalidParentSkillExecutionState";
    case ChildSkillSchedulingError::kChildSkillNotFound:
        return "ChildSkillNotFound";
    case ChildSkillSchedulingError::kChildSkillExecutionAlreadyTerminated:
        return "ChildSkillExecutionAlreadyTerminated";
    case ChildSkillSchedulingError::kPauseNotSupported:
        return "PauseNotSupported";
    case ChildSkillSchedulingError::kInvalidChildSkillExecutionState:
        return "InvalidChildSkillExecutionState";
    }
    return {};
}

/**
 * Errors of @ref SkillContext::observeChildStatus.
 */
enum class ChildSkillObservationError {
    kChildSkillExecutionNotFound = 0,
};

inline constexpr ::std::string_view toString(ChildSkillObservationError value) noexcept {
    switch (value) {
    case ChildSkillObservationError::kChildSkillExecutionNotFound:
        return "ChildSkillExecutionNotFound";
    }
    return {};
}

} // namespace rosa::behavior
