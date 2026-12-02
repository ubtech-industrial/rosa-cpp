#include "rosa/hardware/direct/detail/JointControlServiceIceoryx2Proxy.h"

#include <atomic>
#include <cstring>
#include <iox2/iceoryx2.hpp>
#include <mutex>
#include <utility>

#include "rosa/detail/RemoteStateSource.h"
#include "rosa/direct/detail/HandleFactory.h"
#include "rosa/direct/detail/Iceoryx2Reader.h"
#include "rosa/hardware/detail/JointControlServiceGatewayProxy.h"
#include "rosa/hardware/direct/detail/Iceoryx2Protocol.h"
#include "rosa/hardware/direct/detail/Iceoryx2Requests.h"
#include "rosa/hardware/direct/detail/Iceoryx2Streams.h"

namespace rosa::hardware::direct::detail {
namespace {

using ::rosa::direct::Loan;
using ::rosa::direct::Reader;
using ::rosa::direct::detail::HandleFactory;
using ::rosa::direct::detail::Iceoryx2Node;
using TransportFailure = Failure<TransportError>;
using TargetFailure = Failure<SetJointTargetError, TransportError>;
using EnableFailure = Failure<EnableJointError, TransportError>;
using TargetPayload = ::iox2::bb::Slice<JointTarget>;
using TargetRequest = ::iox2::RequestMut<kIceoryx2Ipc, TargetPayload, RequestHeader, Reply, void>;

// nullopt (the default reply timeout) unless the caller widened it for this
// call alone; see JointControlService::enable.
tl::optional<std::chrono::nanoseconds> replyWait(tl::optional<std::chrono::nanoseconds> timeout,
                                                 std::chrono::milliseconds replyTimeout) {
    if (!timeout)
        return tl::nullopt;
    return *timeout + replyTimeout;
}

// The persistent request path: one client per method on one session.
// Rebuilt only after the host disappears.
struct Connection {
    RequestSession session;
    std::unique_ptr<RequestClient<TargetPayload, Reply>> setTargets;
    std::unique_ptr<RequestClient<NoArguments, JointIdsReply>> getJointIds;
    std::unique_ptr<RequestClient<JointIds, Reply>> enable;
    std::unique_ptr<RequestClient<JointIds, Reply>> disable;
    // Requests loaned from setTargets; see kMaxLoansPerClient.
    std::atomic<uint64_t> targetLoans{0};
};

// One counted setTargets loan, given back once its request is sent or dropped.
struct ReturnLoan {
    void operator()(std::atomic<uint64_t>* loans) const noexcept {
        loans->fetch_sub(1);
    }
};
using LoanPlace = std::unique_ptr<std::atomic<uint64_t>, ReturnLoan>;

using StatusIssue = ::rosa::Issue<TransportError>;
using StatusSnapshot = ::rosa::StateSnapshot<JointStatusGroup, StatusIssue>;

// One listening per proxy feeds every status view it handed out; views keep it
// alive, so it stops with the last of them. Members are destroyed in reverse
// order: the listener is cancelled before the source it publishes to.
struct StatusFeed {
    ::rosa::detail::RemoteStateSource<JointStatusGroup, StatusIssue> source;
    Reader<JointStatusGroup> reader;
    ::rosa::direct::Listener listener;
};

// Members are destroyed in reverse order: the request before its place.
struct TargetSlot {
    std::shared_ptr<Connection> connection;
    LoanPlace place;
    tl::optional<TargetRequest> request;
    JointTargets view;
};

// nullopt when an id cannot be a device joint id or there are too many.
tl::optional<JointIds> toJointIds(gsl::span<const std::string_view> ids) {
    JointIds converted;
    for (const auto& id : ids) {
        JointId value;
        if (!value.assign(id) || !converted.push_back(value))
            return tl::nullopt;
    }
    return converted;
}

} // namespace

struct JointControlServiceIceoryx2Proxy::Impl {
    Impl(std::string device, JointControlProxyOptions opts) : deviceId(std::move(device)), options(opts) {
    }

    tl::expected<std::shared_ptr<Connection>, TransportFailure> connect() {
        std::lock_guard<std::mutex> lock(connectMutex);
        if (connection)
            return connection;
        auto next = std::make_shared<Connection>();
        auto opened = next->session.open(::rosa::hardware::kJointControlServiceServiceName);
        if (!opened)
            return tl::make_unexpected(opened.error());
        auto setTargets = next->session.openClient<TargetPayload, Reply>(jointSetTargetsName(deviceId), kMaxJoints,
                                                                         kJointSetTargets.name);
        if (!setTargets)
            return tl::make_unexpected(setTargets.error());
        auto getJointIds = next->session.openClient<NoArguments, JointIdsReply>(jointGetJointIdsName(deviceId), 1,
                                                                                kJointGetJointIds.name);
        if (!getJointIds)
            return tl::make_unexpected(getJointIds.error());
        auto enable = next->session.openClient<JointIds, Reply>(jointEnableName(deviceId), 1, kJointEnable.name);
        if (!enable)
            return tl::make_unexpected(enable.error());
        auto disable = next->session.openClient<JointIds, Reply>(jointDisableName(deviceId), 1, kJointDisable.name);
        if (!disable)
            return tl::make_unexpected(disable.error());
        next->setTargets = std::move(*setTargets);
        next->getJointIds = std::move(*getJointIds);
        next->enable = std::move(*enable);
        next->disable = std::move(*disable);
        auto ready = next->session.openRequestReady(jointRequestsReadyName(deviceId));
        if (!ready)
            return tl::make_unexpected(ready.error());
        connection = next;
        return next;
    }

    void disconnect(const std::shared_ptr<Connection>& stale) {
        std::lock_guard<std::mutex> lock(connectMutex);
        if (connection == stale)
            connection.reset();
    }

    // Sends a low-rate request whose payload is copied in, and maps its reply.
    // timeout defaults to replyTimeout; a call that may legitimately take
    // longer (enable/disable) can widen it for just that call.
    template <class Payload, class Response, class OnReply>
    auto request(std::unique_ptr<RequestClient<Payload, Response>> Connection::* client, const Payload& payload,
                 OnReply onReply, tl::optional<std::chrono::nanoseconds> timeout = tl::nullopt)
        -> tl::expected<decltype(onReply(std::declval<const Response&>())), TransportFailure> {
        auto connection = connect();
        if (!connection)
            return tl::make_unexpected(connection.error());
        std::lock_guard<std::mutex> lock(callMutex);
        return (*connection)
            ->session.request(*((**connection).*client), payload, timeout.value_or(options.replyTimeout),
                              std::move(onReply), [this, &connection] { disconnect(*connection); });
    }

    // Sends one addressed request. Serialized, because one reply listener
    // serves every call of this proxy.
    template <class Response, class Request, class OnReply>
    auto call(const std::shared_ptr<Connection>& connection, Request request, OnReply onReply) {
        std::lock_guard<std::mutex> lock(callMutex);
        return connection->session.call<Response>(
            std::move(request), options.replyTimeout, std::move(onReply),
            [this, &connection] { disconnect(connection); },
            ::rosa::detail::rpcInterceptionEnabled() ? &connection->session.methodNames.at(connection->setTargets.get())
                                                     : nullptr);
    }

    // Queries the device's joint list.
    tl::expected<std::vector<std::string>, TransportFailure> describe() {
        auto ids = request(&Connection::getJointIds, NoArguments{},
                           [](const JointIdsReply& reply) -> tl::expected<std::vector<std::string>, TransportFailure> {
                               if (reply.transportError != 0)
                                   return transportFailure(replyTransportError(reply.transportError));
                               std::vector<std::string> result;
                               for (const auto& id : reply.jointIds)
                                   result.emplace_back(id.view());
                               return result;
                           });
        if (!ids)
            return tl::make_unexpected(ids.error());
        if (*ids && (*ids)->empty())
            return transportFailure(TransportError::kUnavailable);
        return std::move(*ids);
    }

    static void releaseTargets(void* raw, JointTargets*, bool) noexcept {
        delete static_cast<TargetSlot*>(raw);
    }

    // The shared status feed, opened on demand.
    tl::expected<std::shared_ptr<StatusFeed>, TransportFailure> statusFeed() {
        std::lock_guard<std::mutex> lock(feedMutex);
        if (auto current = feed.lock())
            return current;
        auto reader = openIceoryx2JointStatuses(deviceId);
        if (!reader)
            return tl::make_unexpected(reader.error());
        auto next = std::make_shared<StatusFeed>();
        next->reader = std::move(*reader);
        auto* source = &next->source;
        auto listener = next->reader.listen(
            // Shared memory is read once into a private copy, which is what is
            // checked and published: a peer rewriting the group afterwards
            // cannot slip invalid bytes, such as a bool that is not 0 or 1, past it.
            [source](::rosa::direct::Lease<JointStatusGroup> shared) {
                JointStatusGroup local;
                std::memcpy(static_cast<void*>(&local), shared.get(), sizeof(local));
                if (!local.valid()) {
                    source->issue(StatusIssue(TransportError::kInvalidArgument), source->session());
                    return;
                }
                source->publish(StatusSnapshot::current(local), source->session());
            },
            // Keeps the last group, marked stale with the reason, until the device writes again.
            [source](const TransportFailure& failure) {
                source->issue(StatusIssue(transportReason(failure)), source->session());
            });
        if (!listener)
            return tl::make_unexpected(listener.error());
        next->listener = std::move(*listener);
        feed = next;
        return next;
    }

    const std::string deviceId;
    const JointControlProxyOptions options;
    std::mutex feedMutex;
    std::weak_ptr<StatusFeed> feed;
    std::mutex connectMutex;
    std::shared_ptr<Connection> connection;
    std::mutex callMutex;
};

JointControlServiceIceoryx2Proxy::JointControlServiceIceoryx2Proxy(std::string deviceId,
                                                                   JointControlProxyOptions options)
    : impl_(std::make_shared<Impl>(std::move(deviceId), options)) {
}
JointControlServiceIceoryx2Proxy::~JointControlServiceIceoryx2Proxy() = default;

tl::expected<std::vector<std::string>, JointControlService::FailureType>
JointControlServiceIceoryx2Proxy::getJointIds() {
    return impl_->describe();
}

EnableResult JointControlServiceIceoryx2Proxy::enable(gsl::span<const std::string_view> jointIds,
                                                      tl::optional<std::chrono::nanoseconds> timeout) {
    auto ids = toJointIds(jointIds);
    if (!ids)
        return tl::make_unexpected(EnableFailure(EnableJointError::kJointNotFound));
    auto result = impl_->request(
        &Connection::enable, *ids, [](const Reply& reply) { return resultOf<EnableJointError>(reply); },
        replyWait(timeout, impl_->options.replyTimeout));
    if (!result)
        return tl::make_unexpected(EnableFailure(transportReason(result.error())));
    return *result;
}

tl::expected<void, JointControlService::FailureType> JointControlServiceIceoryx2Proxy::disable(
    gsl::span<const std::string_view> jointIds, tl::optional<std::chrono::nanoseconds> timeout) {
    auto ids = toJointIds(jointIds);
    if (!ids)
        return transportFailure(TransportError::kInvalidArgument);
    // disable has no domain errors.
    auto result = impl_->request(
        &Connection::disable, *ids, [](const Reply& reply) { return resultOf(reply); },
        replyWait(timeout, impl_->options.replyTimeout));
    if (!result)
        return tl::make_unexpected(result.error());
    return *result;
}

tl::expected<Reader<JointStates>, JointControlService::FailureType> JointControlServiceIceoryx2Proxy::observeStates(
    gsl::span<const std::string_view> jointIds) {
    if (!validJointIds(jointIds))
        return transportFailure(TransportError::kInvalidArgument);
    auto device = impl_->describe();
    if (!device)
        return tl::make_unexpected(device.error());
    auto selection = selectJoints(*device, jointIds);
    if (!selection)
        return transportFailure(TransportError::kInvalidArgument);
    return openIceoryx2JointStates(impl_->deviceId, std::move(selection));
}

tl::expected<JointStatusView, JointControlService::FailureType> JointControlServiceIceoryx2Proxy::observeStatuses(
    gsl::span<const std::string_view> jointIds) {
    if (!validJointIds(jointIds))
        return transportFailure(TransportError::kInvalidArgument);
    auto device = impl_->describe();
    if (!device)
        return tl::make_unexpected(device.error());
    if (!selectJoints(*device, jointIds))
        return transportFailure(TransportError::kInvalidArgument);
    auto feed = impl_->statusFeed();
    if (!feed)
        return tl::make_unexpected(feed.error());
    return (*feed)->source.view(*feed);
}

tl::expected<Loan<JointTargets>, JointControlService::FailureType> JointControlServiceIceoryx2Proxy::loanTargets(
    size_t count) {
    if (count == 0 || count > kMaxJoints)
        return transportFailure(TransportError::kOutOfRange);
    auto connection = impl_->connect();
    if (!connection)
        return tl::make_unexpected(connection.error());
    auto& loans = (*connection)->targetLoans;
    if (loans.fetch_add(1) >= kMaxLoansPerClient) {
        loans.fetch_sub(1);
        return transportFailure(TransportError::kResourceExhausted);
    }
    LoanPlace place(&loans);
    auto request = (*connection)->setTargets->loan_slice(count);
    if (!request.has_value())
        return transportFailure(TransportError::kResourceExhausted);
    auto addressed = (*connection)->session.address(request.value());
    if (!addressed)
        return tl::make_unexpected(addressed.error());
    auto slot = std::make_unique<TargetSlot>();
    slot->connection = *connection;
    slot->place = std::move(place);
    slot->request = std::move(request.value());
    auto payload = slot->request->payload_mut();
    JointTargetsBinder::bind(slot->view, gsl::span<JointTarget>(payload.data(), payload.number_of_elements()));
    auto loan = HandleFactory::makeLoan<JointTargets>(&slot->view, impl_.get(), slot.get(), &Impl::releaseTargets);
    slot.release();
    return loan;
}

SetTargetsResult JointControlServiceIceoryx2Proxy::setTargets(Loan<JointTargets>&& targets) {
    auto* slot = static_cast<TargetSlot*>(HandleFactory::contextOf(targets, impl_.get()));
    if (slot == nullptr || !slot->request)
        return tl::make_unexpected(TargetFailure(TransportError::kInvalidArgument));
    // Take the request out and let the consumed loan free its slot.
    Loan<JointTargets> consumed(std::move(targets));
    // The place is given back only after the request is sent or dropped.
    auto connection = slot->connection;
    auto place = std::move(slot->place);
    auto request = std::move(*slot->request);
    slot->request.reset();
    const bool valid = validTargets(slot->view.view());
    consumed = Loan<JointTargets>{};
    if (!valid)
        return tl::make_unexpected(TargetFailure(SetJointTargetError::kInvalidTarget));
    auto result = impl_->call<Reply>(connection, std::move(request),
                                     [](const Reply& reply) { return resultOf<SetJointTargetError>(reply); });
    if (!result)
        return tl::make_unexpected(TargetFailure(transportReason(result.error())));
    return *result;
}

} // namespace rosa::hardware::direct::detail
