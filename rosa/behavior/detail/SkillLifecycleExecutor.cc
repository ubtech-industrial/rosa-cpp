#include "rosa/behavior/detail/SkillLifecycleExecutor.h"

#include <exception>

#include "rosa/behavior/Skill.h"

namespace rosa::behavior::detail {

tl::expected<void, SkillLifecycleError> SkillLifecycleExecutor::start(
    const std::string& executionId, ::rosa::behavior::SkillContext& context,
    tl::optional<::rosa::behavior::JsonDocument> instruction) {
    const auto record = store_.snapshot(executionId);
    if (!record)
        return tl::make_unexpected(SkillLifecycleError::kNotFound);
    try {
        record->skill->hostStart(context, std::move(instruction));
        if (!store_.finishStart(executionId))
            return tl::make_unexpected(SkillLifecycleError::kInvalidState);
        return {};
    } catch (const std::exception&) {
        store_.setState(executionId, LocalExecutionState::kTerminal, SkillState::kFailed);
        store_.erase(executionId);
        return tl::make_unexpected(SkillLifecycleError::kUserCallbackFailed);
    } catch (...) {
        store_.setState(executionId, LocalExecutionState::kTerminal, SkillState::kFailed);
        store_.erase(executionId);
        return tl::make_unexpected(SkillLifecycleError::kUserCallbackFailed);
    }
}

tl::expected<void, SkillLifecycleError> SkillLifecycleExecutor::restore(
    const std::string& executionId, ::rosa::behavior::SkillContext& context,
    tl::optional<::rosa::behavior::JsonDocument> instruction, ::rosa::behavior::JsonDocument checkpoint) {
    const auto record = store_.snapshot(executionId);
    if (!record)
        return tl::make_unexpected(SkillLifecycleError::kNotFound);
    try {
        record->skill->hostRestore(context, std::move(instruction), std::move(checkpoint));
        if (!store_.finishRestore(executionId))
            return tl::make_unexpected(SkillLifecycleError::kInvalidState);
        return {};
    } catch (const std::exception&) {
        store_.setState(executionId, LocalExecutionState::kTerminal, SkillState::kFailed);
        store_.erase(executionId);
        return tl::make_unexpected(SkillLifecycleError::kUserCallbackFailed);
    } catch (...) {
        store_.setState(executionId, LocalExecutionState::kTerminal, SkillState::kFailed);
        store_.erase(executionId);
        return tl::make_unexpected(SkillLifecycleError::kUserCallbackFailed);
    }
}

tl::expected<std::chrono::duration<int64_t, std::nano>, SkillLifecycleError> SkillLifecycleExecutor::pause(
    const std::string& executionId) {
    const auto record = store_.snapshot(executionId);
    if (!record)
        return tl::make_unexpected(SkillLifecycleError::kNotFound);
    if (record->localState != LocalExecutionState::kRunning ||
        !store_.setState(executionId, LocalExecutionState::kPausing, SkillState::kPausing))
        return tl::make_unexpected(SkillLifecycleError::kInvalidState);
    try {
        return record->skill->hostPause(*record->context);
    } catch (...) {
        store_.setState(executionId, LocalExecutionState::kPausing, SkillState::kFailed);
        return tl::make_unexpected(SkillLifecycleError::kUserCallbackFailed);
    }
}

tl::expected<void, SkillLifecycleError> SkillLifecycleExecutor::resume(const std::string& executionId) {
    const auto record = store_.snapshot(executionId);
    if (!record)
        return tl::make_unexpected(SkillLifecycleError::kNotFound);
    if (record->localState != LocalExecutionState::kPaused ||
        !store_.setState(executionId, LocalExecutionState::kResuming, SkillState::kResuming))
        return tl::make_unexpected(SkillLifecycleError::kInvalidState);
    try {
        record->skill->hostResume(*record->context);
        if (!store_.setState(executionId, LocalExecutionState::kRunning, SkillState::kRunning))
            return tl::make_unexpected(SkillLifecycleError::kInvalidState);
        return {};
    } catch (...) {
        store_.setState(executionId, LocalExecutionState::kResuming, SkillState::kFailed);
        return tl::make_unexpected(SkillLifecycleError::kUserCallbackFailed);
    }
}

tl::expected<std::chrono::duration<int64_t, std::nano>, SkillLifecycleError> SkillLifecycleExecutor::stop(
    const std::string& executionId) {
    const auto record = store_.snapshot(executionId);
    if (!record)
        return tl::make_unexpected(SkillLifecycleError::kNotFound);
    if (record->localState == LocalExecutionState::kStopping)
        return SkillDuration::max(); // Already stopping; never invoke onStop twice.
    if (record->publicState == SkillState::kFailed) {
        // The scheduler may request runtime cleanup after it has already made
        // the failure terminal. Invoke the hook without changing that state.
        try {
            return record->skill->hostStop(*record->context);
        } catch (...) {
            return tl::make_unexpected(SkillLifecycleError::kUserCallbackFailed);
        }
    }
    // Stop is the safety fallback for a pause/resume operation that cannot
    // complete. The Host may still be transitional when that fallback runs.
    if ((record->localState != LocalExecutionState::kStarting && record->localState != LocalExecutionState::kRunning &&
         record->localState != LocalExecutionState::kPaused && record->localState != LocalExecutionState::kPausing &&
         record->localState != LocalExecutionState::kResuming) ||
        !store_.setState(executionId, LocalExecutionState::kStopping, SkillState::kStopping))
        return tl::make_unexpected(SkillLifecycleError::kInvalidState);
    try {
        return record->skill->hostStop(*record->context);
    } catch (...) {
        store_.setState(executionId, LocalExecutionState::kTerminal, SkillState::kFailed);
        store_.erase(executionId);
        return tl::make_unexpected(SkillLifecycleError::kUserCallbackFailed);
    }
}

bool SkillLifecycleExecutor::setEStopState(const std::string& executionId, SkillState state) noexcept {
    return store_.setEStopState(executionId, state);
}

bool SkillLifecycleExecutor::eStop(const std::string& executionId, bool pausedOrStopped) noexcept {
    const auto record = store_.snapshot(executionId);
    if (!record || record->localState == LocalExecutionState::kTerminal)
        return false;
    bool callbackSucceeded = true;
    try {
        record->skill->hostEStop(*record->context, pausedOrStopped);
    } catch (...) {
        // Emergency-stop dispatch must continue to the remaining executions.
        // The concrete Skill owns the safe fallback for its own hardware.
        callbackSucceeded = false;
    }
    const auto targetState = pausedOrStopped ? SkillState::kPaused : SkillState::kStopped;
    if (!setEStopState(executionId, targetState) || !callbackSucceeded)
        return false;
    // Stopped EStop executions are already terminal at the scheduler: no
    // subsequent reportStopped handshake will release their local lease.
    // Keep the snapshot alive through the hook; paused executions stay resumable.
    if (!pausedOrStopped)
        store_.erase(executionId);
    return true;
}

} // namespace rosa::behavior::detail
