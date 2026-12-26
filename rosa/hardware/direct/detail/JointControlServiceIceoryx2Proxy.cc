#include "rosa/hardware/direct/detail/JointControlServiceIceoryx2Proxy.h"

#include <atomic>
#include <cmath>
#include <cstring>
#include <mutex>
#include <utility>

#include "rosa/direct/Payload.h"
#include "rosa/direct/Rpc.h"
#include "rosa/hardware/detail/JointControlServiceGatewayProxy.h"
#include "rosa/hardware/direct/DirectChannel.h"
#include "rosa/hardware/direct/detail/DirectRuntime.h"
#include "rosa/hardware/direct/detail/Iceoryx2Devices.h"
#include "rosa/hardware/direct/detail/Iceoryx2Protocol.h"
#include "rosa/hardware/direct/detail/Iceoryx2Requests.h"
#include "rosa/hardware/direct/detail/Iceoryx2Streams.h"
#include "rosa/hardware/direct/detail/WireValues.h"

namespace rosa::hardware::direct::detail {
namespace {

using ::rosa::hardware::direct::Loan;
using ::rosa::hardware::direct::Reader;
using ::rosa::remote::TransportError;
using TransportFailure = ::rosa::ErrorInfo<TransportError>;
using TargetPayload = ::rosa::direct::Framed<JointTargetsHeader, JointTarget>;
using TargetRequest = ::rosa::direct::RequestLoan<TargetPayload, ::rosa::direct::Fixed<Reply>>;

constexpr uint8_t kModePosition = 1u << 0;
constexpr uint8_t kModeVelocity = 1u << 1;
constexpr uint8_t kModeEffort = 1u << 2;
constexpr uint8_t kAllModes = kModePosition | kModeVelocity | kModeEffort;

struct JointServiceInfo {
    std::vector<JointDescriptor> joints;
    std::vector<JointGroupDescriptor> groups;
    std::vector<std::string> jointIds;
};

tl::optional<JointServiceInfo> fromServiceInfoWire(const JointServiceInfoWire& wire) {
    if (!wire.joints.isValid() || !wire.groups.isValid() || wire.joints.empty())
        return tl::nullopt;
    JointServiceInfo info;
    info.joints.reserve(wire.joints.size());
    info.jointIds.reserve(wire.joints.size());
    for (const auto& jw : wire.joints.view()) {
        if (!jw.jointId.isValid() || jw.jointId.empty() || !knownEnumerator(jw.jointType) ||
            (jw.supportedModesMask & ~kAllModes) != 0 || !jw.positionLimits.isValid() ||
            !std::isfinite(jw.maxVelocity) || !std::isfinite(jw.maxEffort))
            return tl::nullopt;
        JointDescriptor jd;
        jd.jointId = std::string(jw.jointId.view());
        jd.jointType = jw.jointType;
        if (jw.supportedModesMask & kModePosition)
            jd.supportedControlModes.insert(JointControlMode::kPosition);
        if (jw.supportedModesMask & kModeVelocity)
            jd.supportedControlModes.insert(JointControlMode::kVelocity);
        if (jw.supportedModesMask & kModeEffort)
            jd.supportedControlModes.insert(JointControlMode::kEffort);
        jd.positionLimits = jw.positionLimits.toOptional();
        jd.maxVelocity = jw.maxVelocity;
        jd.maxEffort = jw.maxEffort;
        info.jointIds.push_back(jd.jointId);
        info.joints.push_back(std::move(jd));
    }
    info.groups.reserve(wire.groups.size());
    for (const auto& gw : wire.groups.view()) {
        if (!gw.groupId.isValid() || gw.groupId.empty() || gw.defaultWatchdogTimeoutNs <= 0 ||
            !gw.memberIndices.isValid())
            return tl::nullopt;
        JointGroupDescriptor gd;
        gd.groupId = std::string(gw.groupId.view());
        gd.defaultWatchdogTimeout = std::chrono::nanoseconds(gw.defaultWatchdogTimeoutNs);
        for (uint8_t idx : gw.memberIndices.view()) {
            if (idx >= info.joints.size())
                return tl::nullopt;
            gd.joints.push_back(info.joints[idx]);
        }
        info.groups.push_back(std::move(gd));
    }
    return info;
}

tl::optional<std::chrono::nanoseconds> replyWait(tl::optional<std::chrono::nanoseconds> timeout,
                                                 std::chrono::milliseconds replyTimeout) {
    if (!timeout)
        return tl::nullopt;
    return *timeout + replyTimeout;
}

struct Connection {
    RequestSession session;
    std::unique_ptr<FramedRequestClient<JointTargetsHeader, JointTarget, Reply>> setTargets;
    std::unique_ptr<RequestClient<JointIds, Reply>> enable;
    std::unique_ptr<RequestClient<JointIds, Reply>> disable;
    std::unique_ptr<RequestClient<JointIds, Reply>> stopControlled;
};

class RemoteTargetsLoan final : public LoanConcept<JointTargets> {
   public:
    RemoteTargetsLoan(std::shared_ptr<Connection> connection, TargetRequest request, const void* owner)
        : connection_(std::move(connection)), request_(std::move(request)), owner_(owner) {
        JointTargetsBinder::bind(view_, request_->elements());
    }
    JointTargets* value() noexcept override {
        return &view_;
    }
    const void* owner() const noexcept override {
        return owner_;
    }
    tl::expected<void, FailureType> commit() override {
        return {};
    }

    std::shared_ptr<Connection> connection_;
    tl::optional<TargetRequest> request_;
    JointTargets view_;
    const void* owner_;
};

tl::optional<JointIds> toJointIds(gsl::span<const std::string_view> ids) {
    JointIds converted;
    for (const auto& id : ids) {
        JointId value;
        if (id.empty() || !value.tryAssign(id) || !converted.tryPushBack(value))
            return tl::nullopt;
    }
    return converted;
}

JointControlService::OpFailureType mapTransport(const TransportFailure& err) {
    return JointControlService::OpFailureType(transportReason(err), err.code(), err.message());
}

} // namespace

struct JointControlServiceIceoryx2Proxy::Impl {
    Impl(std::string device, JointControlProxyOptions opts)
        : deviceId(std::move(device)),
          options(opts),
          infos([this](std::string_view) { return openIceoryx2JointInfo(deviceId); },
                [](const JointServiceInfoWire& wire, std::string_view) { return fromServiceInfoWire(wire); },
                opts.replyTimeout) {
    }

    tl::expected<std::shared_ptr<Connection>, TransportFailure> connect() {
        std::lock_guard<std::mutex> lock(connectMutex);
        if (connection)
            return connection;
        auto next = std::make_shared<Connection>();
        if (auto opened = next->session.open(::rosa::hardware::kJointControlServiceServiceName); !opened)
            return tl::make_unexpected(opened.error());
        auto setTargets =
            next->session.openClient<TargetPayload, Reply>(jointSetTargetsName(deviceId), kJointSetTargets.name);
        if (!setTargets)
            return tl::make_unexpected(setTargets.error());
        auto enable = next->session.openClient<JointIds, Reply>(jointEnableName(deviceId), kJointEnable.name);
        if (!enable)
            return tl::make_unexpected(enable.error());
        auto disable = next->session.openClient<JointIds, Reply>(jointDisableName(deviceId), kJointDisable.name);
        if (!disable)
            return tl::make_unexpected(disable.error());
        auto stopControlled =
            next->session.openClient<JointIds, Reply>(jointStopControlledName(deviceId), kJointStopControlled.name);
        if (!stopControlled)
            return tl::make_unexpected(stopControlled.error());
        next->setTargets = std::move(*setTargets);
        next->enable = std::move(*enable);
        next->disable = std::move(*disable);
        next->stopControlled = std::move(*stopControlled);
        connection = next;
        return next;
    }

    void disconnect(const std::shared_ptr<Connection>& stale) {
        std::lock_guard<std::mutex> lock(connectMutex);
        if (connection == stale)
            connection.reset();
        infos.forget(deviceId);
    }

    template <class Payload, class Response, class OnReply>
    auto request(std::unique_ptr<RequestClient<Payload, Response>> Connection::* client, const Payload& payload,
                 OnReply onReply, tl::optional<std::chrono::nanoseconds> timeout = tl::nullopt)
        -> tl::expected<decltype(onReply(std::declval<const Response&>())), TransportFailure> {
        auto conn = connect();
        if (!conn)
            return tl::make_unexpected(conn.error());
        std::lock_guard<std::mutex> lock(callMutex);
        return (*conn)->session.request(*((**conn).*client), payload, timeout.value_or(options.replyTimeout),
                                        std::move(onReply), [this, &conn] { disconnect(*conn); });
    }

    template <class Response, class OnReply>
    auto call(const std::shared_ptr<Connection>& conn, TargetRequest&& request, OnReply onReply) {
        std::lock_guard<std::mutex> lock(callMutex);
        const auto it = conn->session.methodNames.find(conn->setTargets.get());
        const ShmMethodInfo* method =
            (::rosa::detail::rpcInterceptionEnabled() && it != conn->session.methodNames.end()) ? &it->second : nullptr;
        return conn->session.call<Response>(
            std::move(request), options.replyTimeout, std::move(onReply), [this, &conn] { disconnect(conn); }, method);
    }

    tl::expected<JointServiceInfo, TransportFailure> readInfo() {
        auto info = infos.read(deviceId);
        if (!info)
            return tl::make_unexpected(info.error());
        if (!*info)
            return transportFailure(TransportError::kDisconnected);
        return std::move(**info);
    }

    const std::string deviceId;
    const JointControlProxyOptions options;
    DeviceInfos<JointServiceInfoWire, JointServiceInfo> infos;
    std::mutex connectMutex;
    std::shared_ptr<Connection> connection;
    std::mutex callMutex;
};

JointControlServiceIceoryx2Proxy::JointControlServiceIceoryx2Proxy(std::string deviceId,
                                                                   JointControlProxyOptions options)
    : impl_(std::make_shared<Impl>(std::move(deviceId), options)) {
}

JointControlServiceIceoryx2Proxy::~JointControlServiceIceoryx2Proxy() = default;

tl::expected<std::vector<JointDescriptor>, JointControlService::FailureType>
JointControlServiceIceoryx2Proxy::listJointDescriptors() const {
    auto info = impl_->readInfo();
    if (!info)
        return tl::make_unexpected(info.error());
    return std::move(info->joints);
}

tl::expected<tl::optional<JointDescriptor>, JointControlService::FailureType>
JointControlServiceIceoryx2Proxy::queryJointDescriptor(std::string_view jointId) const {
    if (jointId.empty() || jointId.size() > kMaxJointIdLength)
        return transportFailure(TransportError::kProtocol);
    auto info = impl_->readInfo();
    if (!info)
        return tl::make_unexpected(info.error());
    for (auto& joint : info->joints)
        if (joint.jointId == jointId)
            return tl::optional<JointDescriptor>(std::move(joint));
    return tl::optional<JointDescriptor>{};
}

tl::expected<std::vector<JointGroupDescriptor>, JointControlService::FailureType>
JointControlServiceIceoryx2Proxy::listGroupDescriptors() const {
    auto info = impl_->readInfo();
    if (!info)
        return tl::make_unexpected(info.error());
    return std::move(info->groups);
}

tl::expected<tl::optional<JointGroupDescriptor>, JointControlService::FailureType>
JointControlServiceIceoryx2Proxy::queryGroupDescriptor(std::string_view groupId) const {
    if (groupId.empty() || groupId.size() > kMaxJointGroupIdLength)
        return transportFailure(TransportError::kProtocol);
    auto info = impl_->readInfo();
    if (!info)
        return tl::make_unexpected(info.error());
    for (auto& group : info->groups)
        if (group.groupId == groupId)
            return tl::optional<JointGroupDescriptor>(std::move(group));
    return tl::optional<JointGroupDescriptor>{};
}

JointControlResult JointControlServiceIceoryx2Proxy::enable(gsl::span<const std::string_view> jointIds,
                                                            tl::optional<std::chrono::nanoseconds> replyTimeout) {
    if (jointIds.empty())
        return {};
    auto ids = toJointIds(jointIds);
    if (!ids)
        return tl::make_unexpected(OpFailureType(JointControlError::kJointNotFound));
    auto result = impl_->request(
        &Connection::enable, *ids, [](const Reply& reply) { return resultOf<JointControlError>(reply); },
        replyWait(replyTimeout, impl_->options.replyTimeout));
    if (!result)
        return tl::make_unexpected(mapTransport(result.error()));
    return *result;
}

JointControlResult JointControlServiceIceoryx2Proxy::disable(gsl::span<const std::string_view> jointIds,
                                                             tl::optional<std::chrono::nanoseconds> replyTimeout) {
    if (jointIds.empty())
        return {};
    auto ids = toJointIds(jointIds);
    if (!ids)
        return tl::make_unexpected(OpFailureType(JointControlError::kJointNotFound));
    auto result = impl_->request(
        &Connection::disable, *ids, [](const Reply& reply) { return resultOf<JointControlError>(reply); },
        replyWait(replyTimeout, impl_->options.replyTimeout));
    if (!result)
        return tl::make_unexpected(mapTransport(result.error()));
    return *result;
}

JointControlResult JointControlServiceIceoryx2Proxy::stopControlled(
    gsl::span<const std::string_view> jointIds, tl::optional<std::chrono::nanoseconds> replyTimeout) {
    if (jointIds.empty())
        return {};
    auto ids = toJointIds(jointIds);
    if (!ids)
        return tl::make_unexpected(OpFailureType(JointControlError::kJointNotFound));
    auto result = impl_->request(
        &Connection::stopControlled, *ids, [](const Reply& reply) { return resultOf<JointControlError>(reply); },
        replyWait(replyTimeout, impl_->options.replyTimeout));
    if (!result)
        return tl::make_unexpected(mapTransport(result.error()));
    return *result;
}

tl::expected<Reader<JointStates>, JointControlService::OpFailureType>
JointControlServiceIceoryx2Proxy::observeJointStates(gsl::span<const std::string_view> jointIds) const {
    if (!validJointIds(jointIds))
        return tl::make_unexpected(OpFailureType(JointControlError::kJointNotFound));
    auto info = impl_->infos.present(impl_->deviceId);
    if (!info)
        return tl::make_unexpected(mapTransport(info.error()));
    auto selection = selectJoints(info->jointIds, jointIds);
    if (!selection)
        return tl::make_unexpected(OpFailureType(JointControlError::kJointNotFound));
    auto reader = openIceoryx2JointStates(impl_->deviceId, std::move(selection));
    if (!reader) {
        if (transportReason(reader.error()) == TransportError::kDisconnected)
            impl_->infos.forget(impl_->deviceId);
        return tl::make_unexpected(mapTransport(reader.error()));
    }
    return std::move(*reader);
}

tl::expected<Loan<JointTargets>, JointControlService::FailureType> JointControlServiceIceoryx2Proxy::loanTargets(
    size_t count) {
    if (count == 0 || count > kMaxJoints)
        return transportFailure(TransportError::kProtocol);
    auto conn = impl_->connect();
    if (!conn)
        return tl::make_unexpected(conn.error());
    auto request = (*conn)->setTargets->loanRequest(count);
    if (!request) {
        const auto reason = request.error().reason();
        if (reason == ::rosa::direct::ErrorReason::kPeerUnavailable ||
            reason == ::rosa::direct::ErrorReason::kChannelClosed) {
            impl_->disconnect(*conn);
        }
        return tl::make_unexpected(mapDirectError(request.error()));
    }
    return DirectChannelAccess::makeLoan<JointTargets>(
        std::make_unique<RemoteTargetsLoan>(*conn, std::move(*request), impl_.get()));
}

JointControlResult JointControlServiceIceoryx2Proxy::setTargets(Loan<JointTargets>&& targets) {
    if (!DirectChannelAccess::ownedBy(targets, impl_.get()))
        return tl::make_unexpected(OpFailureType(TransportError::kProtocol));
    Loan<JointTargets> consumed(std::move(targets));
    auto* slot = static_cast<RemoteTargetsLoan*>(DirectChannelAccess::storageOf(consumed));
    if (slot == nullptr || !slot->request_)
        return tl::make_unexpected(OpFailureType(TransportError::kProtocol));
    auto conn = slot->connection_;
    auto request = std::move(*slot->request_);
    slot->request_.reset();
    const auto wd = slot->view_.watchdogTimeout;
    const size_t count = slot->view_.targets().size();
    const bool valid = count == 0 || validTargets(slot->view_.targets());
    consumed = Loan<JointTargets>{};
    if (count == 0)
        return {};
    if (wd && *wd <= std::chrono::nanoseconds::zero())
        return tl::make_unexpected(OpFailureType(JointControlError::kInvalidWatchdogTimeout));
    if (!valid)
        return tl::make_unexpected(OpFailureType(JointControlError::kInvalidTarget));
    request->header().watchdogTimeoutNs.reset();
    if (wd)
        request->header().watchdogTimeoutNs = wd->count();
    auto result = impl_->call<Reply>(conn, std::move(request),
                                     [](const Reply& reply) { return resultOf<JointControlError>(reply); });
    if (!result)
        return tl::make_unexpected(mapTransport(result.error()));
    return *result;
}

} // namespace rosa::hardware::direct::detail
