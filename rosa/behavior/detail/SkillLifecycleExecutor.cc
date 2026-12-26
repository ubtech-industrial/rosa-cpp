#include "rosa/behavior/detail/SkillLifecycleExecutor.h"

#include <exception>

#include "rosa/behavior/Skill.h"

namespace rosa::behavior::detail {

tl::expected<void, SkillLifecycleFailure> SkillLifecycleExecutor::start(
    const std::string& executionId, ::rosa::behavior::SkillContext& context,
    tl::optional<::rosa::behavior::JsonDocument> instruction) {
    const auto record = store_.snapshot(executionId);
    if (!record)
        return tl::make_unexpected(SkillLifecycleFailure{SkillLifecycleError::kNotFound, "execution not found"});
    try {
        record->skill->hostStart(context, std::move(instruction));
        if (!store_.finishStart(executionId)) {
            const auto after = store_.snapshot(executionId);
            if (!after || after->localState == LocalExecutionState::kPaused ||
                after->localState == LocalExecutionState::kStopping ||
                after->localState == LocalExecutionState::kStopped ||
                after->localState == LocalExecutionState::kTerminal)
                return {};
            return tl::make_unexpected(
                SkillLifecycleFailure{SkillLifecycleError::kInvalidState, "invalid state finishing start"});
        }
        return {};
    } catch (const std::exception& error) {
        store_.setState(executionId, LocalExecutionState::kTerminal, SkillExecutionState::kFailed);
        store_.erase(executionId);
        return tl::make_unexpected(SkillLifecycleFailure{SkillLifecycleError::kUserCallbackFailed, error.what()});
    } catch (...) {
        store_.setState(executionId, LocalExecutionState::kTerminal, SkillExecutionState::kFailed);
        store_.erase(executionId);
        return tl::make_unexpected(
            SkillLifecycleFailure{SkillLifecycleError::kUserCallbackFailed, "onStart threw unknown exception"});
    }
}

tl::expected<SkillResumeReadiness, SkillLifecycleFailure> SkillLifecycleExecutor::restore(
    const std::string& executionId, ::rosa::behavior::SkillContext& context,
    tl::optional<::rosa::behavior::JsonDocument> instruction, ::rosa::behavior::JsonDocument checkpoint) {
    const auto record = store_.snapshot(executionId);
    if (!record)
        return tl::make_unexpected(SkillLifecycleFailure{SkillLifecycleError::kNotFound, "execution not found"});
    try {
        const auto readiness = record->skill->hostRestore(context, std::move(instruction), std::move(checkpoint));
        if (!store_.finishRestore(executionId)) {
            const auto after = store_.snapshot(executionId);
            if (!after || after->localState == LocalExecutionState::kPaused ||
                after->localState == LocalExecutionState::kStopping ||
                after->localState == LocalExecutionState::kStopped ||
                after->localState == LocalExecutionState::kTerminal)
                return readiness;
            return tl::make_unexpected(
                SkillLifecycleFailure{SkillLifecycleError::kInvalidState, "invalid state finishing restore"});
        }
        return readiness;
    } catch (const std::exception& error) {
        store_.setState(executionId, LocalExecutionState::kTerminal, SkillExecutionState::kFailed);
        store_.erase(executionId);
        return tl::make_unexpected(SkillLifecycleFailure{SkillLifecycleError::kUserCallbackFailed, error.what()});
    } catch (...) {
        store_.setState(executionId, LocalExecutionState::kTerminal, SkillExecutionState::kFailed);
        store_.erase(executionId);
        return tl::make_unexpected(
            SkillLifecycleFailure{SkillLifecycleError::kUserCallbackFailed, "onRestore threw unknown exception"});
    }
}

tl::expected<void, SkillLifecycleFailure> SkillLifecycleExecutor::pause(const std::string& executionId,
                                                                        SkillPauseBoundary boundary) {
    const auto record = store_.snapshot(executionId);
    if (!record)
        return tl::make_unexpected(SkillLifecycleFailure{SkillLifecycleError::kNotFound, "execution not found"});
    const bool allowedSource =
        record->localState == LocalExecutionState::kRunning || record->localState == LocalExecutionState::kPausing ||
        (record->localState == LocalExecutionState::kPaused && boundary == SkillPauseBoundary::kWorkUnit);
    if (!allowedSource || !store_.setState(executionId, LocalExecutionState::kPausing, SkillExecutionState::kPausing))
        return tl::make_unexpected(SkillLifecycleFailure{SkillLifecycleError::kInvalidState, "invalid pause state"});
    try {
        record->skill->hostPause(*record->context, boundary);
        return {};
    } catch (const std::exception& error) {
        store_.setState(executionId, LocalExecutionState::kTerminal, SkillExecutionState::kFailed);
        store_.erase(executionId);
        return tl::make_unexpected(SkillLifecycleFailure{SkillLifecycleError::kUserCallbackFailed, error.what()});
    } catch (...) {
        store_.setState(executionId, LocalExecutionState::kTerminal, SkillExecutionState::kFailed);
        store_.erase(executionId);
        return tl::make_unexpected(
            SkillLifecycleFailure{SkillLifecycleError::kUserCallbackFailed, "onPause threw unknown exception"});
    }
}

tl::expected<void, SkillLifecycleFailure> SkillLifecycleExecutor::resume(const std::string& executionId) {
    const auto record = store_.snapshot(executionId);
    if (!record)
        return tl::make_unexpected(SkillLifecycleFailure{SkillLifecycleError::kNotFound, "execution not found"});
    if (record->localState != LocalExecutionState::kPaused ||
        !store_.setState(executionId, LocalExecutionState::kResuming, SkillExecutionState::kResuming))
        return tl::make_unexpected(SkillLifecycleFailure{SkillLifecycleError::kInvalidState, "invalid resume state"});
    try {
        record->skill->hostResume(*record->context);
        if (!store_.setState(executionId, LocalExecutionState::kRunning, SkillExecutionState::kRunning)) {
            // Skill may have synchronously reported a terminal state or been preempted by E-Stop/Stop during onResume.
            const auto after = store_.snapshot(executionId);
            if (!after || after->localState == LocalExecutionState::kPaused ||
                after->localState == LocalExecutionState::kStopping ||
                after->localState == LocalExecutionState::kStopped ||
                after->localState == LocalExecutionState::kTerminal)
                return {};
            return tl::make_unexpected(
                SkillLifecycleFailure{SkillLifecycleError::kInvalidState, "invalid state after onResume"});
        }
        return {};
    } catch (const std::exception& error) {
        store_.setState(executionId, LocalExecutionState::kTerminal, SkillExecutionState::kFailed);
        store_.erase(executionId);
        return tl::make_unexpected(SkillLifecycleFailure{SkillLifecycleError::kUserCallbackFailed, error.what()});
    } catch (...) {
        store_.setState(executionId, LocalExecutionState::kTerminal, SkillExecutionState::kFailed);
        store_.erase(executionId);
        return tl::make_unexpected(
            SkillLifecycleFailure{SkillLifecycleError::kUserCallbackFailed, "onResume threw unknown exception"});
    }
}

tl::expected<void, SkillLifecycleFailure> SkillLifecycleExecutor::stop(const std::string& executionId,
                                                                       SkillStopMode mode) {
    const auto record = store_.snapshot(executionId);
    if (!record)
        return tl::make_unexpected(SkillLifecycleFailure{SkillLifecycleError::kNotFound, "execution not found"});
    if (record->publicState == SkillExecutionState::kFailed) {
        try {
            record->skill->hostStop(*record->context, mode);
            return {};
        } catch (const std::exception& error) {
            return tl::make_unexpected(SkillLifecycleFailure{SkillLifecycleError::kUserCallbackFailed, error.what()});
        } catch (...) {
            return tl::make_unexpected(
                SkillLifecycleFailure{SkillLifecycleError::kUserCallbackFailed, "onStop threw unknown exception"});
        }
    }
    const bool allowedSource =
        record->localState == LocalExecutionState::kStarting || record->localState == LocalExecutionState::kRestoring ||
        record->localState == LocalExecutionState::kRunning || record->localState == LocalExecutionState::kPaused ||
        record->localState == LocalExecutionState::kPausing || record->localState == LocalExecutionState::kResuming ||
        record->localState == LocalExecutionState::kStopping;
    if (!allowedSource || !store_.setState(executionId, LocalExecutionState::kStopping, SkillExecutionState::kStopping))
        return tl::make_unexpected(SkillLifecycleFailure{SkillLifecycleError::kInvalidState, "invalid stop state"});
    try {
        record->skill->hostStop(*record->context, mode);
        return {};
    } catch (const std::exception& error) {
        store_.setState(executionId, LocalExecutionState::kTerminal, SkillExecutionState::kFailed);
        store_.erase(executionId);
        return tl::make_unexpected(SkillLifecycleFailure{SkillLifecycleError::kUserCallbackFailed, error.what()});
    } catch (...) {
        store_.setState(executionId, LocalExecutionState::kTerminal, SkillExecutionState::kFailed);
        store_.erase(executionId);
        return tl::make_unexpected(
            SkillLifecycleFailure{SkillLifecycleError::kUserCallbackFailed, "onStop threw unknown exception"});
    }
}

bool SkillLifecycleExecutor::setEStopState(const std::string& executionId, SkillExecutionState state) noexcept {
    return store_.setEStopState(executionId, state);
}

tl::expected<tl::optional<SkillResumeReadiness>, SkillLifecycleFailure> SkillLifecycleExecutor::eStop(
    const std::string& executionId, SkillEStopOutcome outcome) noexcept {
    const auto record = store_.snapshot(executionId);
    if (!record || record->localState == LocalExecutionState::kTerminal ||
        record->localState == LocalExecutionState::kStopped)
        return tl::make_unexpected(SkillLifecycleFailure{SkillLifecycleError::kNotFound, "execution not active"});
    const auto targetState =
        outcome == SkillEStopOutcome::kPaused ? SkillExecutionState::kPaused : SkillExecutionState::kStopped;
    if (!setEStopState(executionId, targetState))
        return tl::make_unexpected(
            SkillLifecycleFailure{SkillLifecycleError::kInvalidState, "eStop state sync failed"});
    tl::optional<SkillResumeReadiness> readiness;
    try {
        readiness = record->skill->hostEStop(*record->context, outcome);
    } catch (const std::exception& error) {
        if (outcome == SkillEStopOutcome::kStopped)
            store_.erase(executionId);
        else {
            store_.setState(executionId, LocalExecutionState::kTerminal, SkillExecutionState::kFailed);
            store_.erase(executionId);
        }
        return tl::make_unexpected(SkillLifecycleFailure{SkillLifecycleError::kUserCallbackFailed, error.what()});
    } catch (...) {
        if (outcome == SkillEStopOutcome::kStopped)
            store_.erase(executionId);
        else {
            store_.setState(executionId, LocalExecutionState::kTerminal, SkillExecutionState::kFailed);
            store_.erase(executionId);
        }
        return tl::make_unexpected(
            SkillLifecycleFailure{SkillLifecycleError::kUserCallbackFailed, "onEStop threw unknown exception"});
    }
    if (outcome == SkillEStopOutcome::kStopped)
        store_.erase(executionId);
    return readiness;
}

bool SkillLifecycleExecutor::abort(const std::string& executionId) noexcept {
    return store_.erase(executionId);
}

} // namespace rosa::behavior::detail
