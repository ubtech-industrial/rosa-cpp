#pragma once

#include <stddef.h>
#include <stdint.h>
#include <unistd.h>

#include <algorithm>
#include <chrono>
#include <cstring>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <string_view>
#include <tl/expected.hpp>
#include <tl/optional.hpp>
#include <type_traits>
#include <utility>
#include <vector>

#include "rosa/detail/ShmCallTrace.h"
#include "rosa/direct/Dispatcher.h"
#include "rosa/direct/Domain.h"
#include "rosa/direct/Payload.h"
#include "rosa/direct/Rpc.h"
#include "rosa/direct/Topic.h"
#include "rosa/hardware/direct/DirectChannel.h"
#include "rosa/hardware/direct/detail/DirectDirectory.h"
#include "rosa/hardware/direct/detail/DirectRuntime.h"
#include "rosa/hardware/direct/detail/Iceoryx2Protocol.h"

// Native rosa::direct request-response and state/sample stream plumbing shared
// by the hardware direct hosts and proxies.
namespace rosa::hardware::direct::detail {

template <class T>
struct DirectPayload {
    using Type = ::rosa::direct::Fixed<T>;
};
template <class T>
struct DirectPayload<::rosa::direct::Fixed<T>> {
    using Type = ::rosa::direct::Fixed<T>;
};
template <class T>
struct DirectPayload<::rosa::direct::Slice<T>> {
    using Type = ::rosa::direct::Slice<T>;
};
template <class Header, class Element>
struct DirectPayload<::rosa::direct::Framed<Header, Element>> {
    using Type = ::rosa::direct::Framed<Header, Element>;
};
template <class T>
using DirectPayloadT = typename DirectPayload<T>::Type;

template <class Payload, class Response>
using RequestServer = ::rosa::direct::Server<::rosa::direct::Fixed<Payload>, ::rosa::direct::Fixed<Response>>;
template <class Payload, class Response>
using RequestClient = ::rosa::direct::Client<::rosa::direct::Fixed<Payload>, ::rosa::direct::Fixed<Response>>;
template <class Element, class Response>
using SliceRequestServer = ::rosa::direct::Server<::rosa::direct::Slice<Element>, ::rosa::direct::Fixed<Response>>;
template <class Element, class Response>
using SliceRequestClient = ::rosa::direct::Client<::rosa::direct::Slice<Element>, ::rosa::direct::Fixed<Response>>;
template <class Header, class Element, class Response>
using FramedRequestClient =
    ::rosa::direct::Client<::rosa::direct::Framed<Header, Element>, ::rosa::direct::Fixed<Response>>;
template <class Payload, class Response>
using ActiveRequest = ::rosa::direct::IncomingCall<DirectPayloadT<Payload>, DirectPayloadT<Response>>;

struct ShmMethodInfo {
    std::string locator;
    std::string name;
};

inline ::std::shared_ptr<::rosa::detail::RpcCall> startShmTrace(uint32_t callerPid, const ShmMethodInfo& method,
                                                                std::string_view service, const char* side) {
    if (!::rosa::detail::rpcInterceptionEnabled())
        return {};
    return ::rosa::detail::RpcCall::start(::rosa::detail::shmTraceContext(
        ::rosa::detail::rpcRequestId(), callerPid, std::string(service), method.name, method.locator, side));
}

template <class Response, class = void>
struct HasReplyAcceptance : std::false_type {};
template <class Response>
struct HasReplyAcceptance<Response, std::void_t<decltype(std::declval<Response>().accepted),
                                                decltype(std::declval<Response>().hasDomainError)>> : std::true_type {};

template <class Response>
::rosa::detail::RpcCallResult shmReplyResult(const Response& reply) {
    if constexpr (HasReplyAcceptance<Response>::value) {
        if (reply.accepted)
            return {"OK", "OK", {}};
        if (reply.hasDomainError)
            return {"OK", "ERROR", "domain_error:" + std::to_string(reply.domainError)};
        const auto reason = replyTransportError(reply.transportError);
        return {reason == ::rosa::remote::TransportError::kCanceled  ? "CANCELLED"
                : reason == ::rosa::remote::TransportError::kTimeout ? "TIMEOUT"
                                                                     : "ERROR",
                "UNKNOWN", "transport_error:" + std::to_string(static_cast<int32_t>(reason))};
    } else {
        if (reply.transportError != 0)
            return {reply.transportError == static_cast<int32_t>(::rosa::remote::TransportError::kTimeout) ? "TIMEOUT"
                                                                                                           : "ERROR",
                    "UNKNOWN", "transport_error:" + std::to_string(reply.transportError)};
        return {"OK", "OK", {}};
    }
}

template <class Result, class = void>
struct HasDecodedTransportFailure : std::false_type {};
template <class Result>
struct HasDecodedTransportFailure<
    Result, std::void_t<decltype(std::declval<Result&>().error().template getIf<::rosa::remote::TransportError>())>>
    : std::true_type {};

template <class Result>
void applyDecodedShmOutcome(const Result& decoded, ::rosa::detail::RpcCallResult& outcome) {
    if constexpr (HasDecodedTransportFailure<Result>::value) {
        if (!decoded) {
            if (auto failure = decoded.error().template getIf<::rosa::remote::TransportError>()) {
                const auto reason = *failure;
                outcome = {reason == ::rosa::remote::TransportError::kCanceled  ? "CANCELLED"
                           : reason == ::rosa::remote::TransportError::kTimeout ? "TIMEOUT"
                                                                                : "ERROR",
                           "UNKNOWN", "transport_error:" + std::to_string(static_cast<int32_t>(reason))};
            }
        }
    }
}

inline constexpr uint32_t kMaxLoansPerClient = 4;

inline tl::unexpected<::rosa::ErrorInfo<::rosa::remote::TransportError>> transportFailure(
    ::rosa::remote::TransportError error) {
    return tl::make_unexpected(::rosa::ErrorInfo<::rosa::remote::TransportError>(error));
}

// The host side: owns a dedicated single-worker rosa::direct::Dispatcher for
// serving all RPC methods of a hardware device.
class Iceoryx2Responder {
   public:
    using FailureType = ::rosa::ErrorInfo<::rosa::remote::TransportError>;

    Iceoryx2Responder() = default;
    Iceoryx2Responder(const Iceoryx2Responder&) = delete;
    Iceoryx2Responder& operator=(const Iceoryx2Responder&) = delete;
    ~Iceoryx2Responder() {
        close();
    }

    tl::expected<void, FailureType> open(uint32_t maxProxies, std::string_view serviceName = {}) {
        close();
        serviceName_ = std::string(serviceName);
        maxProxies_ = std::max<uint32_t>(1, maxProxies);
        auto domain = sharedDirectDomain();
        if (!domain)
            return tl::make_unexpected(domain.error());
        domain_ = std::move(*domain);
        ::rosa::direct::DispatcherOptions opts;
        opts.workerCount = 1;
        opts.threadNamePrefix = "hw-rpc";
        opts.waitSet.maxRegistrations = 64;
        auto disp = domain_->createDispatcher(opts);
        if (!disp)
            return tl::make_unexpected(mapDirectError(disp.error()));
        dispatcher_ = std::make_unique<::rosa::direct::Dispatcher>(std::move(*disp));
        return {};
    }

    tl::expected<void, FailureType> start() {
        if (!dispatcher_)
            return transportFailure(::rosa::remote::TransportError::kDisconnected);
        auto started = dispatcher_->start();
        if (!started)
            return tl::make_unexpected(mapDirectError(started.error()));
        return {};
    }

    // Opens a raw RPC server on this responder's domain (useful when a caller
    // or test wants to control draining directly).
    template <class Payload, class Response>
    tl::expected<std::unique_ptr<::rosa::direct::Server<DirectPayloadT<Payload>, DirectPayloadT<Response>>>,
                 FailureType>
    openServer(const std::string& name, uint64_t maxRequestElements = 0) {
        if (!domain_)
            return transportFailure(::rosa::remote::TransportError::kDisconnected);
        auto channel = parseDirectChannel(name);
        if (!channel)
            return tl::make_unexpected(channel.error());
        ::rosa::direct::RpcOptions opts;
        opts.maxClients = maxProxies_;
        opts.maxInFlightPerClient = kMaxLoansPerClient;
        opts.maxRequestElements = maxRequestElements;
        opts.maxResponseElements = 0;
        auto server = domain_->openServer<DirectPayloadT<Payload>, DirectPayloadT<Response>>(*channel, opts);
        if (!server)
            return tl::make_unexpected(mapDirectError(server.error()));
        return std::make_unique<::rosa::direct::Server<DirectPayloadT<Payload>, DirectPayloadT<Response>>>(
            std::move(*server));
    }

    // One checked request held for a later answer, possibly sent from another
    // thread while the dispatcher continues serving other calls.
    template <class Payload, class Response>
    class Pending {
       public:
        Pending(Pending&&) noexcept = default;
        Pending& operator=(Pending&&) noexcept = default;

        decltype(auto) payload() const noexcept {
            return request_.request();
        }
        bool expired() const noexcept {
            return request_.isExpired();
        }
        void answer(const Response& reply) {
            if (answered_)
                return;
            answered_ = true;
            auto sent = std::move(request_).reply(reply);
            if (trace_) {
                trace_->finish(sent ? shmReplyResult(reply)
                                    : ::rosa::detail::RpcCallResult{"ERROR", "UNKNOWN", "response send failed"});
            }
        }

       private:
        friend class Iceoryx2Responder;
        Pending(ActiveRequest<Payload, Response> request, ::std::shared_ptr<::rosa::detail::RpcCall> trace)
            : request_(std::move(request)), trace_(std::move(trace)) {
        }
        ActiveRequest<Payload, Response> request_;
        ::std::shared_ptr<::rosa::detail::RpcCall> trace_;
        bool answered_{false};
    };

    // Opens an RPC server and attaches a synchronous handler `handle(request, reply)`.
    template <class Payload, class Response, class Handle>
    tl::expected<void, FailureType> attach(const std::string& name, std::string_view methodName, Handle&& handle,
                                           uint64_t maxRequestElements = 0) {
        if (!dispatcher_)
            return transportFailure(::rosa::remote::TransportError::kDisconnected);
        auto server = openServer<Payload, Response>(name, maxRequestElements);
        if (!server)
            return tl::make_unexpected(server.error());
        ShmMethodInfo metadata{name, std::string(methodName)};
        std::string service = serviceName_;
        auto reg = dispatcher_->attach(
            std::move(**server), [fn = std::forward<Handle>(handle), metadata = std::move(metadata),
                                  service = std::move(service)](ActiveRequest<Payload, Response> call) mutable {
                const uint32_t callerPid = static_cast<uint32_t>(call.context().peer().processId);
                auto trace = startShmTrace(callerPid, metadata, service, "server");
                Response reply{};
                if (call.isExpired()) {
                    reply.transportError = static_cast<int32_t>(::rosa::remote::TransportError::kTimeout);
                } else {
                    try {
                        fn(call.request(), reply);
                    } catch (...) {
                        reply = Response{};
                        reply.transportError = static_cast<int32_t>(::rosa::remote::TransportError::kPeerFault);
                    }
                }
                auto sent = std::move(call).reply(reply);
                if (trace) {
                    trace->finish(sent ? shmReplyResult(reply)
                                       : ::rosa::detail::RpcCallResult{"ERROR", "UNKNOWN", "response send failed"});
                }
            });
        if (!reg)
            return tl::make_unexpected(mapDirectError(reg.error()));
        registrations_.push_back(std::move(*reg));
        return {};
    }

    // Opens an RPC server and attaches a deferred handler `handle(Pending<Payload, Response>&&)`.
    template <class Payload, class Response, class Handle>
    tl::expected<void, FailureType> attachDeferred(const std::string& name, std::string_view methodName,
                                                   Handle&& handle, uint64_t maxRequestElements = 0) {
        if (!dispatcher_)
            return transportFailure(::rosa::remote::TransportError::kDisconnected);
        auto server = openServer<Payload, Response>(name, maxRequestElements);
        if (!server)
            return tl::make_unexpected(server.error());
        ShmMethodInfo metadata{name, std::string(methodName)};
        std::string service = serviceName_;
        auto reg = dispatcher_->attach(
            std::move(**server), [fn = std::forward<Handle>(handle), metadata = std::move(metadata),
                                  service = std::move(service)](ActiveRequest<Payload, Response> call) mutable {
                const uint32_t callerPid = static_cast<uint32_t>(call.context().peer().processId);
                auto trace = startShmTrace(callerPid, metadata, service, "server");
                if (call.isExpired()) {
                    Response reply{};
                    reply.transportError = static_cast<int32_t>(::rosa::remote::TransportError::kTimeout);
                    auto sent = std::move(call).reply(reply);
                    if (trace) {
                        trace->finish(sent ? shmReplyResult(reply)
                                           : ::rosa::detail::RpcCallResult{"ERROR", "UNKNOWN", "response send failed"});
                    }
                    return;
                }
                fn(Pending<Payload, Response>(std::move(call), std::move(trace)));
            });
        if (!reg)
            return tl::make_unexpected(mapDirectError(reg.error()));
        registrations_.push_back(std::move(*reg));
        return {};
    }

    void close() noexcept {
        for (auto& reg : registrations_) {
            (void)reg.detachAndWait();
        }
        registrations_.clear();
        if (dispatcher_) {
            (void)dispatcher_->stop();
            dispatcher_.reset();
        }
        domain_.reset();
    }

   private:
    std::string serviceName_;
    uint32_t maxProxies_{1};
    std::shared_ptr<::rosa::direct::Domain> domain_;
    std::unique_ptr<::rosa::direct::Dispatcher> dispatcher_;
    std::vector<::rosa::direct::DispatchRegistration> registrations_;
};

// The proxy side: opens rosa::direct::Client instances on sharedDirectDomain().
struct RequestSession {
    std::shared_ptr<::rosa::direct::Domain> domain;
    std::map<const void*, ShmMethodInfo> methodNames;
    std::string serviceName;

    ~RequestSession() {
        close();
    }

    bool isOpen() const noexcept {
        return domain != nullptr;
    }

    void close() noexcept {
        methodNames.clear();
        domain.reset();
        serviceName.clear();
    }

    tl::expected<void, ::rosa::ErrorInfo<::rosa::remote::TransportError>> open(std::string_view service = {}) {
        close();
        serviceName = std::string(service);
        auto shared = sharedDirectDomain();
        if (!shared)
            return tl::make_unexpected(shared.error());
        domain = std::move(*shared);
        return {};
    }

    template <class Payload, class Response>
    tl::expected<std::unique_ptr<::rosa::direct::Client<DirectPayloadT<Payload>, DirectPayloadT<Response>>>,
                 ::rosa::ErrorInfo<::rosa::remote::TransportError>>
    openClient(const std::string& name, std::string_view methodName = {}) {
        if (!domain)
            return transportFailure(::rosa::remote::TransportError::kDisconnected);
        auto channel = parseDirectChannel(name);
        if (!channel)
            return tl::make_unexpected(channel.error());
        auto client = domain->openClient<DirectPayloadT<Payload>, DirectPayloadT<Response>>(*channel);
        if (!client)
            return tl::make_unexpected(mapDirectError(client.error()));
        auto result = std::make_unique<::rosa::direct::Client<DirectPayloadT<Payload>, DirectPayloadT<Response>>>(
            std::move(*client));
        methodNames[result.get()] = ShmMethodInfo{name, std::string(methodName)};
        return result;
    }

    template <class Response, class ReqPayload, class OnReply, class OnLost,
              class Result = decltype(std::declval<OnReply&>()(std::declval<const Response&>()))>
    tl::expected<Result, ::rosa::ErrorInfo<::rosa::remote::TransportError>> call(
        ::rosa::direct::RequestLoan<ReqPayload, ::rosa::direct::Fixed<Response>>&& loan,
        std::chrono::nanoseconds timeout, OnReply onReply, OnLost onLost, const ShmMethodInfo* method = nullptr) const {
        using FailureType = ::rosa::ErrorInfo<::rosa::remote::TransportError>;
        auto trace = method && ::rosa::detail::rpcInterceptionEnabled()
                         ? startShmTrace(static_cast<uint32_t>(::getpid()), *method, serviceName, "client")
                         : nullptr;
        tl::optional<::rosa::detail::RpcCallResult> outcome;
        if (trace)
            outcome.emplace();
        auto operation = [&]() -> tl::expected<Result, FailureType> {
            auto replyLease = std::move(loan).call(timeout);
            if (!replyLease) {
                const auto reason = replyLease.error().reason();
                if (reason == ::rosa::direct::ErrorReason::kPeerUnavailable ||
                    reason == ::rosa::direct::ErrorReason::kChannelClosed) {
                    onLost();
                }
                return tl::make_unexpected(mapDirectError(replyLease.error()));
            }
            const Response& reply = **replyLease;
            if (trace)
                outcome = shmReplyResult(reply);
            if (!wellFormed(reply))
                return transportFailure(::rosa::remote::TransportError::kProtocol);
            auto decoded = onReply(reply);
            if (trace)
                applyDecodedShmOutcome(decoded, *outcome);
            return tl::expected<Result, FailureType>(tl::in_place, std::move(decoded));
        };
        auto result = operation();
        if (trace) {
            if (!result) {
                const auto reason = transportReason(result.error());
                outcome = {reason == ::rosa::remote::TransportError::kTimeout ? "TIMEOUT" : "ERROR", "UNKNOWN",
                           "transport_error:" + ::std::to_string(static_cast<int>(reason))};
            }
            trace->finish(*outcome);
        }
        return result;
    }

    template <class Payload, class Response, class OnReply, class OnLost>
    auto request(RequestClient<Payload, Response>& client, const Payload& payload, std::chrono::nanoseconds timeout,
                 OnReply onReply, OnLost onLost) const
        -> tl::expected<decltype(onReply(std::declval<const Response&>())),
                        ::rosa::ErrorInfo<::rosa::remote::TransportError>> {
        auto loaned = client.loanRequest();
        if (!loaned) {
            const auto reason = loaned.error().reason();
            if (reason == ::rosa::direct::ErrorReason::kPeerUnavailable ||
                reason == ::rosa::direct::ErrorReason::kChannelClosed) {
                onLost();
            }
            return tl::make_unexpected(mapDirectError(loaned.error()));
        }
        std::memcpy(std::addressof(**loaned), std::addressof(payload), sizeof(payload));
        const auto it = methodNames.find(&client);
        const ShmMethodInfo* method =
            (::rosa::detail::rpcInterceptionEnabled() && it != methodNames.end()) ? &it->second : nullptr;
        return call<Response>(std::move(*loaned), timeout, std::move(onReply), std::move(onLost), method);
    }
};

// Sizing of a host's publish-subscribe streams.
struct StreamSizing {
    uint32_t maxReaders{};
    uint32_t queueDepth{};
    uint32_t maxLeases{};
};

// A low-rate history-1 state stream backed by rosa::direct::Publisher<Fixed<Payload>>.
// Late subscribers automatically receive the retained sample via HistoryReplay::kRetained.
template <class Payload>
class StateStream {
   public:
    using FailureType = ::rosa::ErrorInfo<::rosa::remote::TransportError>;

    static tl::expected<std::shared_ptr<StateStream>, FailureType> open(const std::string& name,
                                                                        const StreamSizing& sizing) {
        auto domain = sharedDirectDomain();
        if (!domain)
            return tl::make_unexpected(domain.error());
        auto channel = parseDirectChannel(name);
        if (!channel)
            return tl::make_unexpected(channel.error());
        ::rosa::direct::TopicOptions opts;
        opts.queueDepth = std::max<uint32_t>(sizing.queueDepth, 2);
        opts.historyDepth = 1;
        opts.maxSubscribers = std::max<uint32_t>(sizing.maxReaders, 8);
        opts.maxLeasesPerSubscriber = std::max<uint32_t>(sizing.maxLeases, 2);
        opts.maxLoans = 1;
        opts.overflowPolicy = ::rosa::direct::OverflowPolicy::kDropOldest;
        auto pub = (*domain)->openPublisher<::rosa::direct::Fixed<Payload>>(*channel, opts);
        if (!pub)
            return tl::make_unexpected(mapDirectError(pub.error()));
        auto reg = DirectDirectory::announce(**domain, name);
        return std::shared_ptr<StateStream>(new StateStream(std::move(*domain), std::move(*pub), std::move(reg)));
    }

    tl::expected<void, FailureType> write(const Payload& value) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (closed_)
            return transportFailure(::rosa::remote::TransportError::kDisconnected);
        auto res = publisher_.publish(value);
        if (!res)
            return tl::make_unexpected(mapDirectError(res.error()));
        return {};
    }

    // No-op: native rosa::direct replays retained history immediately on subscribe.
    void welcome() noexcept {
    }

    void close() noexcept {
        std::lock_guard<std::mutex> lock(mutex_);
        closed_ = true;
        directoryReg_.release();
        publisher_.close();
    }

   private:
    StateStream(std::shared_ptr<::rosa::direct::Domain> domain,
                ::rosa::direct::Publisher<::rosa::direct::Fixed<Payload>> publisher,
                DirectDirectoryRegistration directoryReg)
        : domain_(std::move(domain)), publisher_(std::move(publisher)), directoryReg_(std::move(directoryReg)) {
    }

    std::shared_ptr<::rosa::direct::Domain> domain_;
    std::mutex mutex_;
    ::rosa::direct::Publisher<::rosa::direct::Fixed<Payload>> publisher_;
    DirectDirectoryRegistration directoryReg_;
    bool closed_{false};
};

// A history-1 publisher for zero-copy samples (Odometry, ImuMeasurement, LaserScan, JointStateGroup).
template <class DirectPayloadType>
class SampleStream {
   public:
    using FailureType = ::rosa::ErrorInfo<::rosa::remote::TransportError>;

    static tl::expected<std::shared_ptr<SampleStream>, FailureType> open(const std::string& name,
                                                                         const ::rosa::direct::TopicOptions& opts) {
        auto domain = sharedDirectDomain();
        if (!domain)
            return tl::make_unexpected(domain.error());
        auto channel = parseDirectChannel(name);
        if (!channel)
            return tl::make_unexpected(channel.error());
        auto pub = (*domain)->template openPublisher<DirectPayloadType>(*channel, opts);
        if (!pub)
            return tl::make_unexpected(mapDirectError(pub.error()));
        auto reg = DirectDirectory::announce(**domain, name);
        return std::shared_ptr<SampleStream>(new SampleStream(std::move(*domain), std::move(*pub), std::move(reg)));
    }

    ::rosa::direct::Publisher<DirectPayloadType>& publisher() noexcept {
        return publisher_;
    }

    void welcome() noexcept {
    }

    void close() noexcept {
        directoryReg_.release();
        publisher_.close();
    }

   private:
    SampleStream(std::shared_ptr<::rosa::direct::Domain> domain, ::rosa::direct::Publisher<DirectPayloadType> publisher,
                 DirectDirectoryRegistration directoryReg)
        : domain_(std::move(domain)), publisher_(std::move(publisher)), directoryReg_(std::move(directoryReg)) {
    }

    std::shared_ptr<::rosa::direct::Domain> domain_;
    ::rosa::direct::Publisher<DirectPayloadType> publisher_;
    DirectDirectoryRegistration directoryReg_;
};

} // namespace rosa::hardware::direct::detail
