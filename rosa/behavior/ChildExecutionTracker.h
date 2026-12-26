/** @brief Tracks direct child Skill status through ROSA's public observation API. */
#pragma once

#include <rosa/ErrorHandling.h>
#include <rosa/StateView.h>
#include <rosa/behavior/Skill.h>
#include <rosa/behavior/SkillLifecycle.h>
#include <rosa/remote/TransportError.h>

#include <chrono>
#include <memory>
#include <mutex>
#include <string>
#include <tl/optional.hpp>
#include <unordered_map>

namespace behavior {

struct ChildExecutionSnapshot {
    rosa::behavior::SkillExecutionState state{rosa::behavior::SkillExecutionState::kStarting};
    tl::optional<rosa::behavior::JsonDocument> progress;
    tl::optional<rosa::behavior::JsonDocument> terminalResult;
};

class ChildExecutionTracker final {
   public:
    ChildExecutionTracker() = default;
    ChildExecutionTracker(const ChildExecutionTracker&) = delete;
    ChildExecutionTracker& operator=(const ChildExecutionTracker&) = delete;
    ~ChildExecutionTracker();

    // Remembers the execution context.  Each child is observed lazily by its
    // generated SkillContext::observeChildStatus handle.
    bool observe(rosa::behavior::SkillContext& context);
    tl::optional<ChildExecutionSnapshot> snapshot(const std::string& executionId) const;
    bool waitForTerminal(const std::string& executionId, rosa::behavior::SkillDuration timeout,
                         ChildExecutionSnapshot* result) const;
    void cancel();

   private:
    using ChildView =
        rosa::StateView<rosa::behavior::SkillExecutionStatus,
                        rosa::ErrorSet<rosa::behavior::SkillExecutionError, rosa::remote::TransportError>>;

    struct Observation;
    std::shared_ptr<Observation> observationFor(const std::string& executionId) const;

    mutable std::mutex mutex_;
    mutable std::unordered_map<std::string, std::shared_ptr<Observation>> observations_;
    std::size_t generation_{0};
    rosa::behavior::SkillContext* context_{nullptr};
};

} // namespace behavior
