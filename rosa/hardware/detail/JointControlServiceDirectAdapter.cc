#include "rosa/hardware/detail/JointControlServiceDirectAdapter.h"

#include <rosa/context/detail/AsyncEndpointAdapter.h>
#include <rosa/detail/RemoteStateSource.h>

#include <chrono>
#include <gsl/span>
#include <memory>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

namespace rosa::hardware::detail {
namespace {

// The MCU powers all servo drives on enable/disable; this can take much
// longer than the default low-rate request reply timeout.
constexpr auto kEnableReplyTimeout = ::std::chrono::seconds(5);

template <typename DomainReason, typename DirectReason>
::rosa::Failure<DomainReason, ::rosa::TransportError> mapFailure(
    const ::rosa::Failure<DirectReason, ::rosa::TransportError>& failure) {
    return failure.visit([&failure](auto reason) -> ::rosa::Failure<DomainReason, ::rosa::TransportError> {
        using Reason = decltype(reason);
        if constexpr (::std::is_same_v<Reason, ::rosa::TransportError>) {
            return ::rosa::Failure<DomainReason, ::rosa::TransportError>(reason, failure.code(), failure.message());
        } else {
            return ::rosa::Failure<DomainReason, ::rosa::TransportError>(static_cast<DomainReason>(reason),
                                                                         failure.code(), failure.message());
        }
    });
}

::std::vector<::std::string_view> views(const ::std::vector<::std::string>& ids) {
    ::std::vector<::std::string_view> result;
    result.reserve(ids.size());
    for (const auto& id : ids)
        result.push_back(id);
    return result;
}

::rosa::hardware::JointStatusGroup copyStatuses(const ::rosa::hardware::direct::JointStatusGroup& direct,
                                                const ::std::vector<::std::string>& ids) {
    ::rosa::hardware::JointStatusGroup result;
    result.sequence = direct.sequence;
    result.timestamp = direct.timestamp;
    const auto append = [&result](const ::rosa::hardware::direct::JointStatus& status) {
        result.statuses.push_back(
            {::std::string(status.jointId.view()), status.enabled, status.moving, status.estop, status.fault});
    };
    if (ids.empty()) {
        for (const auto& status : direct.statuses)
            append(status);
    } else {
        for (const auto& id : ids) {
            if (const auto* status = direct.find(id))
                append(*status);
        }
    }
    return result;
}

::rosa::hardware::JointStateGroup copyStates(const ::rosa::hardware::direct::JointStates& direct) {
    ::rosa::hardware::JointStateGroup result;
    result.sequence = direct.sequence;
    result.timestamp = direct.timestamp;
    result.states.reserve(direct.states.size());
    for (const auto& state : direct.states) {
        result.states.push_back({::std::string(state.jointId.view()), state.position, state.velocity.toOptional(),
                                 state.effort.toOptional()});
    }
    return result;
}

using StatusValue = ::rosa::hardware::JointStatusGroup;
using StateValue = ::rosa::hardware::JointStateGroup;
using StreamIssue = ::rosa::Issue<::rosa::TransportError>;

template <typename Value>
struct StreamState {
    ::rosa::detail::RemoteStateSource<Value, StreamIssue> source;
};

struct StatusState final : StreamState<StatusValue> {
    ::rosa::hardware::direct::JointStatusView direct;
    ::rosa::Subscription subscription;
};

struct StatesState final : StreamState<StateValue> {
    ::rosa::direct::Reader<::rosa::hardware::direct::JointStates> reader;
    ::rosa::direct::Listener listener;

    ~StatesState() {
        listener.cancel();
    }
};

StreamIssue issue(const ::rosa::Failure<::rosa::TransportError>& failure) {
    const auto reason = failure.getIf<::rosa::TransportError>();
    return StreamIssue(reason ? reason->get() : ::rosa::TransportError::kUnknown, failure.code(), failure.message());
}

template <typename Value>
::rosa::StateView<Value, StreamIssue> unavailable(const ::rosa::Failure<::rosa::TransportError>& failure) {
    auto state = ::std::make_shared<StreamState<Value>>();
    state->source.onSessionSubscribers([weak = ::std::weak_ptr<StreamState<Value>>(state),
                                        failureIssue = issue(failure)](::std::size_t count, uint64_t token) {
        if (count > 0) {
            if (auto locked = weak.lock())
                locked->source.publish(::rosa::StateSnapshot<Value, StreamIssue>::unavailable(failureIssue), token);
        }
    });
    return state->source.view(state);
}

} // namespace

JointControlServiceDirectAdapter::JointControlServiceDirectAdapter(
    ::std::shared_ptr<::rosa::hardware::direct::JointControlService> direct)
    : direct_(::std::move(direct)) {
}

::async::task<::tl::expected<::std::vector<::std::string>, ::rosa::Failure<::rosa::TransportError>>>
JointControlServiceDirectAdapter::getJointIds() {
    return ::rosa::context::detail::invokeBlocking(
        direct_, [](::rosa::hardware::direct::JointControlService& service) { return service.getJointIds(); });
}

::async::task<::tl::expected<void, ::rosa::Failure<::rosa::hardware::EnableJointError, ::rosa::TransportError>>>
JointControlServiceDirectAdapter::enable(::std::vector<::std::string> jointIds) {
    using Result = ::tl::expected<void, ::rosa::Failure<::rosa::hardware::EnableJointError, ::rosa::TransportError>>;
    return ::rosa::context::detail::invokeBlocking(
        direct_, [jointIds = ::std::move(jointIds)](::rosa::hardware::direct::JointControlService& service) -> Result {
            if (jointIds.empty())
                return {};
            const auto ids = views(jointIds);
            auto result = service.enable(ids, kEnableReplyTimeout);
            if (!result)
                return ::tl::make_unexpected(mapFailure<::rosa::hardware::EnableJointError>(result.error()));
            return {};
        });
}

::async::task<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>> JointControlServiceDirectAdapter::disable(
    ::std::vector<::std::string> jointIds) {
    return ::rosa::context::detail::invokeBlocking(
        direct_, [jointIds = ::std::move(jointIds)](::rosa::hardware::direct::JointControlService& service) {
            if (jointIds.empty())
                return ::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>{};
            const auto ids = views(jointIds);
            return service.disable(ids, kEnableReplyTimeout);
        });
}

::rosa::StateView<StatusValue, StreamIssue> JointControlServiceDirectAdapter::observeStatuses(
    ::std::vector<::std::string> jointIds) {
    const auto ids = views(jointIds);
    auto opened = direct_->observeStatuses(ids);
    if (!opened)
        return unavailable<StatusValue>(opened.error());
    auto state = ::std::make_shared<StatusState>();
    state->direct = ::std::move(*opened);
    const auto publish = [weak = ::std::weak_ptr<StatusState>(state), ids = ::std::move(jointIds)](
                             const ::rosa::hardware::direct::JointStatusView::Snapshot& snapshot, uint64_t token) {
        if (auto locked = weak.lock()) {
            if (snapshot.isCurrent()) {
                locked->source.publish(
                    ::rosa::StateSnapshot<StatusValue, StreamIssue>::current(copyStatuses(snapshot.current(), ids)),
                    token);
            } else if (snapshot.isStale()) {
                locked->source.publish(
                    ::rosa::StateSnapshot<StatusValue, StreamIssue>::stale(
                        copyStatuses(snapshot.staleValue().last(), ids), snapshot.staleValue().issue),
                    token);
            } else {
                locked->source.publish(
                    ::rosa::StateSnapshot<StatusValue, StreamIssue>::unavailable(snapshot.unavailableValue().issue),
                    token);
            }
        }
    };
    state->source.onSessionSubscribers(
        [weak = ::std::weak_ptr<StatusState>(state), publish](::std::size_t count, uint64_t token) {
            if (count > 0) {
                if (auto locked = weak.lock()) {
                    if (auto snapshot = locked->direct.snapshot())
                        publish(*snapshot, token);
                }
            }
        });
    state->subscription = state->direct.observe(
        [weak = ::std::weak_ptr<StatusState>(state), publish](const auto& snapshot) {
            if (auto locked = weak.lock())
                publish(snapshot, locked->source.session());
        },
        [] {});
    return state->source.view(state);
}

::rosa::StateView<StateValue, StreamIssue> JointControlServiceDirectAdapter::observeStates(
    ::std::vector<::std::string> jointIds) {
    const auto ids = views(jointIds);
    auto opened = direct_->observeStates(ids);
    if (!opened)
        return unavailable<StateValue>(opened.error());
    auto state = ::std::make_shared<StatesState>();
    state->reader = ::std::move(*opened);
    auto listened = state->reader.listen(
        [weak =
             ::std::weak_ptr<StatesState>(state)](::rosa::direct::Lease<::rosa::hardware::direct::JointStates> sample) {
            if (auto locked = weak.lock()) {
                locked->source.publish(::rosa::StateSnapshot<StateValue, StreamIssue>::current(copyStates(*sample)),
                                       locked->source.session());
            }
        },
        [weak = ::std::weak_ptr<StatesState>(state)](const ::rosa::Failure<::rosa::TransportError>& failure) {
            if (auto locked = weak.lock())
                locked->source.issue(issue(failure), locked->source.session());
        });
    if (!listened)
        return unavailable<StateValue>(listened.error());
    state->listener = ::std::move(*listened);
    return state->source.view(state);
}

::async::task<::tl::expected<void, ::rosa::Failure<::rosa::hardware::SetJointTargetError, ::rosa::TransportError>>>
JointControlServiceDirectAdapter::setTargets(::std::vector<::rosa::hardware::JointTarget> targets) {
    using Result = ::tl::expected<void, ::rosa::Failure<::rosa::hardware::SetJointTargetError, ::rosa::TransportError>>;
    return ::rosa::context::detail::invokeBlocking(
        direct_, [targets = ::std::move(targets)](::rosa::hardware::direct::JointControlService& service) -> Result {
            if (targets.empty())
                return {};
            if (targets.size() > ::rosa::hardware::direct::kMaxJoints) {
                return ::tl::make_unexpected(
                    ::rosa::Failure<::rosa::hardware::SetJointTargetError, ::rosa::TransportError>(
                        ::rosa::hardware::SetJointTargetError::kInvalidTarget));
            }
            ::std::vector<::rosa::hardware::direct::JointTarget> converted;
            converted.reserve(targets.size());
            for (const auto& target : targets) {
                ::rosa::hardware::direct::JointTarget value;
                if (!value.jointId.assign(target.jointId)) {
                    return ::tl::make_unexpected(
                        ::rosa::Failure<::rosa::hardware::SetJointTargetError, ::rosa::TransportError>(
                            ::rosa::hardware::SetJointTargetError::kInvalidTarget));
                }
                value.position = target.position;
                value.velocity = target.velocity;
                value.effort = target.effort;
                converted.push_back(value);
            }
            auto result = service.setTargets(gsl::span<const ::rosa::hardware::direct::JointTarget>(converted));
            if (!result)
                return ::tl::make_unexpected(mapFailure<::rosa::hardware::SetJointTargetError>(result.error()));
            return {};
        });
}

} // namespace rosa::hardware::detail
