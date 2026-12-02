#pragma once

#include "rosa/behavior/SkillLifecycle.h"

namespace rosa::behavior::detail {

/** @brief Validate and apply one Skill lifecycle state transition. */
inline bool transitionSkillState(SkillState& current, SkillState target) noexcept {
    bool allowed = false;
    switch (current) {
    case SkillState::kPending:
        allowed = target == SkillState::kPaused || target == SkillState::kRunning || target == SkillState::kStopping ||
                  target == SkillState::kFailed;
        break;
    case SkillState::kRunning:
        allowed = target == SkillState::kPausing || target == SkillState::kStopping ||
                  target == SkillState::kSucceeded || target == SkillState::kFailed;
        break;
    case SkillState::kPausing:
        allowed = target == SkillState::kPaused || target == SkillState::kStopping || target == SkillState::kFailed;
        break;
    case SkillState::kPaused:
        allowed = target == SkillState::kResuming || target == SkillState::kStopping || target == SkillState::kFailed;
        break;
    case SkillState::kResuming:
        allowed = target == SkillState::kRunning || target == SkillState::kStopping || target == SkillState::kFailed;
        break;
    case SkillState::kStopping:
        // A graceful stop may wait for the current action to finish naturally;
        // that path can report Succeeded instead of Stopped.
        allowed = target == SkillState::kSucceeded || target == SkillState::kStopped || target == SkillState::kFailed;
        break;
    case SkillState::kSucceeded:
    case SkillState::kFailed:
    case SkillState::kStopped:
        break;
    }
    if (!allowed)
        return false;
    current = target;
    return true;
}

} // namespace rosa::behavior::detail
