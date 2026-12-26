/** @brief Convenience aliases and platform access over ROSA public Skill APIs. */
#pragma once

#include <rosa/behavior/Skill.h>
#include <rosa/behavior/SkillTypes.h>
#include <rosa/context/AppContext.h>

#include <cstdint>
#include <string>
#include <tl/expected.hpp>
#include <tl/optional.hpp>

namespace behavior {

using SkillContext = rosa::behavior::SkillContext;
using SkillExecutionContext = rosa::behavior::SkillContext;
using SkillMetadata = rosa::behavior::SkillMetadata;
using SkillRef = rosa::behavior::SkillRef;
using SkillExecution = rosa::behavior::SkillExecution;
using SkillExecutionId = std::string;
using SkillState = rosa::behavior::SkillExecutionState;
using SkillExecutionState = rosa::behavior::SkillExecutionState;
using SkillExecutionStatus = rosa::behavior::SkillExecutionStatus;
using SkillVersion = std::uint32_t;
using JsonDocument = rosa::behavior::JsonDocument;
using Duration = rosa::behavior::SkillDuration;

template <typename T>
using Option = tl::optional<T>;
template <typename T, typename E>
using Result = tl::expected<T, E>;
template <typename T>
using Promise = async::task<T>;

inline bool isTerminal(SkillState state) {
    return state == SkillState::kSucceeded || state == SkillState::kFailed || state == SkillState::kStopped;
}

} // namespace behavior
