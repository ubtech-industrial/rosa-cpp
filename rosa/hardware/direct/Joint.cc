#include "rosa/hardware/direct/Joint.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <gsl/assert>
#include <memory>
#include <mutex>
#include <utility>

#include "rosa/Subscription.h"
#include "rosa/detail/RemoteStateSource.h"

namespace rosa::hardware::direct {
namespace {
bool finite(const ::rosa::direct::InplaceOptional<double>& value) noexcept {
    return value.valid() && (!value || std::isfinite(*value));
}
bool validId(const JointId& id) noexcept {
    return id.valid() && !id.empty();
}
// Reads a flag's byte without loading it as bool, which a byte other than 0
// or 1 would make undefined.
bool validFlag(const bool& flag) noexcept {
    unsigned char byte = 0;
    std::memcpy(&byte, &flag, sizeof(byte));
    return byte <= 1;
}
using StatusIssue = ::rosa::Issue<TransportError>;
using StatusSnapshot = ::rosa::StateSnapshot<JointStatusGroup, StatusIssue>;
using GroupStatusSnapshot = ::rosa::StateSnapshot<JointStatuses, StatusIssue>;

struct GroupStatusFeed {
    JointStatusView source;
    ::rosa::Subscription subscription;
    ::rosa::detail::RemoteStateSource<JointStatuses, StatusIssue> output;
    std::vector<std::string> jointIds;
    std::mutex mutex;
    ::tl::optional<GroupStatusSnapshot> latest;
};

bool selectStatusIndices(const JointStatusGroup& group, const std::vector<std::string>& jointIds,
                         std::array<uint8_t, kMaxJoints>& indices, size_t& count) noexcept {
    if (!group.valid())
        return false;
    count = 0;
    for (const auto& jointId : jointIds) {
        size_t index = 0;
        while (index < group.statuses.size() && group.statuses[index].jointId.view() != jointId)
            ++index;
        if (index == group.statuses.size() || count == indices.size())
            return false;
        indices[count++] = static_cast<uint8_t>(index);
    }
    return count != 0;
}

void publishGroupStatus(GroupStatusFeed& feed, const StatusSnapshot& snapshot) {
    const auto token = feed.output.session();
    const auto storeAndPublish = [&feed, token](GroupStatusSnapshot next) {
        {
            std::lock_guard<std::mutex> lock(feed.mutex);
            feed.latest = next;
        }
        feed.output.publish(std::move(next), token);
    };

    if (snapshot.isUnavailable()) {
        storeAndPublish(GroupStatusSnapshot::unavailable(snapshot.unavailableValue().issue));
        return;
    }
    auto group = snapshot.valueHandle();
    if (!group || !*group) {
        storeAndPublish(GroupStatusSnapshot::unavailable(StatusIssue(TransportError::kInvalidArgument)));
        return;
    }

    std::array<uint8_t, kMaxJoints> indices{};
    size_t count = 0;
    if (!selectStatusIndices(**group, feed.jointIds, indices, count)) {
        storeAndPublish(GroupStatusSnapshot::unavailable(StatusIssue(TransportError::kInvalidArgument)));
        return;
    }

    JointStatuses value;
    detail::JointStatusesBinder::bind(value, *group, gsl::span<const uint8_t>(indices.data(), count));
    GroupStatusSnapshot next = snapshot.isCurrent()
                                   ? GroupStatusSnapshot::current(std::move(value))
                                   : GroupStatusSnapshot::stale(std::move(value), snapshot.staleValue().issue);
    storeAndPublish(std::move(next));
}

template <class Owner>
SetTargetsResult copyAndSet(Owner& owner, gsl::span<const JointTarget> targets) {
    auto loan = owner.loanTargets(targets.size());
    if (!loan)
        return ::tl::make_unexpected(
            Failure<SetJointTargetError, TransportError>(loan.error().template getIf<TransportError>()->get()));
    std::copy(targets.begin(), targets.end(), (*loan)->begin());
    return owner.setTargets(std::move(*loan));
}
} // namespace

bool JointState::valid() const noexcept {
    return validId(jointId) && std::isfinite(position) && finite(velocity) && finite(effort);
}

bool JointStateGroup::valid() const noexcept {
    if (!states.valid())
        return false;
    for (size_t i = 0; i < states.size(); ++i) {
        if (!states[i].valid())
            return false;
        for (size_t j = 0; j < i; ++j)
            if (states[i].jointId == states[j].jointId)
                return false;
    }
    return true;
}

const JointState* JointStateGroup::find(std::string_view jointId) const noexcept {
    for (const auto& state : states)
        if (state.jointId == jointId)
            return &state;
    return nullptr;
}

bool JointStatus::valid() const noexcept {
    return validId(jointId) && validFlag(enabled) && validFlag(moving) && validFlag(estop) && validFlag(fault);
}

bool JointStatusGroup::valid() const noexcept {
    if (!statuses.valid())
        return false;
    for (size_t i = 0; i < statuses.size(); ++i) {
        if (!statuses[i].valid())
            return false;
        for (size_t j = 0; j < i; ++j)
            if (statuses[i].jointId == statuses[j].jointId)
                return false;
    }
    return true;
}

const JointStatus* JointStatusGroup::find(std::string_view jointId) const noexcept {
    for (const auto& status : statuses)
        if (status.jointId == jointId)
            return &status;
    return nullptr;
}

bool JointTarget::valid() const noexcept {
    return validId(jointId) && finite(position) && finite(velocity) && finite(effort) &&
           (position || velocity || effort);
}

SetTargetsResult JointControlService::setTargets(gsl::span<const JointTarget> targets) {
    return copyAndSet(*this, targets);
}

JointGroupController::JointGroupController(std::shared_ptr<JointControlService> service, std::string name,
                                           std::vector<std::string> jointIds)
    : service_(std::move(service)),
      name_(std::move(name)),
      jointIds_(std::move(jointIds)),
      selection_(jointIds_.begin(), jointIds_.end()) {
    Expects(service_ != nullptr);
}

JointGroupController::~JointGroupController() = default;

const std::string& JointGroupController::name() const noexcept {
    return name_;
}

const std::vector<std::string>& JointGroupController::jointIds() const noexcept {
    return jointIds_;
}

::tl::expected<::rosa::direct::Reader<JointStates>, JointGroupController::FailureType>
JointGroupController::observeStates() {
    // An empty group would mean "every joint" to the service; reject it instead.
    if (selection_.empty())
        return ::tl::make_unexpected(FailureType(TransportError::kFailedPrecondition));
    return service_->observeStates(gsl::span<const std::string_view>(selection_.data(), selection_.size()));
}

EnableResult JointGroupController::enable(::tl::optional<std::chrono::nanoseconds> timeout) {
    if (selection_.empty())
        return ::tl::make_unexpected(Failure<EnableJointError, TransportError>(TransportError::kFailedPrecondition));
    return service_->enable(gsl::span<const std::string_view>(selection_.data(), selection_.size()), timeout);
}

::tl::expected<void, JointGroupController::FailureType> JointGroupController::disable(
    ::tl::optional<std::chrono::nanoseconds> timeout) {
    if (selection_.empty())
        return ::tl::make_unexpected(FailureType(TransportError::kFailedPrecondition));
    return service_->disable(gsl::span<const std::string_view>(selection_.data(), selection_.size()), timeout);
}

::tl::expected<JointStatusesView, JointGroupController::FailureType> JointGroupController::observeStatuses() {
    if (selection_.empty())
        return ::tl::make_unexpected(FailureType(TransportError::kFailedPrecondition));

    auto source = service_->observeStatuses(gsl::span<const std::string_view>(selection_.data(), selection_.size()));
    if (!source)
        return ::tl::make_unexpected(source.error());

    auto feed = std::make_shared<GroupStatusFeed>();
    feed->source = std::move(*source);
    feed->jointIds = jointIds_;
    std::weak_ptr<GroupStatusFeed> weak = feed;
    feed->output.onSessionSubscribers([weak](size_t count, uint64_t token) {
        if (count == 0)
            return;
        if (auto locked = weak.lock()) {
            ::tl::optional<GroupStatusSnapshot> latest;
            {
                std::lock_guard<std::mutex> lock(locked->mutex);
                latest = locked->latest;
            }
            if (latest)
                locked->output.publish(*latest, token);
        }
    });
    feed->subscription = feed->source.observe(
        [weak](const StatusSnapshot& snapshot) {
            if (auto locked = weak.lock())
                publishGroupStatus(*locked, snapshot);
        },
        [] {});
    return feed->output.view(feed);
}

::tl::expected<::rosa::direct::Loan<JointTargets>, JointGroupController::FailureType> JointGroupController::loanTargets(
    size_t count) {
    return service_->loanTargets(count);
}

SetTargetsResult JointGroupController::setTargets(::rosa::direct::Loan<JointTargets>&& targets) {
    if (targets) {
        for (const auto& target : *targets) {
            if (std::find(jointIds_.begin(), jointIds_.end(), target.jointId.view()) == jointIds_.end()) {
                ::rosa::direct::Loan<JointTargets> discarded(std::move(targets));
                return ::tl::make_unexpected(
                    Failure<SetJointTargetError, TransportError>(SetJointTargetError::kJointNotFound));
            }
        }
    }
    return service_->setTargets(std::move(targets));
}

SetTargetsResult JointGroupController::setTargets(gsl::span<const JointTarget> targets) {
    return copyAndSet(*this, targets);
}

} // namespace rosa::hardware::direct
