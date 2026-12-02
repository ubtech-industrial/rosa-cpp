#include "rosa/hardware/direct/JointServant.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <mutex>
#include <tl/optional.hpp>
#include <utility>

#include "rosa/detail/RemoteStateSource.h"
#include "rosa/direct/detail/HandleFactory.h"
#include "rosa/hardware/direct/detail/OrderedPublisher.h"
#include "rosa/hardware/direct/detail/ServantPort.h"

namespace rosa::hardware::direct {
namespace {
using ::rosa::direct::Loan;
using ::rosa::direct::Reader;
using ::rosa::direct::detail::HandleFactory;
using TransportFailure = Failure<TransportError>;
using TargetFailure = Failure<SetJointTargetError, TransportError>;
using StatusSnapshot = ::rosa::StateSnapshot<JointStatusGroup, ::rosa::Issue<TransportError>>;

// Local target loans in flight at once; enough for a control loop and a few callers.
constexpr uint32_t kTargetSlots = 4;

tl::unexpected<TransportFailure> failure(TransportError error) {
    return tl::make_unexpected(TransportFailure(error));
}

using JointIdList = ::rosa::direct::InplaceVector<JointId, kMaxJoints>;

// Every joint for an empty request, else known and unique ids in request
// order; nullopt otherwise.
tl::optional<JointIdList> resolveJoints(const std::vector<std::string>& device, gsl::span<const JointId> requested) {
    JointIdList resolved;
    if (requested.empty()) {
        for (const auto& id : device)
            if (!resolved.push_back(JointId(id)))
                return tl::nullopt;
        return resolved;
    }
    for (size_t i = 0; i < requested.size(); ++i) {
        const auto& id = requested[i];
        if (!id.valid() || std::find(device.begin(), device.end(), id.view()) == device.end())
            return tl::nullopt;
        for (size_t j = 0; j < i; ++j)
            if (requested[j] == id)
                return tl::nullopt;
        if (!resolved.push_back(id))
            return tl::nullopt;
    }
    return resolved;
}

// nullopt when an id is too long or there are too many to be device joints.
tl::optional<JointIdList> toJointIds(gsl::span<const std::string_view> ids) {
    JointIdList converted;
    for (const auto& id : ids) {
        JointId value;
        if (!value.assign(id) || !converted.push_back(value))
            return tl::nullopt;
    }
    return converted;
}
} // namespace

struct JointControlServant::State {
    explicit State(std::vector<std::string> jointIds) : ids(std::move(jointIds)) {
        statuses.onSessionSubscribers([this](size_t count, uint64_t token) {
            if (count == 0)
                return;
            detail::OrderedPublisher::FlushOnExit flush(publisher);
            std::lock_guard<std::mutex> lock(statusMutex);
            if (lastStatus) {
                publisher.enqueue(
                    [this, group = *lastStatus, token] { statuses.publish(StatusSnapshot::current(group), token); });
            }
        });
    }

    // Lent through a loan; the loan keeps the state alive, so it may outlive the servant.
    struct TargetSlot {
        std::array<JointTarget, kMaxJoints> data{};
        JointTargets view;
        std::shared_ptr<State> keep;
        uint32_t index{};
    };

    TargetSlot* acquire() noexcept {
        uint32_t used = lent.load(std::memory_order_relaxed);
        for (;;) {
            uint32_t index = 0;
            while (index < kTargetSlots && (used & (1u << index)) != 0)
                ++index;
            if (index == kTargetSlots)
                return nullptr;
            if (lent.compare_exchange_weak(used, used | (1u << index), std::memory_order_acquire,
                                           std::memory_order_relaxed)) {
                slots[index].index = index;
                return &slots[index];
            }
        }
    }

    static void release(void* context, JointTargets*, bool) noexcept {
        auto* slot = static_cast<TargetSlot*>(context);
        // Hold the state until the slot is back; the last loan may end it.
        auto keep = std::move(slot->keep);
        keep->lent.fetch_and(~(1u << slot->index), std::memory_order_release);
    }

    const std::vector<std::string> ids;
    // Local status views; remote readers get the same groups through the host.
    ::rosa::detail::RemoteStateSource<JointStatusGroup, ::rosa::Issue<TransportError>> statuses;
    // Orders stamping and queueing, so the latest group seen anywhere is the
    // latest one written.
    std::mutex statusMutex;
    // Publishes outside every servant lock, so a status view's observe
    // callback may call the servant, writeStatuses included.
    detail::OrderedPublisher publisher;
    tl::optional<JointStatusGroup> lastStatus;
    uint64_t statusSequence{0};
    std::mutex applyMutex;
    std::shared_ptr<detail::JointServantPort> port;
    std::atomic<uint32_t> lent{0};
    std::array<TargetSlot, kTargetSlots> slots{};
};

JointControlServant::JointControlServant(std::vector<std::string> jointIds)
    : state_(std::make_shared<State>(std::move(jointIds))) {
}

JointControlServant::~JointControlServant() = default;

tl::expected<std::vector<std::string>, JointControlService::FailureType> JointControlServant::getJointIds() {
    return state_->ids;
}

EnableResult JointControlServant::enable(gsl::span<const std::string_view> jointIds,
                                         tl::optional<std::chrono::nanoseconds>) {
    auto ids = toJointIds(jointIds);
    if (!ids)
        return tl::make_unexpected(Failure<EnableJointError, TransportError>(EnableJointError::kJointNotFound));
    return detail::ServantAccess::enable(*this, ids->view());
}

tl::expected<void, JointControlService::FailureType> JointControlServant::disable(
    gsl::span<const std::string_view> jointIds, tl::optional<std::chrono::nanoseconds>) {
    auto ids = toJointIds(jointIds);
    if (!ids)
        return failure(TransportError::kInvalidArgument);
    return detail::ServantAccess::disable(*this, ids->view());
}

tl::expected<JointStatusView, JointControlService::FailureType> JointControlServant::observeStatuses(
    gsl::span<const std::string_view> jointIds) {
    if (!detail::selectJoints(state_->ids, jointIds))
        return failure(TransportError::kInvalidArgument);
    return state_->statuses.view();
}

tl::expected<Reader<JointStates>, JointControlService::FailureType> JointControlServant::observeStates(
    gsl::span<const std::string_view> jointIds) {
    auto selection = detail::selectJoints(state_->ids, jointIds);
    if (!selection)
        return failure(TransportError::kInvalidArgument);
    auto port = std::atomic_load(&state_->port);
    if (!port)
        return failure(TransportError::kUnavailable);
    return port->openStates(std::move(selection));
}

tl::expected<Loan<JointTargets>, JointControlService::FailureType> JointControlServant::loanTargets(size_t count) {
    if (count == 0 || count > kMaxJoints)
        return failure(TransportError::kOutOfRange);
    auto* slot = state_->acquire();
    if (slot == nullptr)
        return failure(TransportError::kResourceExhausted);
    std::fill(slot->data.begin(), slot->data.begin() + count, JointTarget{});
    detail::JointTargetsBinder::bind(slot->view, gsl::span<JointTarget>(slot->data.data(), count));
    slot->keep = state_;
    return HandleFactory::makeLoan<JointTargets>(&slot->view, state_.get(), slot, &State::release);
}

SetTargetsResult JointControlServant::setTargets(Loan<JointTargets>&& targets) {
    auto* slot = static_cast<State::TargetSlot*>(HandleFactory::contextOf(targets, state_.get()));
    if (slot == nullptr)
        return tl::make_unexpected(TargetFailure(TransportError::kInvalidArgument));
    // Consumed on every outcome; the slot returns when this goes out of scope.
    Loan<JointTargets> consumed(std::move(targets));
    const gsl::span<const JointTarget> view = slot->view.view();
    if (!detail::validTargets(view))
        return tl::make_unexpected(TargetFailure(SetJointTargetError::kInvalidTarget));
    auto result = detail::ServantAccess::apply(*this, view);
    if (!result)
        return tl::make_unexpected(TargetFailure(result.error()));
    return {};
}

tl::expected<Loan<JointStateGroup>, JointControlService::FailureType> JointControlServant::loanStates() {
    auto port = std::atomic_load(&state_->port);
    if (!port)
        return failure(TransportError::kUnavailable);
    return port->loanStates();
}

tl::expected<void, JointControlService::FailureType> JointControlServant::writeStates(Loan<JointStateGroup>&& states) {
    auto port = std::atomic_load(&state_->port);
    if (!port)
        return failure(TransportError::kUnavailable);
    return port->writeStates(std::move(states));
}

tl::expected<void, JointControlService::FailureType> JointControlServant::writeStatuses(
    gsl::span<const JointStatus> statuses) {
    const auto& ids = state_->ids;
    if (statuses.size() != ids.size())
        return failure(TransportError::kInvalidArgument);
    for (size_t i = 0; i < statuses.size(); ++i)
        if (!statuses[i].valid() || statuses[i].jointId != ids[i])
            return failure(TransportError::kInvalidArgument);
    JointStatusGroup group;
    if (!group.statuses.resize(statuses.size()))
        return failure(TransportError::kInvalidArgument);
    std::copy(statuses.begin(), statuses.end(), group.statuses.begin());
    auto& state = *state_;
    detail::OrderedPublisher::FlushOnExit flush(state.publisher);
    std::lock_guard<std::mutex> lock(state.statusMutex);
    group.sequence = ++state.statusSequence;
    group.timestamp = std::chrono::time_point_cast<Timestamp::duration>(std::chrono::steady_clock::now());
    // Device state outlives observation sessions and is replayed to late subscribers.
    state.lastStatus = group;
    // Local views are updated either way; remote readers only with a host.
    state.publisher.enqueue([&state, group] {
        state.statuses.publish(StatusSnapshot::current(group), state.statuses.session());
        if (auto port = std::atomic_load(&state.port))
            (void)port->writeStatuses(group);
    });
    return {};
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

tl::expected<void, SetJointTargetError> ServantAccess::apply(JointControlServant& servant,
                                                             gsl::span<const JointTarget> targets) {
    OrderedPublisher::FlushOnExit flush(servant.state_->publisher);
    std::lock_guard<std::mutex> lock(servant.state_->applyMutex);
    OrderedPublisher::Hold hold(servant.state_->publisher);
    return servant.applyTargets(targets);
}

EnableResult ServantAccess::enable(JointControlServant& servant, gsl::span<const JointId> jointIds) {
    auto ids = resolveJoints(servant.state_->ids, jointIds);
    if (!ids)
        return tl::make_unexpected(Failure<EnableJointError, TransportError>(EnableJointError::kJointNotFound));
    OrderedPublisher::FlushOnExit flush(servant.state_->publisher);
    std::lock_guard<std::mutex> lock(servant.state_->applyMutex);
    OrderedPublisher::Hold hold(servant.state_->publisher);
    auto result = servant.applyEnable(ids->view());
    if (!result)
        return tl::make_unexpected(Failure<EnableJointError, TransportError>(result.error()));
    return {};
}

tl::expected<void, Failure<TransportError>> ServantAccess::disable(JointControlServant& servant,
                                                                   gsl::span<const JointId> jointIds) {
    auto ids = resolveJoints(servant.state_->ids, jointIds);
    if (!ids)
        return failure(TransportError::kInvalidArgument);
    OrderedPublisher::FlushOnExit flush(servant.state_->publisher);
    std::lock_guard<std::mutex> lock(servant.state_->applyMutex);
    OrderedPublisher::Hold hold(servant.state_->publisher);
    servant.applyDisable(ids->view());
    return {};
}

} // namespace detail
} // namespace rosa::hardware::direct
