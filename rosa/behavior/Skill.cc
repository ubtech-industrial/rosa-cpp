#include "rosa/behavior/Skill.h"

#include <stdexcept>
#include <utility>

namespace rosa::behavior {

void Skill::bindContext(SkillContext& context) noexcept {
    context_.store(&context, ::std::memory_order_release);
}

void Skill::hostStart(SkillContext& context, ::tl::optional<JsonDocument> instruction) {
    bindContext(context);
    onStart(context, ::std::move(instruction));
}

SkillResumeReadiness Skill::hostRestore(SkillContext& context, ::tl::optional<JsonDocument> instruction,
                                        JsonDocument checkpoint) {
    bindContext(context);
    return onRestore(context, ::std::move(instruction), ::std::move(checkpoint));
}

void Skill::hostPause(SkillContext& context, SkillPauseBoundary boundary) {
    bindContext(context);
    onPause(context, boundary);
}

void Skill::hostResume(SkillContext& context) {
    bindContext(context);
    onResume(context);
}

void Skill::onPause(SkillContext&, SkillPauseBoundary) {
    throw ::std::logic_error("Skill does not implement pause");
}

void Skill::onStop(SkillContext&, SkillStopMode) {
    throw ::std::logic_error("Skill does not implement stop");
}

::tl::optional<SkillResumeReadiness> Skill::onEStop(SkillContext&, SkillEStopOutcome) {
    return ::tl::nullopt;
}

void Skill::hostStop(SkillContext& context, SkillStopMode mode) {
    bindContext(context);
    onStop(context, mode);
}

::tl::optional<SkillResumeReadiness> Skill::hostEStop(SkillContext& context, SkillEStopOutcome outcome) {
    bindContext(context);
    return onEStop(context, outcome);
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
