#pragma once

#include <memory>
#include <mutex>
#include <string>
#include <tl/expected.hpp>
#include <tl/optional.hpp>
#include <unordered_map>
#include <vector>

#include "rosa/behavior/Skill.h"

namespace rosa::behavior::detail {

enum class LocalExecutionStoreError {
    kAlreadyExists = 0,
    kNotFound = 1,
    kAlreadyTerminal = 2,
    kTerminalAlreadyClaimed = 3,
};

enum class LocalExecutionState {
    kStarting = 0,
    kRunning = 1,
    kPausing = 2,
    kPaused = 3,
    kResuming = 4,
    kStopping = 5,
    kTerminal = 6,
    kStopped = 7,
};

class LocalSkillExecutionStore final {
   public:
    struct Record {
        SkillExecution execution;
        std::shared_ptr<Skill> skill;
        std::shared_ptr<::rosa::behavior::SkillContext> context;
        SkillState publicState{SkillState::kPending};
        std::shared_ptr<void> instanceLease;
        LocalExecutionState localState{LocalExecutionState::kStarting};
        bool startInProgress{true};
        tl::optional<SkillState> pendingTerminalState;
        bool terminalClaimed{false};
        LocalExecutionState claimedFromState{LocalExecutionState::kStarting};
    };

    tl::expected<void, LocalExecutionStoreError> insert(SkillExecution execution, std::shared_ptr<Skill> skill,
                                                        std::shared_ptr<::rosa::behavior::SkillContext> context,
                                                        std::shared_ptr<void> instanceLease);

    tl::optional<Record> snapshot(const std::string& executionId) const;
    tl::optional<std::shared_ptr<Skill>> skill(const std::string& executionId) const;
    tl::optional<std::shared_ptr<::rosa::behavior::SkillContext>> context(const std::string& executionId) const;
    std::vector<std::string> executionIds() const;

    bool setState(const std::string& executionId, LocalExecutionState state, SkillState publicState);
    bool setEStopState(const std::string& executionId, SkillState publicState);
    bool finishRestore(const std::string& executionId);
    bool finishStart(const std::string& executionId);
    tl::expected<void, LocalExecutionStoreError> claimTerminal(const std::string& executionId,
                                                               LocalExecutionState stoppingState,
                                                               bool allowStopping = false);
    bool releaseTerminalClaim(const std::string& executionId);
    tl::expected<void, LocalExecutionStoreError> completeTerminal(const std::string& executionId, SkillState state);
    bool erase(const std::string& executionId);
    void clear();
    std::size_t size() const;

   private:
    mutable std::mutex mutex_;
    std::unordered_map<std::string, Record> records_;
};

} // namespace rosa::behavior::detail
