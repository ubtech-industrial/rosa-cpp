// ts2x-generated: DO NOT EDIT.
#pragma once

#include <async++.h>
#include <rosa/ErrorHandling.h>
#include <stdint.h>

#include <chrono>
#include <string_view>
#include <tl/expected.hpp>

#include "rosa/behavior/SkillLifecycle.h"
#include "rosa/behavior/SkillTypes.h"

namespace rosa::behavior::detail {

enum class SkillHostSessionError;
enum class StartSkillExecutionError;
enum class RestoreSkillExecutionError;
enum class ControlSkillExecutionError;
/**
 * Lifecycle commands sent by the control plane to a skill host process.
 *
 * @par Remarks
 * The host invokes the matching @ref SkillLifecycle hook of the local skill instance and
 * returns once the hook returns. Completion of pausing and stopping is reported separately
 * through @ref SkillExecutionGateway. An execution stays bound to the host it was assigned to
 * and is never migrated.
 */
class SkillHost {
   protected:
    SkillHost() = default;

   public:
    SkillHost(const SkillHost&) = delete;
    SkillHost& operator=(const SkillHost&) = delete;
    SkillHost(SkillHost&&) = delete;
    SkillHost& operator=(SkillHost&&) = delete;
    virtual ~SkillHost() = default;

    /**
     * Starts a pending execution by invoking @ref SkillLifecycle::onStart.
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param sessionId Identifier of the host session the command targets.
     * @param execution The execution created by the scheduler.
     * @throws @ref SkillHostSessionError The session is not valid for the command.
     * @throws @ref StartSkillExecutionError::SkillNotHosted The host does not provide the skill.
     * @throws @ref StartSkillExecutionError::SkillExecutionAlreadyExists The execution has
     * already been started on this host; the hook is not invoked again.
     * @throws @ref StartSkillExecutionError::SkillExecutionStartFailed The start hook threw.
     */
    virtual ::async::task<
        ::tl::expected<void, ::rosa::Failure<SkillHostSessionError, StartSkillExecutionError, ::rosa::TransportError>>>
    startExecution(::rosa::behavior::SkillHostSessionId sessionId, ::rosa::behavior::SkillExecution execution) = 0;
    /**
     * Restores a pending execution into @ref SkillState::Paused by invoking
     * @ref SkillLifecycle::onRestore.
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param sessionId Identifier of the host session the command targets.
     * @param execution The execution created by the scheduler with a checkpoint.
     * @throws @ref SkillHostSessionError The session is not valid for the command.
     * @throws @ref RestoreSkillExecutionError::SkillNotHosted The host does not provide the skill.
     * @throws @ref RestoreSkillExecutionError::SkillExecutionAlreadyExists The execution has
     * already been started or restored on this host; the hook is not invoked again.
     * @throws @ref RestoreSkillExecutionError::SkillExecutionRestoreFailed The restore hook threw.
     */
    virtual ::async::task<::tl::expected<
        void, ::rosa::Failure<RestoreSkillExecutionError, SkillHostSessionError, ::rosa::TransportError>>>
    restoreExecution(::rosa::behavior::SkillHostSessionId sessionId, ::rosa::behavior::SkillExecution execution) = 0;
    /**
     * Requests an execution to pause by invoking @ref SkillLifecycle::onPause.
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param sessionId Identifier of the host session the command targets.
     * @param executionId Identifier of the execution.
     * @return The time the skill needs to complete pausing.
     * @throws @ref ControlSkillExecutionError::SkillExecutionNotFound The execution is not
     * running on this host.
     * @throws @ref ControlSkillExecutionError::InvalidSkillExecutionState The execution is not
     * running.
     * @throws @ref ControlSkillExecutionError::SkillExecutionControlFailed The pause hook threw.
     * @throws @ref SkillHostSessionError The session is not valid for the command.
     */
    virtual ::async::task<
        ::tl::expected<::std::chrono::duration<int64_t, ::std::nano>,
                       ::rosa::Failure<ControlSkillExecutionError, SkillHostSessionError, ::rosa::TransportError>>>
    pauseExecution(::rosa::behavior::SkillHostSessionId sessionId, ::rosa::behavior::SkillExecutionId executionId) = 0;
    /**
     * Resumes a paused execution by invoking @ref SkillLifecycle::onResume.
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param sessionId Identifier of the host session the command targets.
     * @param executionId Identifier of the execution.
     * @throws @ref ControlSkillExecutionError::SkillExecutionNotFound The execution is not
     * running on this host.
     * @throws @ref ControlSkillExecutionError::InvalidSkillExecutionState The execution is not
     * paused.
     * @throws @ref ControlSkillExecutionError::SkillExecutionControlFailed The resume hook threw.
     * @throws @ref SkillHostSessionError The session is not valid for the command.
     */
    virtual ::async::task<::tl::expected<
        void, ::rosa::Failure<ControlSkillExecutionError, SkillHostSessionError, ::rosa::TransportError>>>
    resumeExecution(::rosa::behavior::SkillHostSessionId sessionId, ::rosa::behavior::SkillExecutionId executionId) = 0;
    /**
     * Requests an execution to stop by invoking @ref SkillLifecycle::onStop.
     *
     * @par Remarks
     * Idempotent: when the execution is already @ref SkillState::Stopping on this host, returns
     * the remaining stop deadline without invoking @ref SkillLifecycle::onStop again.
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param sessionId Identifier of the host session the command targets.
     * @param executionId Identifier of the execution.
     * @return The time the skill needs to complete stopping.
     * @throws @ref ControlSkillExecutionError::SkillExecutionNotFound The execution is not
     * active on this host.
     * @throws @ref ControlSkillExecutionError::SkillExecutionControlFailed The stop hook threw.
     * @throws @ref SkillHostSessionError The session is not valid for the command.
     */
    virtual ::async::task<
        ::tl::expected<::std::chrono::duration<int64_t, ::std::nano>,
                       ::rosa::Failure<ControlSkillExecutionError, SkillHostSessionError, ::rosa::TransportError>>>
    stopExecution(::rosa::behavior::SkillHostSessionId sessionId, ::rosa::behavior::SkillExecutionId executionId) = 0;
    /**
     * Notifies an execution of an emergency stop by invoking @ref SkillLifecycle::onEStop.
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param sessionId Identifier of the host session the command targets.
     * @param executionId Identifier of the execution.
     * @param action Whether the scheduler paused or stopped the execution.
     * @throws @ref ControlSkillExecutionError::SkillExecutionNotFound The execution is not
     * present on this host.
     * @throws @ref ControlSkillExecutionError::SkillExecutionControlFailed The E-Stop hook threw.
     * @throws @ref SkillHostSessionError The session is not valid for the command.
     */
    virtual ::async::task<::tl::expected<
        void, ::rosa::Failure<ControlSkillExecutionError, SkillHostSessionError, ::rosa::TransportError>>>
    notifyEStop(::rosa::behavior::SkillHostSessionId sessionId, ::rosa::behavior::SkillExecutionId executionId,
                ::rosa::behavior::EStopAction action) = 0;
};

/**
 * Errors of validating the host session that a message targets or comes from.
 */
enum class SkillHostSessionError {
    kSkillHostSessionNotFound = 0,
    kStaleSkillHostSession = 1,
    kInvalidControlPlaneEpoch = 2,
};

inline constexpr ::std::string_view toString(SkillHostSessionError value) noexcept {
    switch (value) {
    case SkillHostSessionError::kSkillHostSessionNotFound:
        return "SkillHostSessionNotFound";
    case SkillHostSessionError::kStaleSkillHostSession:
        return "StaleSkillHostSession";
    case SkillHostSessionError::kInvalidControlPlaneEpoch:
        return "InvalidControlPlaneEpoch";
    }
    return {};
}

/**
 * Errors of @ref SkillHost::startExecution.
 */
enum class StartSkillExecutionError {
    kSkillNotHosted = 0,
    kSkillExecutionAlreadyExists = 1,
    kSkillExecutionStartFailed = 2,
};

inline constexpr ::std::string_view toString(StartSkillExecutionError value) noexcept {
    switch (value) {
    case StartSkillExecutionError::kSkillNotHosted:
        return "SkillNotHosted";
    case StartSkillExecutionError::kSkillExecutionAlreadyExists:
        return "SkillExecutionAlreadyExists";
    case StartSkillExecutionError::kSkillExecutionStartFailed:
        return "SkillExecutionStartFailed";
    }
    return {};
}

/**
 * Errors of @ref SkillHost::restoreExecution.
 */
enum class RestoreSkillExecutionError {
    kSkillNotHosted = 0,
    kSkillExecutionAlreadyExists = 1,
    kSkillExecutionRestoreFailed = 2,
};

inline constexpr ::std::string_view toString(RestoreSkillExecutionError value) noexcept {
    switch (value) {
    case RestoreSkillExecutionError::kSkillNotHosted:
        return "SkillNotHosted";
    case RestoreSkillExecutionError::kSkillExecutionAlreadyExists:
        return "SkillExecutionAlreadyExists";
    case RestoreSkillExecutionError::kSkillExecutionRestoreFailed:
        return "SkillExecutionRestoreFailed";
    }
    return {};
}

/**
 * Errors of controlling an execution through @ref SkillHost.
 */
enum class ControlSkillExecutionError {
    kSkillExecutionNotFound = 0,
    kInvalidSkillExecutionState = 1,
    kSkillExecutionControlFailed = 2,
};

inline constexpr ::std::string_view toString(ControlSkillExecutionError value) noexcept {
    switch (value) {
    case ControlSkillExecutionError::kSkillExecutionNotFound:
        return "SkillExecutionNotFound";
    case ControlSkillExecutionError::kInvalidSkillExecutionState:
        return "InvalidSkillExecutionState";
    case ControlSkillExecutionError::kSkillExecutionControlFailed:
        return "SkillExecutionControlFailed";
    }
    return {};
}

} // namespace rosa::behavior::detail
