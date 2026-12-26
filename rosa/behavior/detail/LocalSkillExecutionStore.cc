#include "rosa/behavior/detail/LocalSkillExecutionStore.h"

#include "rosa/behavior/Skill.h"
#include "rosa/behavior/detail/SkillStateTransition.h"

namespace rosa::behavior::detail {

tl::expected<void, LocalExecutionStoreError> LocalSkillExecutionStore::insert(
    SkillExecution execution, std::shared_ptr<Skill> skill, std::shared_ptr<::rosa::behavior::SkillContext> context,
    std::shared_ptr<void> instanceLease, bool restoring) {
    std::lock_guard<std::mutex> lock(mutex_);
    const auto executionId = execution.executionId;
    const auto initialPublic = restoring ? SkillExecutionState::kRestoring : SkillExecutionState::kStarting;
    const auto initialLocal = restoring ? LocalExecutionState::kRestoring : LocalExecutionState::kStarting;
    const auto [it, inserted] = records_.emplace(
        executionId, Record{std::move(execution), std::move(skill), std::move(context), initialPublic,
                            std::move(instanceLease), initialLocal, true, tl::nullopt, false, initialLocal});
    if (!inserted)
        return tl::make_unexpected(LocalExecutionStoreError::kAlreadyExists);
    return {};
}

tl::optional<LocalSkillExecutionStore::Record> LocalSkillExecutionStore::snapshot(
    const std::string& executionId) const {
    std::lock_guard<std::mutex> lock(mutex_);
    const auto it = records_.find(executionId);
    return it == records_.end() ? tl::nullopt : tl::optional<Record>{it->second};
}

tl::optional<std::shared_ptr<Skill>> LocalSkillExecutionStore::skill(const std::string& executionId) const {
    std::lock_guard<std::mutex> lock(mutex_);
    const auto it = records_.find(executionId);
    return it == records_.end() ? tl::nullopt : tl::optional<std::shared_ptr<Skill>>{it->second.skill};
}

tl::optional<std::shared_ptr<::rosa::behavior::SkillContext>> LocalSkillExecutionStore::context(
    const std::string& executionId) const {
    std::lock_guard<std::mutex> lock(mutex_);
    const auto it = records_.find(executionId);
    return it == records_.end() ? tl::nullopt
                                : tl::optional<std::shared_ptr<::rosa::behavior::SkillContext>>{it->second.context};
}

std::vector<std::string> LocalSkillExecutionStore::executionIds() const {
    std::lock_guard<std::mutex> lock(mutex_);
    std::vector<std::string> result;
    result.reserve(records_.size());
    for (const auto& entry : records_)
        result.push_back(entry.first);
    return result;
}

bool LocalSkillExecutionStore::setState(const std::string& executionId, LocalExecutionState state,
                                        SkillExecutionState publicState) {
    std::lock_guard<std::mutex> lock(mutex_);
    const auto it = records_.find(executionId);
    if (it == records_.end() || it->second.terminalClaimed) {
        return false;
    }
    if (!transitionSkillState(it->second.publicState, publicState))
        return false;
    it->second.localState = state;
    return true;
}

bool LocalSkillExecutionStore::setEStopState(const std::string& executionId, SkillExecutionState publicState) {
    if (publicState != SkillExecutionState::kPaused && publicState != SkillExecutionState::kStopped)
        return false;
    std::lock_guard<std::mutex> lock(mutex_);
    const auto it = records_.find(executionId);
    if (it == records_.end() || it->second.terminalClaimed)
        return false;
    const auto targetLocalState =
        publicState == SkillExecutionState::kPaused ? LocalExecutionState::kPaused : LocalExecutionState::kStopped;
    if (it->second.localState == targetLocalState && it->second.publicState == publicState)
        return true;
    if (it->second.localState == LocalExecutionState::kTerminal ||
        it->second.localState == LocalExecutionState::kStopped)
        return false;
    it->second.publicState = publicState;
    it->second.localState = targetLocalState;
    it->second.startInProgress = false;
    return true;
}

bool LocalSkillExecutionStore::finishRestore(const std::string& executionId) {
    std::lock_guard<std::mutex> lock(mutex_);
    const auto it = records_.find(executionId);
    if (it == records_.end() || !it->second.execution.checkpoint)
        return false;
    it->second.startInProgress = false;
    if (it->second.pendingTerminalState) {
        if (!transitionSkillState(it->second.publicState, *it->second.pendingTerminalState))
            return false;
        it->second.localState = LocalExecutionState::kTerminal;
        records_.erase(it);
        return true;
    }
    if (it->second.terminalClaimed || !transitionSkillState(it->second.publicState, SkillExecutionState::kPaused))
        return false;
    it->second.localState = LocalExecutionState::kPaused;
    return true;
}

bool LocalSkillExecutionStore::finishStart(const std::string& executionId) {
    std::lock_guard<std::mutex> lock(mutex_);
    const auto it = records_.find(executionId);
    if (it == records_.end() || !it->second.startInProgress)
        return false;
    it->second.startInProgress = false;
    if (it->second.pendingTerminalState) {
        if (!transitionSkillState(it->second.publicState, *it->second.pendingTerminalState))
            return false;
        it->second.localState = LocalExecutionState::kTerminal;
        records_.erase(it);
        return true;
    }
    if (!transitionSkillState(it->second.publicState, SkillExecutionState::kRunning))
        return false;
    it->second.localState = LocalExecutionState::kRunning;
    return true;
}

tl::expected<void, LocalExecutionStoreError> LocalSkillExecutionStore::claimTerminal(const std::string& executionId,
                                                                                     LocalExecutionState stoppingState,
                                                                                     bool allowStopping) {
    std::lock_guard<std::mutex> lock(mutex_);
    const auto it = records_.find(executionId);
    if (it == records_.end())
        return tl::make_unexpected(LocalExecutionStoreError::kNotFound);
    if (it->second.terminalClaimed || it->second.localState == LocalExecutionState::kTerminal ||
        it->second.localState == LocalExecutionState::kStopped ||
        (it->second.localState == LocalExecutionState::kStopping && !allowStopping))
        return tl::make_unexpected(LocalExecutionStoreError::kAlreadyTerminal);
    it->second.claimedFromState = it->second.localState;
    it->second.terminalClaimed = true;
    it->second.localState = stoppingState;
    return {};
}

bool LocalSkillExecutionStore::releaseTerminalClaim(const std::string& executionId) {
    std::lock_guard<std::mutex> lock(mutex_);
    const auto it = records_.find(executionId);
    if (it == records_.end() || !it->second.terminalClaimed || it->second.localState == LocalExecutionState::kTerminal)
        return false;
    it->second.terminalClaimed = false;
    it->second.localState = it->second.claimedFromState;
    return true;
}

tl::expected<void, LocalExecutionStoreError> LocalSkillExecutionStore::completeTerminal(const std::string& executionId,
                                                                                        SkillExecutionState state) {
    std::lock_guard<std::mutex> lock(mutex_);
    const auto it = records_.find(executionId);
    if (it == records_.end())
        return tl::make_unexpected(LocalExecutionStoreError::kNotFound);
    if (!it->second.terminalClaimed)
        return tl::make_unexpected(LocalExecutionStoreError::kTerminalAlreadyClaimed);
    if (it->second.startInProgress) {
        it->second.pendingTerminalState = state;
        return {};
    }
    if (!transitionSkillState(it->second.publicState, state))
        return tl::make_unexpected(LocalExecutionStoreError::kAlreadyTerminal);
    it->second.localState = LocalExecutionState::kTerminal;
    records_.erase(it);
    return {};
}

bool LocalSkillExecutionStore::erase(const std::string& executionId) {
    std::lock_guard<std::mutex> lock(mutex_);
    return records_.erase(executionId) != 0;
}

void LocalSkillExecutionStore::clear() {
    std::lock_guard<std::mutex> lock(mutex_);
    records_.clear();
}

std::size_t LocalSkillExecutionStore::size() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return records_.size();
}

} // namespace rosa::behavior::detail
