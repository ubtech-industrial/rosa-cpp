#pragma once

#include "rosa/behavior/SkillLifecycle.h"

namespace rosa::behavior::detail {

/** @brief Validate and apply one Skill lifecycle state transition. */
inline bool transitionSkillState(SkillExecutionState& current, SkillExecutionState target) noexcept {
    bool allowed = false;
    switch (current) {
    case SkillExecutionState::kStarting:
        allowed = target == SkillExecutionState::kRunning || target == SkillExecutionState::kPaused ||
                  target == SkillExecutionState::kStopping || target == SkillExecutionState::kSucceeded ||
                  target == SkillExecutionState::kFailed || target == SkillExecutionState::kStopped;
        break;
    case SkillExecutionState::kRestoring:
        allowed = target == SkillExecutionState::kPaused || target == SkillExecutionState::kStopping ||
                  target == SkillExecutionState::kFailed || target == SkillExecutionState::kStopped;
        break;
    case SkillExecutionState::kRunning:
        allowed = target == SkillExecutionState::kPausing || target == SkillExecutionState::kPaused ||
                  target == SkillExecutionState::kStopping || target == SkillExecutionState::kSucceeded ||
                  target == SkillExecutionState::kFailed || target == SkillExecutionState::kStopped;
        break;
    case SkillExecutionState::kPausing:
        allowed = target == SkillExecutionState::kPausing || target == SkillExecutionState::kPaused ||
                  target == SkillExecutionState::kStopping || target == SkillExecutionState::kSucceeded ||
                  target == SkillExecutionState::kFailed || target == SkillExecutionState::kStopped;
        break;
    case SkillExecutionState::kPaused:
        allowed = target == SkillExecutionState::kPausing || target == SkillExecutionState::kPaused ||
                  target == SkillExecutionState::kResuming || target == SkillExecutionState::kStopping ||
                  target == SkillExecutionState::kFailed || target == SkillExecutionState::kStopped;
        break;
    case SkillExecutionState::kResuming:
        allowed = target == SkillExecutionState::kRunning || target == SkillExecutionState::kPaused ||
                  target == SkillExecutionState::kStopping || target == SkillExecutionState::kSucceeded ||
                  target == SkillExecutionState::kFailed || target == SkillExecutionState::kStopped;
        break;
    case SkillExecutionState::kStopping:
        // A graceful stop may escalate to immediate or finish naturally as Succeeded/Failed/Stopped.
        allowed = target == SkillExecutionState::kStopping || target == SkillExecutionState::kSucceeded ||
                  target == SkillExecutionState::kStopped || target == SkillExecutionState::kFailed;
        break;
    case SkillExecutionState::kSucceeded:
    case SkillExecutionState::kFailed:
    case SkillExecutionState::kStopped:
        break;
    }
    if (!allowed)
        return false;
    current = target;
    return true;
}

} // namespace rosa::behavior::detail
