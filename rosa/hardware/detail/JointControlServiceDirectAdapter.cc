#include "rosa/hardware/detail/JointControlServiceDirectAdapter.h"

#include <rosa/context/detail/AsyncEndpointAdapter.h>
#include <rosa/hardware/detail/StatePublisher.h>

#include <algorithm>
#include <chrono>
#include <gsl/span>
#include <memory>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

namespace rosa::hardware::detail {
namespace {

constexpr auto kEnableReplyTimeout = ::std::chrono::seconds(5);

using TransportError = ::rosa::remote::TransportError;
using TransportFailure = ::rosa::ErrorInfo<TransportError>;
using OpError = ::rosa::ErrorSet<::rosa::hardware::JointControlError, TransportError>;
using OpFailure = ::rosa::ErrorInfo<OpError>;

OpFailure mapFailure(const ::rosa::hardware::direct::JointControlFailure& failure) {
    if (const auto reason = failure.getIf<::rosa::hardware::direct::JointControlError>())
        return OpFailure(static_cast<::rosa::hardware::JointControlError>(*reason), failure.code(), failure.message());
    const auto transport = failure.getIf<TransportError>();
    return OpFailure(transport ? *transport : TransportError::kUnknown, failure.code(), failure.message());
}

OpFailure widenTransport(const TransportFailure& failure) {
    const auto transport = failure.getIf<TransportError>();
    return OpFailure(transport ? *transport : TransportError::kUnknown, failure.code(), failure.message());
}

::std::vector<::std::string_view> views(const ::std::vector<::std::string>& ids) {
    ::std::vector<::std::string_view> result;
    result.reserve(ids.size());
    for (const auto& id : ids)
        result.push_back(id);
    return result;
}

::rosa::hardware::JointDescriptor mapJointDescriptor(const ::rosa::hardware::direct::JointDescriptor& src) {
    ::rosa::hardware::JointDescriptor dst;
    dst.jointId = src.jointId;
    dst.jointType = static_cast<::rosa::hardware::JointType>(src.jointType);
    for (auto mode : src.supportedControlModes)
        dst.supportedControlModes.insert(static_cast<::rosa::hardware::JointControlMode>(mode));
    if (src.positionLimits)
        dst.positionLimits =
            ::rosa::hardware::JointPositionLimits{src.positionLimits->minPosition, src.positionLimits->maxPosition};
    dst.maxVelocity = src.maxVelocity;
    dst.maxEffort = src.maxEffort;
    return dst;
}

::rosa::hardware::JointGroupDescriptor mapGroupDescriptor(const ::rosa::hardware::direct::JointGroupDescriptor& src) {
    ::rosa::hardware::JointGroupDescriptor dst;
    dst.groupId = src.groupId;
    dst.defaultWatchdogTimeout = src.defaultWatchdogTimeout;
    dst.joints.reserve(src.joints.size());
    for (const auto& j : src.joints)
        dst.joints.push_back(mapJointDescriptor(j));
    return dst;
}

::rosa::hardware::JointStatesSnapshot copyStates(const ::rosa::hardware::direct::JointStates& direct) {
    ::rosa::hardware::JointStatesSnapshot result;
    result.sequence = direct.sequence;
    result.sampledAt = ::rosa::Uptime(::std::max<int64_t>(0, direct.sampledAt.time_since_epoch().count()));
    result.joints.reserve(direct.joints.size());
    for (const auto& state : direct.joints) {
        ::rosa::hardware::JointState item;
        item.jointId = ::std::string(state.jointId.view());
        item.driveState = static_cast<::rosa::hardware::JointDriveState>(state.driveState);
        item.moving = state.moving;
        if (state.activeControlMode.hasValue())
            item.activeControlMode = static_cast<::rosa::hardware::JointControlMode>(state.activeControlMode.value());
        item.homingState = static_cast<::rosa::hardware::JointHomingState>(state.homingState);
        item.position = state.position;
        item.velocity = state.velocity.toOptional();
        item.effort = state.effort.toOptional();
        result.joints.push_back(::std::move(item));
    }
    return result;
}

struct StatesState {
    ::rosa::hardware::detail::StatePublisher<::rosa::hardware::JointStatesSnapshot, OpError> source;
    ::rosa::hardware::direct::Reader<::rosa::hardware::direct::JointStates> reader;
    ::rosa::hardware::direct::Listener listener;

    ~StatesState() {
        listener.cancel();
    }
};

::rosa::StateView<::rosa::hardware::JointStatesSnapshot, OpError> unavailableStates(const OpFailure& failure) {
    auto state = ::std::make_shared<StatesState>();
    state->source.invalidate(failure);
    return state->source.view(state);
}

} // namespace

JointControlServiceDirectAdapter::JointControlServiceDirectAdapter(
    ::std::shared_ptr<::rosa::hardware::direct::JointControlService> direct)
    : direct_(::std::move(direct)) {
}

::async::task<::tl::expected<::std::vector<::rosa::hardware::JointDescriptor>, TransportFailure>>
JointControlServiceDirectAdapter::listJointDescriptors() const {
    using Result = ::tl::expected<::std::vector<::rosa::hardware::JointDescriptor>, TransportFailure>;
    return ::rosa::context::detail::invokeBlocking(
        direct_, [](const ::rosa::hardware::direct::JointControlService& service) -> Result {
            auto res = service.listJointDescriptors();
            if (!res)
                return ::tl::make_unexpected(res.error());
            ::std::vector<::rosa::hardware::JointDescriptor> out;
            out.reserve(res->size());
            for (const auto& j : *res)
                out.push_back(mapJointDescriptor(j));
            return out;
        });
}

::async::task<::tl::expected<::tl::optional<::rosa::hardware::JointDescriptor>, TransportFailure>>
JointControlServiceDirectAdapter::queryJointDescriptor(::rosa::hardware::JointId jointId) const {
    using Result = ::tl::expected<::tl::optional<::rosa::hardware::JointDescriptor>, TransportFailure>;
    return ::rosa::context::detail::invokeBlocking(
        direct_,
        [jointId = ::std::move(jointId)](const ::rosa::hardware::direct::JointControlService& service) -> Result {
            auto res = service.queryJointDescriptor(jointId);
            if (!res)
                return ::tl::make_unexpected(res.error());
            ::tl::optional<::rosa::hardware::JointDescriptor> out;
            if (*res)
                out = mapJointDescriptor(**res);
            return out;
        });
}

::async::task<::tl::expected<::std::vector<::rosa::hardware::JointGroupDescriptor>, TransportFailure>>
JointControlServiceDirectAdapter::listGroupDescriptors() const {
    using Result = ::tl::expected<::std::vector<::rosa::hardware::JointGroupDescriptor>, TransportFailure>;
    return ::rosa::context::detail::invokeBlocking(
        direct_, [](const ::rosa::hardware::direct::JointControlService& service) -> Result {
            auto res = service.listGroupDescriptors();
            if (!res)
                return ::tl::make_unexpected(res.error());
            ::std::vector<::rosa::hardware::JointGroupDescriptor> out;
            out.reserve(res->size());
            for (const auto& g : *res)
                out.push_back(mapGroupDescriptor(g));
            return out;
        });
}

::async::task<::tl::expected<::tl::optional<::rosa::hardware::JointGroupDescriptor>, TransportFailure>>
JointControlServiceDirectAdapter::queryGroupDescriptor(::rosa::hardware::JointGroupId groupId) const {
    using Result = ::tl::expected<::tl::optional<::rosa::hardware::JointGroupDescriptor>, TransportFailure>;
    return ::rosa::context::detail::invokeBlocking(
        direct_,
        [groupId = ::std::move(groupId)](const ::rosa::hardware::direct::JointControlService& service) -> Result {
            auto res = service.queryGroupDescriptor(groupId);
            if (!res)
                return ::tl::make_unexpected(res.error());
            ::tl::optional<::rosa::hardware::JointGroupDescriptor> out;
            if (*res)
                out = mapGroupDescriptor(**res);
            return out;
        });
}

::async::task<::tl::expected<void, OpFailure>> JointControlServiceDirectAdapter::enable(
    ::std::vector<::rosa::hardware::JointId> jointIds) {
    using Result = ::tl::expected<void, OpFailure>;
    return ::rosa::context::detail::invokeBlocking(
        direct_, [jointIds = ::std::move(jointIds)](::rosa::hardware::direct::JointControlService& service) -> Result {
            if (jointIds.empty())
                return {};
            const auto ids = views(jointIds);
            auto result = service.enable(ids, kEnableReplyTimeout);
            if (!result)
                return ::tl::make_unexpected(mapFailure(result.error()));
            return {};
        });
}

::async::task<::tl::expected<void, OpFailure>> JointControlServiceDirectAdapter::disable(
    ::std::vector<::rosa::hardware::JointId> jointIds) {
    using Result = ::tl::expected<void, OpFailure>;
    return ::rosa::context::detail::invokeBlocking(
        direct_, [jointIds = ::std::move(jointIds)](::rosa::hardware::direct::JointControlService& service) -> Result {
            if (jointIds.empty())
                return {};
            const auto ids = views(jointIds);
            auto result = service.disable(ids, kEnableReplyTimeout);
            if (!result)
                return ::tl::make_unexpected(mapFailure(result.error()));
            return {};
        });
}

::async::task<::tl::expected<void, OpFailure>> JointControlServiceDirectAdapter::stopControlled(
    ::std::vector<::rosa::hardware::JointId> jointIds) {
    using Result = ::tl::expected<void, OpFailure>;
    return ::rosa::context::detail::invokeBlocking(
        direct_, [jointIds = ::std::move(jointIds)](::rosa::hardware::direct::JointControlService& service) -> Result {
            if (jointIds.empty())
                return {};
            const auto ids = views(jointIds);
            auto result = service.stopControlled(ids, kEnableReplyTimeout);
            if (!result)
                return ::tl::make_unexpected(mapFailure(result.error()));
            return {};
        });
}

::rosa::StateView<::rosa::hardware::JointStatesSnapshot, OpError> JointControlServiceDirectAdapter::observeJointStates(
    ::std::vector<::rosa::hardware::JointId> jointIds) const {
    const auto ids = views(jointIds);
    auto opened = direct_->observeJointStates(ids);
    if (!opened)
        return unavailableStates(mapFailure(opened.error()));
    auto state = ::std::make_shared<StatesState>();
    state->reader = ::std::move(*opened);
    auto listened = state->reader.listen(
        [weak =
             ::std::weak_ptr<StatesState>(state)](::rosa::direct::Lease<::rosa::hardware::direct::JointStates> sample) {
            if (auto locked = weak.lock()) {
                locked->source.publish(::rosa::StateSnapshot<::rosa::hardware::JointStatesSnapshot, OpError>::current(
                    copyStates(*sample)));
            }
        },
        [weak = ::std::weak_ptr<StatesState>(state)](const TransportFailure& failure) {
            if (auto locked = weak.lock())
                locked->source.reportFault(widenTransport(failure));
        });
    if (!listened)
        return unavailableStates(widenTransport(listened.error()));
    state->listener = ::std::move(*listened);
    return state->source.view(state);
}

::async::task<::tl::expected<void, OpFailure>> JointControlServiceDirectAdapter::setTargets(
    ::std::vector<::rosa::hardware::JointTarget> targets, ::tl::optional<::std::chrono::nanoseconds> watchdogTimeout) {
    using Result = ::tl::expected<void, OpFailure>;
    return ::rosa::context::detail::invokeBlocking(
        direct_,
        [targets = ::std::move(targets),
         watchdogTimeout](::rosa::hardware::direct::JointControlService& service) -> Result {
            if (targets.empty())
                return {};
            if (targets.size() > ::rosa::hardware::direct::kMaxJoints)
                return ::tl::make_unexpected(OpFailure(::rosa::hardware::JointControlError::kInvalidTarget));
            ::std::vector<::rosa::hardware::direct::JointTarget> converted;
            converted.reserve(targets.size());
            for (const auto& target : targets) {
                ::rosa::hardware::direct::JointTarget value;
                if (!value.jointId.tryAssign(target.jointId))
                    return ::tl::make_unexpected(OpFailure(::rosa::hardware::JointControlError::kInvalidTarget));
                value.mode = static_cast<::rosa::hardware::direct::JointControlMode>(target.mode);
                value.position = target.position;
                value.velocity = target.velocity;
                value.effort = target.effort;
                converted.push_back(value);
            }
            auto result =
                service.setTargets(gsl::span<const ::rosa::hardware::direct::JointTarget>(converted), watchdogTimeout);
            if (!result)
                return ::tl::make_unexpected(mapFailure(result.error()));
            return {};
        });
}

} // namespace rosa::hardware::detail
