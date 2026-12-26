/** @brief Starts and observes a child Skill through ROSA's public context API. */

#include "rosa/behavior/SkillNode.h"

#include <behaviortree_cpp/bt_factory.h>

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstdint>
#include <iostream>
#include <limits>
#include <nlohmann/json.hpp>
#include <stdexcept>
#include <tl/expected.hpp>
#include <tl/optional.hpp>
#include <utility>
#include <vector>

#include "rosa/behavior/SkillSupport.h"

namespace behavior {
namespace {

std::string attribute(const BT::NodeConfig& config, const char* name) {
    const auto port = config.input_ports.find(name);
    if (port != config.input_ports.end())
        return port->second;
    const auto output = config.output_ports.find(name);
    if (output != config.output_ports.end())
        return output->second;
    const auto item = config.other_attributes.find(name);
    return item == config.other_attributes.end() ? std::string{} : item->second;
}

rosa::behavior::SkillRef resolveLegacySkillRef(const rosa::behavior::SkillRef& skillRef) {
    constexpr char kAtomicPackage[] = "com.ubtrobot.atomic";
    struct Mapping {
        const char* packageId;
        const char* skillId;
        const char* atomicSkillId;
    };
    static constexpr Mapping kMappings[] = {
        {"com.ubtrobot.navigation", "go-to", "Navigation"},
        {"com.ubtrobot.motion", "play-motion", "Motion"},
        {"com.ubtrobot.motion", "servo-lift", "Lift"},
        {"com.ubtrobot.vision", "scan-box", "Vision"},
    };
    for (const auto& mapping : kMappings) {
        if (skillRef.packageId == mapping.packageId && skillRef.skillId == mapping.skillId)
            return rosa::behavior::SkillRef{kAtomicPackage, mapping.atomicSkillId, skillRef.version};
    }
    return skillRef;
}

tl::expected<std::uint32_t, std::string> version(const BT::NodeConfig& config) {
    const auto value = [&config](const char* name) -> const std::string* {
        const auto port = config.input_ports.find(name);
        if (port != config.input_ports.end())
            return &port->second;
        const auto attributeValue = config.other_attributes.find(name);
        return attributeValue == config.other_attributes.end() ? nullptr : &attributeValue->second;
    };
    const auto* skillVersion = value("skillVersion");
    const auto* legacyVersion = value("version");
    if (skillVersion && legacyVersion && *skillVersion != *legacyVersion)
        return tl::make_unexpected(std::string{"skillVersion conflicts with version"});
    const auto* selected = skillVersion ? skillVersion : legacyVersion;
    if (!selected)
        return std::uint32_t{1};
    const auto& raw = *selected;
    if (raw.empty())
        return std::uint32_t{1};
    if (!std::all_of(raw.begin(), raw.end(), [](unsigned char character) { return std::isdigit(character) != 0; })) {
        return tl::make_unexpected(std::string{"version must be an unsigned integer"});
    }
    try {
        std::size_t consumed = 0;
        const auto parsed = std::stoull(raw, &consumed, 10);
        if (consumed != raw.size() || parsed == 0 || parsed > std::numeric_limits<std::uint32_t>::max())
            return tl::make_unexpected(std::string{"version is out of range"});
        return static_cast<std::uint32_t>(parsed);
    } catch (...) {
        return tl::make_unexpected(std::string{"version is out of range"});
    }
}

bool resolve(nlohmann::json& value, const BT::Blackboard::Ptr& blackboard) {
    if (value.is_string()) {
        const auto text = value.get<std::string>();
        if (text.size() < 3 || text.front() != '{' || text.back() != '}')
            return true;
        if (!blackboard)
            return false;
        const auto reference = text.substr(1, text.size() - 2);
        const auto pathSeparator = reference.find('/');
        const auto key = reference.substr(0, pathSeparator);
        if (key.empty())
            return false;

        std::vector<std::string> path;
        if (pathSeparator != std::string::npos) {
            std::size_t begin = pathSeparator + 1;
            while (begin <= reference.size()) {
                const auto end = reference.find('/', begin);
                const auto field = reference.substr(begin, end == std::string::npos ? std::string::npos : end - begin);
                if (field.empty())
                    return false;
                path.push_back(field);
                if (end == std::string::npos)
                    break;
                begin = end + 1;
            }
        }

        nlohmann::json resolved;
        bool found = false;
        try {
            found = blackboard->get(key, resolved);
        } catch (const std::exception&) {
            try {
                std::string raw;
                found = blackboard->get(key, raw);
                if (found) {
                    auto parsed = nlohmann::json::parse(raw, nullptr, false);
                    resolved = parsed.is_discarded() ? nlohmann::json(raw) : std::move(parsed);
                }
            } catch (const std::exception&) {
                return false;
            }
        }
        if (!found)
            return false;
        for (const auto& field : path) {
            if (!resolved.is_object())
                return false;
            const auto child = resolved.find(field);
            if (child == resolved.end())
                return false;
            resolved = *child;
        }
        value = std::move(resolved);
        return true;
    }
    if (value.is_array()) {
        for (auto& item : value) {
            if (!resolve(item, blackboard))
                return false;
        }
    } else if (value.is_object()) {
        for (auto& item : value.items()) {
            if (!resolve(item.value(), blackboard))
                return false;
        }
    }
    return true;
}

} // namespace

SkillNode::SkillNode(const std::string& name, const BT::NodeConfig& config, InstructionBuilder instructionBuilder,
                     ContextProvider contextProvider, UpdateHandler updateHandler)
    : BT::StatefulActionNode(name, config),
      instructionBuilder_(std::move(instructionBuilder)),
      contextProvider_(std::move(contextProvider)),
      updateHandler_(std::move(updateHandler)) {
    skillRef_.packageId = attribute(config, "package_id");
    skillRef_.skillId = attribute(config, "skill_id");
    nodeId_ = attribute(config, "node_id");
    const auto parsedVersion = version(config);
    if (parsedVersion)
        skillRef_.version = parsedVersion.value();
    else
        versionError_ = parsedVersion.error();
    inputMapping_ = attribute(config, "input");
    outputMapping_ = attribute(config, "output");
}

BT::PortsList SkillNode::providedPorts() {
    return {BT::InputPort<std::string>("package_id"),     BT::InputPort<std::string>("skill_id"),
            BT::InputPort<std::string>("skillVersion"),   BT::InputPort<std::string>("version"),
            BT::InputPort<std::string>("node_id"),        BT::InputPort<std::string>("input"),
            BT::OutputPort<BT::AnyTypeAllowed>("output"), BT::OutputPort<std::string>("failure_output")};
}

const rosa::behavior::SkillRef& SkillNode::skillRef() const {
    return skillRef_;
}
const std::string& SkillNode::instanceName() const {
    return name();
}
const std::string& SkillNode::nodeId() const {
    return nodeId_;
}
const std::string& SkillNode::inputMapping() const {
    return inputMapping_;
}
const std::string& SkillNode::outputMapping() const {
    return outputMapping_;
}
const tl::optional<JsonDocument>& SkillNode::instruction() const {
    return instruction_;
}

tl::optional<std::string> SkillNode::lastError() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return lastError_;
}

BT::NodeStatus SkillNode::onStart() {
    if (versionError_) {
        setUpdateError(*versionError_);
        return BT::NodeStatus::FAILURE;
    }
    if (!contextProvider_) {
        setUpdateError("execution context provider is unavailable");
        return BT::NodeStatus::FAILURE;
    }
    auto* context = contextProvider_();
    if (!context) {
        setUpdateError("execution context is unavailable");
        return BT::NodeStatus::FAILURE;
    }
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (halting_)
            return BT::NodeStatus::FAILURE;
        lastError_ = tl::nullopt;
        childStarted_ = false;
        childStartDeferred_ = false;
        childStatus_ = rosa::behavior::SkillExecutionState::kStarting;
        context_ = context;
    }

    JsonDocument instruction;
    if (instructionBuilder_) {
        auto built = instructionBuilder_(*this);
        if (!built) {
            setUpdateError(built.error());
            return BT::NodeStatus::FAILURE;
        }
        instruction = std::move(built.value());
    } else if (!inputMapping_.empty()) {
        auto parsed = nlohmann::json::parse(inputMapping_, nullptr, false);
        if (parsed.is_discarded())
            parsed = nlohmann::json(inputMapping_);
        if (!resolve(parsed, config().blackboard)) {
            setUpdateError("invalid or unresolved child instruction");
            return BT::NodeStatus::FAILURE;
        }
        instruction = parsed.dump();
    }

    if (skillRef_.skillId == "CheckpointDecision" && !nodeId_.empty()) {
        auto parsed =
            instruction.empty() ? nlohmann::json::object() : nlohmann::json::parse(instruction, nullptr, false);
        if (parsed.is_discarded() || !parsed.is_object()) {
            setUpdateError("CheckpointDecision instruction must be a JSON object");
            return BT::NodeStatus::FAILURE;
        }
        parsed["__nodeId"] = nodeId_;
        instruction = parsed.dump();
    }
    {
        std::lock_guard<std::mutex> lock(mutex_);
        instruction_ =
            instruction.empty() ? tl::optional<JsonDocument>{tl::nullopt} : tl::optional<JsonDocument>{instruction};
    }

    return startChildExecution();
}

BT::NodeStatus SkillNode::startChildExecution() {
    SkillContext* context = nullptr;
    tl::optional<JsonDocument> instruction;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (halting_ || !context_)
            return BT::NodeStatus::FAILURE;
        context = context_;
        instruction = instruction_;
    }

    const auto resolvedSkillRef = resolveLegacySkillRef(skillRef_);
    std::cerr << "[skill-node] starting " << resolvedSkillRef.packageId << '/' << resolvedSkillRef.skillId
              << " instruction=" << (instruction ? *instruction : std::string{"<none>"}) << '\n';
    const auto child = context->startChild(resolvedSkillRef, std::move(instruction)).get();
    if (!child) {
        // A composite parent can enter Pausing/Stopping while its BT worker is
        // finishing the current tick. Do not turn the scheduler's start gate
        // into a BT failure; keep this node pending until the parent resumes.
        const auto invalidState = child.error().getIf<rosa::behavior::SkillExecutionError>();
        if (invalidState && *invalidState == rosa::behavior::SkillExecutionError::kInvalidState) {
            std::lock_guard<std::mutex> lock(mutex_);
            if (!halting_) {
                childStartDeferred_ = true;
                return BT::NodeStatus::RUNNING;
            }
        }
        rosa::Subscription activeSubscription;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            activeSubscription = std::move(subscription_);
            context_ = nullptr;
            instruction_ = tl::nullopt;
        }
        activeSubscription.unsubscribe();
        setUpdateError("child Skill start was rejected");
        return BT::NodeStatus::FAILURE;
    }

    bool haltStartedChild = false;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (halting_) {
            haltStartedChild = true;
        } else {
            childExecutionId_ = child->executionId;
            childStatus_ = rosa::behavior::SkillExecutionState::kRunning;
            childStarted_ = true;
            childStartDeferred_ = false;
        }
    }
    if (haltStartedChild) {
        static_cast<void>(context->stopChild(child->executionId, rosa::behavior::SkillStopMode::kImmediate).get());
        return BT::NodeStatus::FAILURE;
    }

    auto statusView = context->observeChildStatus(child->executionId);
    const auto receive = [this](const auto& snapshot) {
        if (snapshot.isCurrent())
            onChildUpdate(snapshot.current());
        else if (snapshot.isStale() && isTerminal(snapshot.stale().lastValue().state))
            onChildUpdate(snapshot.stale().lastValue());
        else if (snapshot.isStale())
            setUpdateError("child status is stale: " + snapshot.stale().fault().message());
        else
            setUpdateError("child status is unavailable: " + snapshot.faulted().fault().message());
    };
    // Closed StateViews retain their final snapshot but do not replay it to new subscribers.
    if (const auto snapshot = statusView.snapshot())
        receive(*snapshot);
    auto subscription = statusView.subscribe(receive, [this, statusView, receive] {
        if (const auto snapshot = statusView.snapshot())
            receive(*snapshot);
        std::lock_guard<std::mutex> lock(mutex_);
        if (childStarted_ && !isTerminal(childStatus_))
            lastError_ = "child observation closed before terminal state";
    });
    {
        std::lock_guard<std::mutex> lock(mutex_);
        subscription_ = std::move(subscription);
    }
    rosa::behavior::SkillExecutionState state = rosa::behavior::SkillExecutionState::kRunning;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        state = childStatus_;
    }
    if (!isTerminal(state) && updateHandler_) {
        rosa::behavior::SkillExecutionStatus initial;
        initial.executionId = child->executionId;
        initial.skillRef = resolvedSkillRef;
        initial.state = state;
        updateHandler_(*this, initial);
    }
    const auto result = nodeStatus();
    if (result == BT::NodeStatus::FAILURE && lastError())
        onHalted();
    return result;
}

BT::NodeStatus SkillNode::onRunning() {
    bool startDeferred = false;
    bool childStarted = false;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        startDeferred = childStartDeferred_;
        childStarted = childStarted_;
    }
    if (startDeferred)
        return BT::NodeStatus::RUNNING;
    if (!childStarted)
        return startChildExecution();

    const auto result = nodeStatus();
    if (result == BT::NodeStatus::FAILURE && lastError())
        onHalted();
    return result;
}

void SkillNode::resumePausedChildren(BT::Tree& tree) {
    tree.applyVisitor([](BT::TreeNode* node) {
        if (auto* child = dynamic_cast<SkillNode*>(node))
            child->resumeIfPaused();
    });
}

void SkillNode::resumeIfPaused() {
    SkillContext* context = nullptr;
    std::string id;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (childStartDeferred_) {
            childStartDeferred_ = false;
            return;
        }
        if (!childStarted_ || childStatus_ != rosa::behavior::SkillExecutionState::kPaused)
            return;
        context = context_;
        id = childExecutionId_;
    }
    if (!context || !context->resumeChild(id).get())
        throw std::runtime_error("parent could not resume paused child: " + id);
}

void SkillNode::clearChild(const std::string& childExecutionId) {
    rosa::Subscription subscription;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (childExecutionId_ != childExecutionId)
            return;
        subscription = std::move(subscription_);
        context_ = nullptr;
        childExecutionId_.clear();
        childStatus_ = rosa::behavior::SkillExecutionState::kStarting;
        childStarted_ = false;
        childStartDeferred_ = false;
        instruction_ = tl::nullopt;
    }
    subscription.unsubscribe();
}

void SkillNode::onHalted() {
    SkillContext* context = nullptr;
    std::string childExecutionId;
    bool shouldStop = false;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        halting_ = true;
        context = context_;
        childExecutionId = childExecutionId_;
        shouldStop = childStarted_ && !childExecutionId.empty() && !isTerminal(childStatus_);
    }
    if (shouldStop && context) {
        try {
            static_cast<void>(context->stopChild(childExecutionId, rosa::behavior::SkillStopMode::kImmediate).get());
        } catch (...) {
        }
    }

    rosa::Subscription subscription;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (childExecutionId_ == childExecutionId || childExecutionId_.empty())
            subscription = std::move(subscription_);
        context_ = nullptr;
        childExecutionId_.clear();
        childStatus_ = rosa::behavior::SkillExecutionState::kStarting;
        childStarted_ = false;
        childStartDeferred_ = false;
        instruction_ = tl::nullopt;
        halting_ = false;
    }
    subscription.unsubscribe();
}

void SkillNode::onChildUpdate(const rosa::behavior::SkillExecutionStatus& update) const {
    UpdateHandler handler;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (!childStarted_ || update.executionId != childExecutionId_)
            return;
        if (isTerminal(childStatus_) && !isTerminal(update.state))
            return;
        childStatus_ = update.state;
        handler = updateHandler_;
    }
    if (handler)
        handler(*this, update);
}

void SkillNode::setUpdateError(std::string error) const {
    std::lock_guard<std::mutex> lock(mutex_);
    lastError_ = std::move(error);
}

BT::NodeStatus SkillNode::nodeStatus() const {
    std::lock_guard<std::mutex> lock(mutex_);
    if (!childStarted_ || lastError_)
        return BT::NodeStatus::FAILURE;
    if (childStatus_ == rosa::behavior::SkillExecutionState::kSucceeded)
        return BT::NodeStatus::SUCCESS;
    if (childStatus_ == rosa::behavior::SkillExecutionState::kFailed ||
        childStatus_ == rosa::behavior::SkillExecutionState::kStopped)
        return BT::NodeStatus::FAILURE;
    return BT::NodeStatus::RUNNING;
}

} // namespace behavior
