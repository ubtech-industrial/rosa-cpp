// Hand-written runtime Skill bridge.
//
// The domain contracts are generated in SkillTypes.h, SkillContext.h and
// SkillLifecycle.h.  This class is intentionally hand-written because the
// local Skill Host needs host-only entry points that are not part of the
// generated domain contract.
#pragma once

#include <atomic>
#include <chrono>
#include <memory>
#include <stdexcept>
#include <tl/optional.hpp>
#include <utility>

#include "rosa/ErrorHandling.h"
#include "rosa/behavior/SkillContext.h"
#include "rosa/behavior/SkillLifecycle.h"
#include "rosa/behavior/SkillTypes.h"

namespace rosa::behavior {

// Temporary source-compatibility name for the local Host implementation.  New
// Skill code should use SkillContext directly.
using SkillExecutionContext = SkillContext;
using SkillExecutionReportingError = SkillReportingError;
using SkillDuration = ::std::chrono::nanoseconds;

class Skill {
   protected:
    explicit Skill(std::shared_ptr<const SkillMetadata> metadata) : metadata_(std::move(metadata)) {
        if (!metadata_)
            throw std::invalid_argument("rosa::behavior::Skill metadata is null");
    }

   public:
    Skill(const Skill&) = delete;
    Skill& operator=(const Skill&) = delete;
    Skill(Skill&&) = delete;
    Skill& operator=(Skill&&) = delete;
    virtual ~Skill() = default;

    const SkillMetadata& metadata() const noexcept {
        return *metadata_;
    }

    // Host-only lifecycle entry points.  A Skill implementation receives its
    // execution context through these calls; callers cannot invoke lifecycle
    // hooks directly through the public Skill API.
    void hostStart(SkillContext& context, ::tl::optional<JsonDocument> instruction);
    SkillResumeReadiness hostRestore(SkillContext& context, ::tl::optional<JsonDocument> instruction,
                                     JsonDocument checkpoint);
    void hostPause(SkillContext& context, SkillPauseBoundary boundary);
    void hostResume(SkillContext& context);
    void hostStop(SkillContext& context, SkillStopMode mode);
    ::tl::optional<SkillResumeReadiness> hostEStop(SkillContext& context, SkillEStopOutcome outcome);

    SkillContext& hostExecutionContext() const;

   protected:
    // Start, restore and resume have default implementations.  A concrete Skill
    // only needs to override them when it has work specific to that phase.
    virtual void onStart(SkillContext& /* context */, ::tl::optional<JsonDocument> /* instruction */) {
    }
    virtual SkillResumeReadiness onRestore(SkillContext& /* context */, ::tl::optional<JsonDocument> /* instruction */,
                                           JsonDocument /* checkpoint */) {
        return SkillResumeReadiness::kReady;
    }
    virtual void onResume(SkillContext& /* context */) {
    }

    // A Skill may override lifecycle hooks when it has phase-specific work.
    // The default pause/stop hooks fail fast rather than falsely acknowledging
    // completion; the Host turns uncaught callback exceptions into a failure.
    virtual void onPause(SkillContext& context, SkillPauseBoundary boundary);
    virtual void onStop(SkillContext& context, SkillStopMode mode);
    // Returning none preserves the fail-safe intervention requirement when an
    // emergency stop leaves the execution paused.
    virtual ::tl::optional<SkillResumeReadiness> onEStop(SkillContext& context, SkillEStopOutcome outcome);

    virtual SkillContext& executionContext() const;

   private:
    void bindContext(SkillContext& context) noexcept;

    mutable ::std::atomic<SkillContext*> context_{nullptr};
    const std::shared_ptr<const SkillMetadata> metadata_;
};

} // namespace rosa::behavior

namespace rosa {
namespace detail {

template <typename... Reasons>
struct ErrorOf {
    using type = ErrorInfo<ErrorSet<Reasons...>>;
};

template <typename Reason>
struct ErrorOf<Reason> {
    using type = ErrorInfo<Reason>;
};

} // namespace detail

// Compatibility for hand-written host code that still spells the unified
// typed failure value as Error.
template <typename... Reasons>
using Error = typename detail::ErrorOf<Reasons...>::type;

} // namespace rosa
