/**
 * @file SkillNode.h
 * @brief Palletizing behavior-tree node backed by ROSA's public SkillContext.
 */

#pragma once

#include <behaviortree_cpp/action_node.h>
#include <rosa/Subscription.h>
#include <rosa/behavior/Skill.h>
#include <rosa/behavior/SkillTypes.h>

#include <functional>
#include <memory>
#include <mutex>
#include <string>

namespace BT {
class Tree;
}

namespace behavior {

class SkillNode final : public BT::StatefulActionNode {
   public:
    using InstructionBuilder = std::function<tl::expected<rosa::behavior::JsonDocument, std::string>(const SkillNode&)>;
    using ContextProvider = std::function<rosa::behavior::SkillContext*()>;
    using UpdateHandler = std::function<void(const SkillNode&, const rosa::behavior::SkillExecutionStatus&)>;

    SkillNode(const std::string& name, const BT::NodeConfig& config, InstructionBuilder instructionBuilder,
              ContextProvider contextProvider, UpdateHandler updateHandler);

    static BT::PortsList providedPorts();
    // Explicit policy for a parent that wants its currently paused BT children resumed.
    static void resumePausedChildren(BT::Tree& tree);
    void resumeIfPaused();

    const rosa::behavior::SkillRef& skillRef() const;
    const std::string& instanceName() const;
    const std::string& nodeId() const;
    const std::string& inputMapping() const;
    const std::string& outputMapping() const;
    const tl::optional<rosa::behavior::JsonDocument>& instruction() const;
    tl::optional<std::string> lastError() const;

    void onChildUpdate(const rosa::behavior::SkillExecutionStatus& update) const;
    void setUpdateError(std::string error) const;

   private:
    BT::NodeStatus onStart() override;
    BT::NodeStatus onRunning() override;
    void onHalted() override;
    BT::NodeStatus nodeStatus() const;
    void clearChild(const std::string& childExecutionId);
    BT::NodeStatus startChildExecution();

    rosa::behavior::SkillRef skillRef_;
    std::string nodeId_;
    tl::optional<std::string> versionError_;
    std::string inputMapping_;
    std::string outputMapping_;
    InstructionBuilder instructionBuilder_;
    ContextProvider contextProvider_;
    UpdateHandler updateHandler_;
    tl::optional<rosa::behavior::JsonDocument> instruction_;
    rosa::Subscription subscription_;
    mutable std::mutex mutex_;
    rosa::behavior::SkillContext* context_{nullptr};
    std::string childExecutionId_;
    mutable rosa::behavior::SkillExecutionState childStatus_{rosa::behavior::SkillExecutionState::kStarting};
    bool childStarted_{false};
    bool childStartDeferred_{false};
    bool halting_{false};
    mutable tl::optional<std::string> lastError_;
};

} // namespace behavior
