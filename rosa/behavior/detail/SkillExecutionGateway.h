// ts2x-generated: DO NOT EDIT.
#pragma once

#include <async++.h>
#include <rosa/ErrorHandling.h>
#include <rosa/StateView.h>

#include <tl/expected.hpp>
#include <tl/optional.hpp>

#include "rosa/behavior/SkillContext.h"
#include "rosa/behavior/SkillLifecycle.h"
#include "rosa/behavior/SkillTypes.h"
#include "rosa/behavior/detail/SkillHost.h"

namespace rosa::behavior {

enum class ChildSkillObservationError;
struct SkillStatus;
} // namespace rosa::behavior

namespace rosa::behavior::detail {

/**
 * Control-plane gateway through which skill host processes report execution state and schedule
 * child skills on behalf of @ref SkillContext.
 */
class SkillExecutionGateway {
   protected:
    SkillExecutionGateway() = default;

   public:
    SkillExecutionGateway(const SkillExecutionGateway&) = delete;
    SkillExecutionGateway& operator=(const SkillExecutionGateway&) = delete;
    SkillExecutionGateway(SkillExecutionGateway&&) = delete;
    SkillExecutionGateway& operator=(SkillExecutionGateway&&) = delete;
    virtual ~SkillExecutionGateway() = default;

    /**
     * Forwards an intermediate progress report from a hosted skill to the scheduler.
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param sessionId Host session identity.
     * @param executionId Execution identity.
     * @param progress Progress document.
     * @throws @ref SkillReportingError::SkillExecutionAlreadyTerminated The execution has terminated.
     * @throws @ref SkillReportingError::ProtocolViolation The report violates skill metadata or schema.
     */
    virtual ::async::task<::tl::expected<
        void, ::rosa::Failure<SkillHostSessionError, ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>>
    reportProgress(::rosa::behavior::SkillHostSessionId sessionId, ::rosa::behavior::SkillExecutionId executionId,
                   ::rosa::behavior::JsonDocument progress) = 0;
    /**
     * Stores the latest opaque checkpoint reported by a hosted skill.
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param sessionId Host session identity.
     * @param executionId Execution identity.
     * @param checkpoint Opaque checkpoint document.
     * @throws @ref SkillReportingError::SkillExecutionAlreadyTerminated The execution has terminated.
     * @throws @ref SkillReportingError::ProtocolViolation The skill does not support restore.
     */
    virtual ::async::task<::tl::expected<
        void, ::rosa::Failure<SkillHostSessionError, ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>>
    reportCheckpoint(::rosa::behavior::SkillHostSessionId sessionId, ::rosa::behavior::SkillExecutionId executionId,
                     ::rosa::behavior::JsonDocument checkpoint) = 0;
    /**
     * Reports completion of a pause request.
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param sessionId Host session identity.
     * @param executionId Execution identity.
     * @throws @ref SkillReportingError::InvalidSkillExecutionState The execution is not pausing.
     * @throws @ref SkillReportingError::InFlightDescendantsRemaining Descendants have not converged.
     */
    virtual ::async::task<::tl::expected<
        void, ::rosa::Failure<SkillHostSessionError, ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>>
    reportPaused(::rosa::behavior::SkillHostSessionId sessionId, ::rosa::behavior::SkillExecutionId executionId) = 0;
    /**
     * Marks a hosted execution as requiring human intervention before resuming.
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param sessionId Host session identity.
     * @param executionId Execution identity.
     * @throws @ref SkillReportingError::SkillExecutionAlreadyTerminated The execution has terminated.
     * @throws @ref SkillReportingError::InvalidSkillExecutionState The execution is not restoring, pausing, or paused.
     * @throws @ref SkillReportingError::ProtocolViolation The skill does not support pausing.
     */
    virtual ::async::task<::tl::expected<
        void, ::rosa::Failure<SkillHostSessionError, ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>>
    reportResumeIntervention(::rosa::behavior::SkillHostSessionId sessionId,
                             ::rosa::behavior::SkillExecutionId executionId) = 0;
    /**
     * Clears a previously reported resume intervention requirement for a hosted execution.
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param sessionId Host session identity.
     * @param executionId Execution identity.
     * @throws @ref SkillReportingError::SkillExecutionAlreadyTerminated The execution has terminated.
     * @throws @ref SkillReportingError::InvalidSkillExecutionState The execution is not restoring, pausing, or paused.
     * @throws @ref SkillReportingError::ProtocolViolation The skill does not support pausing.
     */
    virtual ::async::task<::tl::expected<
        void, ::rosa::Failure<SkillHostSessionError, ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>>
    clearResumeIntervention(::rosa::behavior::SkillHostSessionId sessionId,
                            ::rosa::behavior::SkillExecutionId executionId) = 0;
    /**
     * Reports successful termination of an execution.
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param sessionId Host session identity.
     * @param executionId Execution identity.
     * @param result Optional success result.
     * @throws @ref SkillReportingError::InvalidSkillExecutionState The execution cannot succeed in its current state.
     * @throws @ref SkillReportingError::InFlightDescendantsRemaining Descendants are still in flight.
     */
    virtual ::async::task<::tl::expected<
        void, ::rosa::Failure<SkillHostSessionError, ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>>
    reportSucceeded(::rosa::behavior::SkillHostSessionId sessionId, ::rosa::behavior::SkillExecutionId executionId,
                    ::tl::optional<::rosa::behavior::JsonDocument> result) = 0;
    /**
     * Reports skill-declared failure of an execution.
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param sessionId Host session identity.
     * @param executionId Execution identity.
     * @param failure Failure document.
     * @throws @ref SkillReportingError::InFlightDescendantsRemaining Descendants are still in flight.
     * @throws @ref SkillReportingError::ProtocolViolation The failure document is invalid.
     */
    virtual ::async::task<::tl::expected<
        void, ::rosa::Failure<SkillHostSessionError, ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>>
    reportFailed(::rosa::behavior::SkillHostSessionId sessionId, ::rosa::behavior::SkillExecutionId executionId,
                 ::rosa::behavior::JsonDocument failure) = 0;
    /**
     * Reports completion of a stop request.
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param sessionId Host session identity.
     * @param executionId Execution identity.
     * @throws @ref SkillReportingError::InvalidSkillExecutionState The execution is not stopping.
     * @throws @ref SkillReportingError::InFlightDescendantsRemaining Descendants are still in flight.
     */
    virtual ::async::task<::tl::expected<
        void, ::rosa::Failure<SkillHostSessionError, ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>>
    reportStopped(::rosa::behavior::SkillHostSessionId sessionId, ::rosa::behavior::SkillExecutionId executionId) = 0;
    /**
     * Starts a direct child execution on behalf of the current skill context.
     *
     * @par Remarks
     * The gateway derives and enforces the parent relationship from `parentExecutionId`.
     * The child is created only after skill availability, call-cycle and instruction checks pass.
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param sessionId Host session identity.
     * @param parentExecutionId Current parent execution identity.
     * @param skillRef Exact child skill version to start.
     * @param instruction Validated child instruction, or `none` when no instruction is needed.
     * @return The created child execution.
     * @throws @ref StartChildSkillError::SkillExecutionAlreadyTerminated The parent has terminated.
     * @throws @ref StartChildSkillError::InvalidParentSkillExecutionState The parent cannot start children in its
     * current state.
     * @throws @ref StartChildSkillError::SkillCallCycleDetected The child would create a call cycle.
     * @throws @ref StartChildSkillError::SkillNotAvailable The child skill has no available host.
     * @throws @ref StartChildSkillError::InstructionValidationFailed The instruction is invalid.
     * @throws @ref StartChildSkillError::SkillConcurrencyConflict The child skill limit is reached.
     */
    virtual ::async::task<::tl::expected<
        ::rosa::behavior::SkillExecution,
        ::rosa::Failure<SkillHostSessionError, ::rosa::behavior::StartChildSkillError, ::rosa::TransportError>>>
    startChild(::rosa::behavior::SkillHostSessionId sessionId, ::rosa::behavior::SkillExecutionId parentExecutionId,
               ::rosa::behavior::SkillRef skillRef, ::tl::optional<::rosa::behavior::JsonDocument> instruction) = 0;
    /**
     * Requests a direct child execution to pause.
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param sessionId Host session identity.
     * @param parentExecutionId Current parent execution identity.
     * @param childExecutionId Direct child execution identity.
     * @throws @ref ChildSkillSchedulingError::ChildSkillNotFound The child is not directly owned by the parent.
     * @throws @ref ChildSkillSchedulingError::PauseNotSupported The child does not support pausing.
     * @throws @ref ChildSkillSchedulingError::InvalidChildSkillExecutionState The child is not running.
     */
    virtual ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError,
                                                               SkillHostSessionError, ::rosa::TransportError>>>
    pauseChild(::rosa::behavior::SkillHostSessionId sessionId, ::rosa::behavior::SkillExecutionId parentExecutionId,
               ::rosa::behavior::SkillExecutionId childExecutionId) = 0;
    /**
     * Resumes a direct child execution that is paused.
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param sessionId Host session identity.
     * @param parentExecutionId Current parent execution identity.
     * @param childExecutionId Direct child execution identity.
     * @throws @ref ChildSkillSchedulingError::ChildSkillNotFound The child is not directly owned by the parent.
     * @throws @ref ChildSkillSchedulingError::PauseNotSupported The child does not support pausing.
     * @throws @ref ChildSkillSchedulingError::InvalidChildSkillExecutionState The child is not paused.
     */
    virtual ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError,
                                                               SkillHostSessionError, ::rosa::TransportError>>>
    resumeChild(::rosa::behavior::SkillHostSessionId sessionId, ::rosa::behavior::SkillExecutionId parentExecutionId,
                ::rosa::behavior::SkillExecutionId childExecutionId) = 0;
    /**
     * Requests a direct child execution and its descendants to stop.
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param sessionId Host session identity.
     * @param parentExecutionId Current parent execution identity.
     * @param childExecutionId Direct child execution identity.
     * @throws @ref ChildSkillSchedulingError::ChildSkillNotFound The child is not directly owned by the parent.
     */
    virtual ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError,
                                                               SkillHostSessionError, ::rosa::TransportError>>>
    stopChild(::rosa::behavior::SkillHostSessionId sessionId, ::rosa::behavior::SkillExecutionId parentExecutionId,
              ::rosa::behavior::SkillExecutionId childExecutionId) = 0;
    /**
     * Observes the status of a direct child execution.
     * @param sessionId Host session identity.
     * @param parentExecutionId Current parent execution identity.
     * @param childExecutionId Direct child execution identity.
     * @return A live status view for the direct child.
     */
    virtual ::rosa::StateView<
        ::rosa::behavior::SkillStatus,
        ::rosa::Issue<::rosa::behavior::ChildSkillObservationError, SkillHostSessionError, ::rosa::TransportError>>
    observeChildStatus(::rosa::behavior::SkillHostSessionId sessionId,
                       ::rosa::behavior::SkillExecutionId parentExecutionId,
                       ::rosa::behavior::SkillExecutionId childExecutionId) const = 0;
};

} // namespace rosa::behavior::detail
