/** @brief JSON failure helpers shared by Behavior-hosted Skills. */
#pragma once

#include <rosa/behavior/SkillTypes.h>

#include <cstdint>
#include <nlohmann/json.hpp>
#include <string>

namespace behavior::skill_result {

inline rosa::behavior::JsonDocument standardFailure(std::int32_t code, std::string message) {
    return nlohmann::json{{"kind", "standard"}, {"code", code}, {"message", std::move(message)}}.dump();
}

inline rosa::behavior::JsonDocument declaredFailure(rosa::behavior::JsonDocument result) {
    const auto document = nlohmann::json::parse(result, nullptr, false);
    if (document.is_discarded())
        return result;
    return nlohmann::json{{"kind", "declared"}, {"result", document}}.dump();
}

} // namespace behavior::skill_result
