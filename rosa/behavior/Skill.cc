#include "rosa/behavior/Skill.h"

#include <utility>

namespace rosa::behavior {

void Skill::bindContext(SkillContext& context) noexcept {
    context_.store(&context, ::std::memory_order_release);
}

void Skill::hostStart(SkillContext& context, ::tl::optional<JsonDocument> instruction) {
    bindContext(context);
    onStart(context, ::std::move(instruction));
}

void Skill::hostRestore(SkillContext& context, ::tl::optional<JsonDocument> instruction, JsonDocument checkpoint) {
    bindContext(context);
    onRestore(context, ::std::move(instruction), ::std::move(checkpoint));
}

SkillDuration Skill::hostPause(SkillContext& context) {
    bindContext(context);
    return onPause(context);
}

void Skill::hostResume(SkillContext& context) {
    bindContext(context);
    onResume(context);
}

SkillDuration Skill::hostStop(SkillContext& context) {
    bindContext(context);
    return onStop(context);
}

void Skill::hostEStop(SkillContext& context, bool pausedOrStopped) {
    bindContext(context);
    onEStop(context, pausedOrStopped);
}

SkillContext& Skill::hostExecutionContext() const {
    return executionContext();
}

SkillContext& Skill::executionContext() const {
    auto* context = context_.load(::std::memory_order_acquire);
    if (context == nullptr)
        throw ::std::logic_error("Skill execution context is not bound");
    return *context;
}

} // namespace rosa::behavior
