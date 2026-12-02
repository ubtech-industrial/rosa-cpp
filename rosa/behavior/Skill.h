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
using SkillDuration = ::std::chrono::duration<int64_t, ::std::nano>;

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
    void hostRestore(SkillContext& context, ::tl::optional<JsonDocument> instruction, JsonDocument checkpoint);
    SkillDuration hostPause(SkillContext& context);
    void hostResume(SkillContext& context);
    SkillDuration hostStop(SkillContext& context);
    void hostEStop(SkillContext& context, bool pausedOrStopped);

    SkillContext& hostExecutionContext() const;

   protected:
    // Start and resume are intentionally no-op defaults.  A concrete Skill
    // only needs to override them when it has work specific to that phase.
    virtual void onStart(SkillContext& /* context */, ::tl::optional<JsonDocument> /* instruction */) {
    }
    virtual void onRestore(SkillContext& /* context */, ::tl::optional<JsonDocument> /* instruction */,
                           JsonDocument /* checkpoint */) {
    }
    virtual void onResume(SkillContext& /* context */) {
    }

    // Pause, stop and emergency stop are safety decisions owned by the
    // concrete Skill and therefore must be implemented explicitly.
    virtual SkillDuration onPause(SkillContext& context) = 0;
    virtual SkillDuration onStop(SkillContext& context) = 0;
    virtual void onEStop(SkillContext& context, bool pausedOrStopped) = 0;

    virtual SkillContext& executionContext() const;

   private:
    void bindContext(SkillContext& context) noexcept;

    mutable ::std::atomic<SkillContext*> context_{nullptr};
    const std::shared_ptr<const SkillMetadata> metadata_;
};

} // namespace rosa::behavior

namespace rosa {

// Compatibility for hand-written host code that still spells the unified
// typed failure value as Error.  Both names instantiate Failure.
template <typename... Reasons>
using Error = Failure<Reasons...>;

} // namespace rosa
