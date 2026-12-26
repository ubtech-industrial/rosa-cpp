#include "rosa/hardware/direct/JointServant.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <mutex>
#include <unordered_map>
#include <utility>

#include "rosa/hardware/direct/Common.h"
#include "rosa/hardware/direct/detail/JointSelection.h"
#include "rosa/hardware/direct/detail/ServantPort.h"

namespace rosa::hardware::direct {
namespace {
using ::rosa::hardware::direct::Loan;
using ::rosa::hardware::direct::Reader;
using TransportError = ::rosa::remote::TransportError;
using TransportFailure = ::rosa::ErrorInfo<TransportError>;

tl::unexpected<TransportFailure> failure(TransportError error) {
    return tl::make_unexpected(TransportFailure(error));
}

template <class Result, class Reason>
tl::unexpected<typename Result::error_type> reject(Reason reason) {
    return tl::make_unexpected(typename Result::error_type(reason));
}

bool needsDefaultWatchdog(const JointTarget& target) noexcept {
    if (target.mode == JointControlMode::kPosition)
        return target.velocity.hasValue() || target.effort.hasValue();
    return true;
}

class LocalTargetsLoan final : public detail::LoanConcept<JointTargets> {
   public:
    explicit LocalTargetsLoan(size_t count) : storage_(count) {
        detail::JointTargetsBinder::bind(view_, gsl::span<JointTarget>(storage_.data(), storage_.size()));
    }
    JointTargets* value() noexcept override {
        return &view_;
    }
    const void* owner() const noexcept override {
        return this;
    }
    tl::expected<void, TransportFailure> commit() override {
        return {};
    }

   private:
    std::vector<JointTarget> storage_;
    JointTargets view_;
};
} // namespace

struct JointControlServant::State {
    explicit State(Description described) : description(std::move(described)) {
        jointIds.reserve(description.joints.size());
        for (size_t i = 0; i < description.joints.size(); ++i) {
            const auto& joint = description.joints[i];
            jointIds.push_back(joint.jointId);
            jointIndexById.emplace(joint.jointId, i);
        }
        groups.reserve(description.groups.size());
        for (const auto& cfg : description.groups) {
            JointGroupDescriptor group;
            group.groupId = cfg.groupId;
            group.defaultWatchdogTimeout = cfg.defaultWatchdogTimeout;
            for (const auto& memberId : cfg.jointIds) {
                auto it = jointIndexById.find(memberId);
                if (it != jointIndexById.end()) {
                    group.joints.push_back(description.joints[it->second]);
                    if (cfg.defaultWatchdogTimeout > std::chrono::nanoseconds::zero()) {
                        auto& shortest = shortestGroupWatchdog[memberId];
                        if (shortest == std::chrono::nanoseconds::zero() || cfg.defaultWatchdogTimeout < shortest)
                            shortest = cfg.defaultWatchdogTimeout;
                    }
                }
            }
            groupIndexById.emplace(group.groupId, groups.size());
            groups.push_back(std::move(group));
        }
    }

    tl::expected<std::vector<JointId>, JointControlFailure> resolveJointIds(
        gsl::span<const std::string_view> requested) const {
        std::vector<JointId> ids;
        ids.reserve(requested.size());
        for (size_t i = 0; i < requested.size(); ++i) {
            if (requested[i].empty() || requested[i].size() > kMaxJointIdLength)
                return tl::make_unexpected(JointControlFailure(JointControlError::kJointNotFound));
            if (jointIndexById.find(std::string(requested[i])) == jointIndexById.end())
                return tl::make_unexpected(JointControlFailure(JointControlError::kJointNotFound));
            JointId id = makeInlineString<kMaxJointIdLength>(requested[i]);
            if (std::find(ids.begin(), ids.end(), id) == ids.end())
                ids.push_back(id);
        }
        return ids;
    }

    tl::expected<void, JointControlError> validateTargets(
        gsl::span<const JointTarget> targets, tl::optional<std::chrono::nanoseconds> watchdogTimeout) const noexcept {
        if (watchdogTimeout && *watchdogTimeout <= std::chrono::nanoseconds::zero())
            return tl::make_unexpected(JointControlError::kInvalidWatchdogTimeout);
        if (targets.size() > kMaxJoints)
            return tl::make_unexpected(JointControlError::kInvalidTarget);
        for (size_t i = 0; i < targets.size(); ++i) {
            const auto& target = targets[i];
            if (!target.valid())
                return tl::make_unexpected(JointControlError::kInvalidTarget);
            for (size_t j = 0; j < i; ++j)
                if (targets[i].jointId == targets[j].jointId)
                    return tl::make_unexpected(JointControlError::kInvalidTarget);
            auto it = jointIndexById.find(std::string(target.jointId.view()));
            if (it == jointIndexById.end())
                return tl::make_unexpected(JointControlError::kJointNotFound);
            const auto& desc = description.joints[it->second];
            if (desc.supportedControlModes.count(target.mode) == 0)
                return tl::make_unexpected(JointControlError::kUnsupportedControlMode);
            if (target.position.hasValue() && desc.positionLimits) {
                const double p = target.position.value();
                if (p < desc.positionLimits->minPosition || p > desc.positionLimits->maxPosition)
                    return tl::make_unexpected(JointControlError::kParameterOutOfRange);
            }
            if (target.velocity.hasValue() && std::abs(target.velocity.value()) > desc.maxVelocity)
                return tl::make_unexpected(JointControlError::kParameterOutOfRange);
            if (target.effort.hasValue() && std::abs(target.effort.value()) > desc.maxEffort)
                return tl::make_unexpected(JointControlError::kParameterOutOfRange);
            if (!watchdogTimeout && needsDefaultWatchdog(target)) {
                auto wd = shortestGroupWatchdog.find(std::string(target.jointId.view()));
                if (wd == shortestGroupWatchdog.end() || wd->second <= std::chrono::nanoseconds::zero())
                    return tl::make_unexpected(JointControlError::kInvalidWatchdogTimeout);
            }
        }
        return {};
    }

    const Description description;
    std::vector<std::string> jointIds;
    std::unordered_map<std::string, size_t> jointIndexById;
    std::vector<JointGroupDescriptor> groups;
    std::unordered_map<std::string, size_t> groupIndexById;
    std::unordered_map<std::string, std::chrono::nanoseconds> shortestGroupWatchdog;
    std::mutex applyMutex;
    std::atomic<uint64_t> nextSequence{1};
    std::shared_ptr<detail::JointServantPort> port;
};

JointControlServant::JointControlServant(Description description)
    : state_(std::make_unique<State>(std::move(description))) {
}

JointControlServant::~JointControlServant() = default;

const JointControlServant::Description& JointControlServant::description() const noexcept {
    return state_->description;
}

const std::vector<std::string>& JointControlServant::jointIds() const noexcept {
    return state_->jointIds;
}

tl::expected<std::vector<JointDescriptor>, JointControlService::FailureType> JointControlServant::listJointDescriptors()
    const {
    return state_->description.joints;
}

tl::expected<tl::optional<JointDescriptor>, JointControlService::FailureType> JointControlServant::queryJointDescriptor(
    std::string_view jointId) const {
    if (jointId.empty() || jointId.size() > kMaxJointIdLength)
        return failure(TransportError::kProtocol);
    auto it = state_->jointIndexById.find(std::string(jointId));
    if (it == state_->jointIndexById.end())
        return tl::optional<JointDescriptor>{};
    return tl::optional<JointDescriptor>(state_->description.joints[it->second]);
}

tl::expected<std::vector<JointGroupDescriptor>, JointControlService::FailureType>
JointControlServant::listGroupDescriptors() const {
    return state_->groups;
}

tl::expected<tl::optional<JointGroupDescriptor>, JointControlService::FailureType>
JointControlServant::queryGroupDescriptor(std::string_view groupId) const {
    if (groupId.empty() || groupId.size() > kMaxJointGroupIdLength)
        return failure(TransportError::kProtocol);
    auto it = state_->groupIndexById.find(std::string(groupId));
    if (it == state_->groupIndexById.end())
        return tl::optional<JointGroupDescriptor>{};
    return tl::optional<JointGroupDescriptor>(state_->groups[it->second]);
}

JointControlResult JointControlServant::enable(gsl::span<const std::string_view> jointIds,
                                               tl::optional<std::chrono::nanoseconds>) {
    if (jointIds.empty())
        return {};
    auto ids = state_->resolveJointIds(jointIds);
    if (!ids)
        return tl::make_unexpected(ids.error());
    std::lock_guard<std::mutex> lock(state_->applyMutex);
    auto result = applyEnable(*ids);
    if (!result)
        return reject<JointControlResult>(result.error());
    return {};
}

JointControlResult JointControlServant::disable(gsl::span<const std::string_view> jointIds,
                                                tl::optional<std::chrono::nanoseconds>) {
    if (jointIds.empty())
        return {};
    auto ids = state_->resolveJointIds(jointIds);
    if (!ids)
        return tl::make_unexpected(ids.error());
    std::lock_guard<std::mutex> lock(state_->applyMutex);
    auto result = applyDisable(*ids);
    if (!result)
        return reject<JointControlResult>(result.error());
    return {};
}

JointControlResult JointControlServant::stopControlled(gsl::span<const std::string_view> jointIds,
                                                       tl::optional<std::chrono::nanoseconds>) {
    if (jointIds.empty())
        return {};
    auto ids = state_->resolveJointIds(jointIds);
    if (!ids)
        return tl::make_unexpected(ids.error());
    std::lock_guard<std::mutex> lock(state_->applyMutex);
    auto result = applyStopControlled(*ids);
    if (!result)
        return reject<JointControlResult>(result.error());
    return {};
}

tl::expected<Reader<JointStates>, JointControlService::OpFailureType> JointControlServant::observeJointStates(
    gsl::span<const std::string_view> jointIds) const {
    auto selection = detail::selectJoints(state_->jointIds, jointIds);
    if (!selection)
        return reject<tl::expected<Reader<JointStates>, OpFailureType>>(JointControlError::kJointNotFound);
    auto port = std::atomic_load(&state_->port);
    if (!port)
        return reject<tl::expected<Reader<JointStates>, OpFailureType>>(TransportError::kDisconnected);
    auto reader = port->openStates(std::move(selection));
    if (!reader) {
        auto reason = reader.error().getIf<TransportError>();
        return tl::make_unexpected(OpFailureType(reason ? *reason : TransportError::kUnknown, reader.error().code(),
                                                 reader.error().message()));
    }
    return std::move(*reader);
}

tl::expected<Loan<JointTargets>, JointControlService::FailureType> JointControlServant::loanTargets(size_t count) {
    if (count == 0 || count > kMaxJoints)
        return failure(TransportError::kProtocol);
    return detail::DirectChannelAccess::makeLoan<JointTargets>(std::make_unique<LocalTargetsLoan>(count));
}

JointControlResult JointControlServant::setTargets(Loan<JointTargets>&& targets) {
    Loan<JointTargets> consumed(std::move(targets));
    if (!consumed)
        return reject<JointControlResult>(TransportError::kProtocol);
    const auto span = consumed->targets();
    if (span.empty())
        return {};
    if (auto ok = state_->validateTargets(span, consumed->watchdogTimeout); !ok)
        return reject<JointControlResult>(ok.error());
    std::lock_guard<std::mutex> lock(state_->applyMutex);
    auto result = applyTargets(span, consumed->watchdogTimeout);
    if (!result)
        return reject<JointControlResult>(result.error());
    return {};
}

tl::expected<Loan<JointStateGroup>, JointControlService::FailureType> JointControlServant::loanStates() {
    auto port = std::atomic_load(&state_->port);
    if (!port)
        return failure(TransportError::kDisconnected);
    return port->loanStates();
}

tl::expected<void, JointControlService::FailureType> JointControlServant::writeStates(Loan<JointStateGroup>&& states) {
    Loan<JointStateGroup> consumed(std::move(states));
    auto port = std::atomic_load(&state_->port);
    if (!port)
        return failure(TransportError::kDisconnected);
    if (!consumed)
        return failure(TransportError::kProtocol);
    if (consumed->sequence == 0)
        consumed->sequence = state_->nextSequence.fetch_add(1, std::memory_order_relaxed);
    if (consumed->sampledAt == Uptime{})
        consumed->sampledAt = uptimeNow();
    if (!consumed->valid())
        return failure(TransportError::kProtocol);
    return port->writeStates(std::move(consumed));
}

tl::expected<tl::optional<std::chrono::nanoseconds>, JointControlError> JointControlServant::resolveWatchdogTimeout(
    const JointTarget& target, tl::optional<std::chrono::nanoseconds> watchdogTimeout) const noexcept {
    if (watchdogTimeout) {
        if (*watchdogTimeout <= std::chrono::nanoseconds::zero())
            return tl::make_unexpected(JointControlError::kInvalidWatchdogTimeout);
        return watchdogTimeout;
    }
    if (!needsDefaultWatchdog(target))
        return tl::optional<std::chrono::nanoseconds>{};
    auto it = state_->shortestGroupWatchdog.find(std::string(target.jointId.view()));
    if (it == state_->shortestGroupWatchdog.end() || it->second <= std::chrono::nanoseconds::zero())
        return tl::make_unexpected(JointControlError::kInvalidWatchdogTimeout);
    return tl::optional<std::chrono::nanoseconds>(it->second);
}

namespace detail {

bool ServantAccess::attached(const JointControlServant& servant) noexcept {
    return std::atomic_load(&servant.state_->port) != nullptr;
}

bool ServantAccess::attach(JointControlServant& servant, std::shared_ptr<JointServantPort> port) noexcept {
    std::shared_ptr<JointServantPort> none;
    return std::atomic_compare_exchange_strong(&servant.state_->port, &none, std::move(port));
}

void ServantAccess::detach(JointControlServant& servant, const JointServantPort& port) noexcept {
    auto current = std::atomic_load(&servant.state_->port);
    if (current.get() == &port)
        (void)std::atomic_compare_exchange_strong(&servant.state_->port, &current, std::shared_ptr<JointServantPort>{});
}

tl::expected<void, JointControlError> ServantAccess::applyTargets(
    JointControlServant& servant, gsl::span<const JointTarget> targets,
    tl::optional<std::chrono::nanoseconds> watchdogTimeout) {
    if (targets.empty())
        return {};
    if (auto ok = servant.state_->validateTargets(targets, watchdogTimeout); !ok)
        return tl::make_unexpected(ok.error());
    std::lock_guard<std::mutex> lock(servant.state_->applyMutex);
    return servant.applyTargets(targets, watchdogTimeout);
}

JointControlResult ServantAccess::enable(JointControlServant& servant, gsl::span<const JointId> jointIds) {
    if (jointIds.empty())
        return {};
    std::vector<std::string_view> views;
    views.reserve(jointIds.size());
    for (const auto& id : jointIds)
        views.push_back(id.view());
    return servant.enable(views);
}

JointControlResult ServantAccess::disable(JointControlServant& servant, gsl::span<const JointId> jointIds) {
    if (jointIds.empty())
        return {};
    std::vector<std::string_view> views;
    views.reserve(jointIds.size());
    for (const auto& id : jointIds)
        views.push_back(id.view());
    return servant.disable(views);
}

JointControlResult ServantAccess::stopControlled(JointControlServant& servant, gsl::span<const JointId> jointIds) {
    if (jointIds.empty())
        return {};
    std::vector<std::string_view> views;
    views.reserve(jointIds.size());
    for (const auto& id : jointIds)
        views.push_back(id.view());
    return servant.stopControlled(views);
}

} // namespace detail
} // namespace rosa::hardware::direct
