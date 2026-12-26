#include "rosa/hardware/direct/Joint.h"

#include <cmath>
#include <cstring>
#include <stdexcept>
#include <utility>

#include "rosa/hardware/direct/detail/WireValues.h"

namespace rosa::hardware::direct {
namespace {
using TransportError = ::rosa::remote::TransportError;

bool validOptionalFinite(const ::rosa::direct::InlineOptional<double>& value) noexcept {
    return value.isValid() && (!value.hasValue() || std::isfinite(value.value()));
}
} // namespace

bool JointState::valid() const noexcept {
    if (!jointId.isValid() || jointId.empty())
        return false;
    if (!detail::knownEnumerator(driveState) || !detail::wire::validFlag(moving) ||
        !detail::knownEnumerator(homingState))
        return false;
    if (!activeControlMode.isValid() ||
        (activeControlMode.hasValue() && !detail::knownEnumerator(activeControlMode.value())))
        return false;
    return std::isfinite(position) && validOptionalFinite(velocity) && validOptionalFinite(effort);
}

const JointState* JointStateGroup::find(std::string_view jointId) const noexcept {
    for (const auto& state : joints.view())
        if (state.jointId.view() == jointId)
            return &state;
    return nullptr;
}

bool JointStateGroup::valid() const noexcept {
    if (!validUptime(sampledAt) || !joints.isValid())
        return false;
    const auto span = joints.view();
    for (size_t i = 0; i < span.size(); ++i) {
        if (!span[i].valid())
            return false;
        for (size_t j = 0; j < i; ++j)
            if (span[i].jointId == span[j].jointId)
                return false;
    }
    return true;
}

bool JointTarget::valid() const noexcept {
    if (!jointId.isValid() || jointId.empty() || !detail::knownEnumerator(mode))
        return false;
    if (!validOptionalFinite(position) || !validOptionalFinite(velocity) || !validOptionalFinite(effort))
        return false;
    switch (mode) {
    case JointControlMode::kPosition:
        return position.hasValue();
    case JointControlMode::kVelocity:
        return !position.hasValue() && velocity.hasValue();
    case JointControlMode::kEffort:
        return !position.hasValue() && !velocity.hasValue() && effort.hasValue();
    }
    return false;
}

JointControlResult JointControlService::setTargets(gsl::span<const JointTarget> targets,
                                                   tl::optional<std::chrono::nanoseconds> watchdogTimeout) {
    if (targets.empty())
        return {};
    auto loaned = loanTargets(targets.size());
    if (!loaned) {
        auto reason = loaned.error().getIf<TransportError>();
        return tl::make_unexpected(JointControlFailure(reason ? *reason : TransportError::kUnknown,
                                                       loaned.error().code(), loaned.error().message()));
    }
    auto dest = (*loaned)->targets();
    for (size_t i = 0; i < targets.size(); ++i)
        dest[i] = targets[i];
    (*loaned)->watchdogTimeout = watchdogTimeout;
    return setTargets(std::move(*loaned));
}

JointGroupController::JointGroupController(std::shared_ptr<JointControlService> service, std::string groupId,
                                           std::vector<std::string> jointIds)
    : service_(std::move(service)), groupId_(std::move(groupId)), jointIds_(std::move(jointIds)) {
    if (!service_ || groupId_.empty() || jointIds_.empty())
        throw std::invalid_argument("JointGroupController needs a service, group id and non-empty joint ids");
    jointViews_.reserve(jointIds_.size());
    for (const auto& id : jointIds_) {
        if (id.empty() || !memberSet_.insert(id).second)
            throw std::invalid_argument("JointGroupController joint ids must be non-empty and unique");
        jointViews_.push_back(id);
    }
}

JointGroupController::~JointGroupController() = default;

const std::string& JointGroupController::groupId() const noexcept {
    return groupId_;
}

const std::vector<std::string>& JointGroupController::jointIds() const noexcept {
    return jointIds_;
}

tl::expected<JointGroupDescriptor, JointGroupController::OpFailureType> JointGroupController::queryDescriptor() const {
    auto desc = service_->queryGroupDescriptor(groupId_);
    if (!desc) {
        auto reason = desc.error().getIf<TransportError>();
        return tl::make_unexpected(
            OpFailureType(reason ? *reason : TransportError::kUnknown, desc.error().code(), desc.error().message()));
    }
    if (!*desc)
        return tl::make_unexpected(OpFailureType(JointControlError::kGroupNotFound));
    return std::move(**desc);
}

JointControlResult JointGroupController::enable(tl::optional<std::chrono::nanoseconds> replyTimeout) {
    return service_->enable(jointViews_, replyTimeout);
}

JointControlResult JointGroupController::disable(tl::optional<std::chrono::nanoseconds> replyTimeout) {
    return service_->disable(jointViews_, replyTimeout);
}

JointControlResult JointGroupController::stopControlled(tl::optional<std::chrono::nanoseconds> replyTimeout) {
    return service_->stopControlled(jointViews_, replyTimeout);
}

tl::expected<Reader<JointStates>, JointGroupController::OpFailureType> JointGroupController::states() const {
    return service_->observeJointStates(jointViews_);
}

tl::expected<Loan<JointTargets>, JointGroupController::FailureType> JointGroupController::loanTargets(size_t count) {
    return service_->loanTargets(count);
}

JointControlResult JointGroupController::setTargets(Loan<JointTargets>&& targets) {
    Loan<JointTargets> consumed(std::move(targets));
    if (!consumed)
        return tl::make_unexpected(OpFailureType(TransportError::kProtocol));
    for (const auto& target : consumed->targets()) {
        if (!target.jointId.isValid() || memberSet_.count(target.jointId.view()) == 0)
            return tl::make_unexpected(OpFailureType(JointControlError::kJointNotFound));
    }
    return service_->setTargets(std::move(consumed));
}

JointControlResult JointGroupController::setTargets(gsl::span<const JointTarget> targets,
                                                    tl::optional<std::chrono::nanoseconds> watchdogTimeout) {
    if (targets.empty())
        return {};
    for (const auto& target : targets) {
        if (!target.jointId.isValid() || memberSet_.count(target.jointId.view()) == 0)
            return tl::make_unexpected(OpFailureType(JointControlError::kJointNotFound));
    }
    return service_->setTargets(targets, watchdogTimeout);
}

} // namespace rosa::hardware::direct
