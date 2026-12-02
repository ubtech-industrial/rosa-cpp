// ts2x-generated: DO NOT EDIT.
#pragma once

#include <stdint.h>

#include <chrono>
#include <string_view>
#include <tl/optional.hpp>

#include "rosa/behavior/SkillTypes.h"

namespace rosa::behavior {

enum class EStopAction;
/**
 * Lifecycle hooks implemented by a skill and invoked by its host on behalf of the scheduler.
 *
 * @par Remarks
 * Each skill instance serves exactly one execution. Hooks are synchronous and only accept the
 * requested transition; completion and results are reported through @ref SkillContext.
 * A hook that throws an uncaught exception terminates the execution as failed with the system
 * failure reason @ref SkillSystemFailureReason::ProtocolViolation. Skills never modify the scheduler-owned
 * @ref SkillState directly.
 */
class SkillLifecycle {
   protected:
    SkillLifecycle() = default;

   public:
    SkillLifecycle(const SkillLifecycle&) = delete;
    SkillLifecycle& operator=(const SkillLifecycle&) = delete;
    SkillLifecycle(SkillLifecycle&&) = delete;
    SkillLifecycle& operator=(SkillLifecycle&&) = delete;
    virtual ~SkillLifecycle() = default;

    /**
     * Starts the execution.
     *
     * @par Remarks
     * Invoked when @ref SkillExecution::checkpoint is `none`. The execution becomes
     * @ref SkillState::Running after this hook returns.
     * @param instruction The validated instruction snapshot, or `none` when the skill declares
     * no instruction schema.
     */
    virtual void onStart(::tl::optional<JsonDocument> instruction) = 0;
    /**
     * Restores the execution's own in-memory state from a previously reported checkpoint into a
     * paused state.
     *
     * @par Remarks
     * Invoked only for skills that declare @ref SkillMetadata::supportsRestore when
     * @ref SkillExecution::checkpoint is present. The execution moves from
     * @ref SkillState::Pending to @ref SkillState::Paused after this hook returns, and only
     * begins active execution when @ref SkillLifecycle::onResume is subsequently invoked.
     * Child executions cannot be started or restored during @ref SkillLifecycle::onRestore or
     * while @ref SkillState::Paused; any child restoration must be initiated after
     * @ref SkillLifecycle::onResume is invoked.
     * If human intervention is required before resuming, the skill may call
     * @ref SkillContext::reportResumeIntervention during this hook or while paused.
     * @param instruction The validated initial instruction snapshot, or `none` when the skill
     * declares no instruction schema.
     * @param checkpoint The checkpoint snapshot reported by a previous execution.
     */
    virtual void onRestore(::tl::optional<JsonDocument> instruction, JsonDocument checkpoint) = 0;
    /**
     * Requests the running execution to pause.
     *
     * @par Remarks
     * Invoked only for skills that declare @ref SkillMetadata::supportsPause. The execution
     * stays @ref SkillState::Pausing until the skill calls @ref SkillContext::reportPaused.
     * The effective deadline is the smaller of the returned duration and the system maximum;
     * missing it terminates the execution as failed with the system failure reason
     * @ref SkillSystemFailureReason::PauseTimeout.
     * If human intervention is required before resuming, the skill should call
     * @ref SkillContext::reportResumeIntervention before @ref SkillContext::reportPaused.
     * @return The time the skill needs to complete pausing.
     */
    virtual ::std::chrono::duration<int64_t, ::std::nano> onPause() = 0;
    /**
     * Resumes the paused execution.
     *
     * @par Remarks
     * Invoked only for skills that declare @ref SkillMetadata::supportsPause. The
     * execution moves from @ref SkillState::Resuming to @ref SkillState::Running after this
     * hook returns.
     */
    virtual void onResume() = 0;
    /**
     * Requests the execution to perform a controlled stop.
     *
     * @par Remarks
     * Stopping preempts every non-terminal state. The execution stays
     * @ref SkillState::Stopping until the skill calls @ref SkillContext::reportStopped.
     * The effective deadline is the smaller of the returned duration and the system maximum;
     * missing it terminates the execution as failed with the system failure reason
     * @ref SkillSystemFailureReason::StopTimeout.
     * @return The time the skill needs to complete stopping.
     */
    virtual ::std::chrono::duration<int64_t, ::std::nano> onStop() = 0;
    /**
     * Notifies the skill of an emergency stop.
     *
     * @par Remarks
     * The scheduler has already moved the execution to @ref SkillState::Paused or
     * @ref SkillState::Stopped before invoking this hook, without invoking
     * @ref SkillLifecycle::onPause or @ref SkillLifecycle::onStop. The skill must not report
     * the transition.
     * When `action` is @ref EStopAction::Paused, the skill may still call
     * @ref SkillContext::reportResumeIntervention if human intervention is required before
     * resuming.
     * @param action Whether the execution was paused or stopped.
     */
    virtual void onEStop(EStopAction action) = 0;
};

/**
 * Action taken by the scheduler on an execution when an emergency stop occurs.
 */
enum class EStopAction {
    kPaused = 0,
    kStopped = 1,
};

inline constexpr ::std::string_view toString(EStopAction value) noexcept {
    switch (value) {
    case EStopAction::kPaused:
        return "Paused";
    case EStopAction::kStopped:
        return "Stopped";
    }
    return {};
}

/**
 * System-level reasons for failing a skill execution.
 */
enum class SkillSystemFailureReason {
    kProtocolViolation = 0,
    kPauseTimeout = 1,
    kStopTimeout = 2,
    kSkillHostUnavailable = 3,
    kSkillPackageUnavailable = 4,
};

inline constexpr ::std::string_view toString(SkillSystemFailureReason value) noexcept {
    switch (value) {
    case SkillSystemFailureReason::kProtocolViolation:
        return "ProtocolViolation";
    case SkillSystemFailureReason::kPauseTimeout:
        return "PauseTimeout";
    case SkillSystemFailureReason::kStopTimeout:
        return "StopTimeout";
    case SkillSystemFailureReason::kSkillHostUnavailable:
        return "SkillHostUnavailable";
    case SkillSystemFailureReason::kSkillPackageUnavailable:
        return "SkillPackageUnavailable";
    }
    return {};
}

/**
 * Discriminant for the mutually exclusive failure payloads.
 */
enum class SkillFailureKind {
    kSystem = 0,
    kSkill = 1,
};

inline constexpr ::std::string_view toString(SkillFailureKind value) noexcept {
    switch (value) {
    case SkillFailureKind::kSystem:
        return "System";
    case SkillFailureKind::kSkill:
        return "Skill";
    }
    return {};
}

/**
 * Failure details of a failed skill execution.
 *
 * @par Remarks
 * Exactly one of @ref SkillFailure::systemReason or @ref SkillFailure::skillFailure is
 * present (`some`), and the other is `none`.
 */
struct SkillFailure {
    /**
     * Present when the execution was terminated by the system.
     */
    SkillFailureKind kind{};
    ::tl::optional<SkillSystemFailureReason> systemReason{};
    /**
     * Present when the execution terminated itself through @ref SkillContext::reportFailed.
     */
    ::tl::optional<JsonDocument> skillFailure{};
};

/**
 * All observable lifecycle states of a skill execution.
 */
enum class SkillState {
    kPending = 0,
    kRestoring = 1,
    kRunning = 2,
    kPausing = 3,
    kPaused = 4,
    kResuming = 5,
    kStopping = 6,
    kSucceeded = 7,
    kFailed = 8,
    kStopped = 9,
};

inline constexpr ::std::string_view toString(SkillState value) noexcept {
    switch (value) {
    case SkillState::kPending:
        return "Pending";
    case SkillState::kRestoring:
        return "Restoring";
    case SkillState::kRunning:
        return "Running";
    case SkillState::kPausing:
        return "Pausing";
    case SkillState::kPaused:
        return "Paused";
    case SkillState::kResuming:
        return "Resuming";
    case SkillState::kStopping:
        return "Stopping";
    case SkillState::kSucceeded:
        return "Succeeded";
    case SkillState::kFailed:
        return "Failed";
    case SkillState::kStopped:
        return "Stopped";
    }
    return {};
}

/**
 * Observable status of one skill execution.
 */
struct SkillStatus {
    SkillExecutionId executionId{};
    /**
     * The exact skill version being executed.
     */
    SkillRef skillRef{};
    /**
     * Current lifecycle state of the execution.
     */
    SkillState state{};
    /**
     * Latest progress reported by the skill; `none` when nothing has been reported.
     */
    ::tl::optional<JsonDocument> progress{};
    /**
     * Present when the execution entered its current @ref SkillState::Paused or
     * @ref SkillState::Stopped state due to an emergency stop; reset to `none` when a paused
     * execution is resumed.
     */
    ::tl::optional<EStopAction> eStopAction{};
    /**
     * Present when @ref SkillStatus::state is @ref SkillState::Succeeded and a result was reported.
     */
    ::tl::optional<JsonDocument> successResult{};
    /**
     * Present when @ref SkillStatus::state is @ref SkillState::Failed.
     */
    ::tl::optional<SkillFailure> failure{};
    /**
     * Whether this execution currently requires human intervention before resuming.
     *
     * @par Remarks
     * Always `false` outside @ref SkillState::Restoring, @ref SkillState::Pausing,
     * and @ref SkillState::Paused.
     */
    bool resumeInterventionRequired{};
};

} // namespace rosa::behavior
