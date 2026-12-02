#pragma once

#include <stddef.h>
#include <stdint.h>

#include <algorithm>
#include <chrono>
#include <deque>
#include <iox2/iceoryx2.hpp>
#include <map>
#include <memory>
#include <mutex>
#include <new>
#include <string>
#include <tl/expected.hpp>
#include <tl/optional.hpp>
#include <utility>
#include <vector>

#include "rosa/detail/ShmCallTrace.h"
#include "rosa/direct/detail/Iceoryx2Reader.h"
#include "rosa/direct/detail/Iceoryx2Writer.h"
#include "rosa/hardware/direct/detail/Iceoryx2Protocol.h"

// The request-response and state-stream plumbing shared by the iceoryx2 direct
// hosts and proxies: one request-response service per method, one readiness
// event per device for every request, one persistent reply event per proxy,
// and history-1 publishers for low-rate states.
namespace rosa::hardware::direct::detail {

struct ShmMethodInfo {
    std::string locator;
    std::string name;
    std::function<uint32_t(const ::iox2::UniqueClientId&)> clientProcess;
    std::function<uint32_t(const ::iox2::UniqueServerId&)> serverProcess;
};

// The native endpoint id and existing deadline identify a diagnostic call.
// This is not a business id or an exactly-once execution token.
inline std::string shmRequestKey(const ::iox2::UniqueClientId& client, int64_t deadline) {
    auto& bytes = client.bytes();
    if (!bytes.has_value())
        return ::rosa::detail::rpcRequestId();
    constexpr char hex[] = "0123456789abcdef";
    std::string key;
    key.reserve(56);
    for (uint64_t i = 0; i < bytes->size(); ++i) {
        const auto byte = bytes->unchecked_access()[i];
        key.push_back(hex[byte >> 4]);
        key.push_back(hex[byte & 15]);
    }
    return key + ":" + std::to_string(deadline);
}

inline ::std::shared_ptr<::rosa::detail::RpcCall> startShmTrace(const ::iox2::UniqueClientId& client, int64_t deadline,
                                                                const ShmMethodInfo& method, std::string_view service,
                                                                const char* side) {
    if (!::rosa::detail::rpcInterceptionEnabled())
        return {};
    const uint32_t pid = std::string_view(side) == "client" ? static_cast<uint32_t>(::getpid())
                         : method.clientProcess             ? method.clientProcess(client)
                                                            : 0;
    return ::rosa::detail::RpcCall::start(::rosa::detail::shmTraceContext(
        shmRequestKey(client, deadline), pid, std::string(service), method.name, method.locator, side));
}

// Hardware wire decoding belongs to the protocol adapter, not Context.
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
        return {reason == TransportError::kCancelled          ? "CANCELLED"
                : reason == TransportError::kDeadlineExceeded ? "TIMEOUT"
                                                              : "ERROR",
                "UNKNOWN", "transport_error:" + std::to_string(static_cast<int32_t>(reason))};
    } else {
        if (reply.transportError != 0)
            return {
                reply.transportError == static_cast<int32_t>(TransportError::kDeadlineExceeded) ? "TIMEOUT" : "ERROR",
                "UNKNOWN", "transport_error:" + std::to_string(reply.transportError)};
        return {"OK", "OK", {}};
    }
}

template <class Result, class = void>
struct HasDecodedTransportFailure : std::false_type {};
template <class Result>
struct HasDecodedTransportFailure<
    Result, std::void_t<decltype(std::declval<Result&>().error().template getIf<TransportError>())>> : std::true_type {
};

template <class Result>
void applyDecodedShmOutcome(const Result& decoded, ::rosa::detail::RpcCallResult& outcome) {
    if constexpr (HasDecodedTransportFailure<Result>::value) {
        if (!decoded) {
            if (auto failure = decoded.error().template getIf<TransportError>()) {
                const auto reason = failure->get();
                outcome = {reason == TransportError::kCancelled          ? "CANCELLED"
                           : reason == TransportError::kDeadlineExceeded ? "TIMEOUT"
                                                                         : "ERROR",
                           "UNKNOWN", "transport_error:" + std::to_string(static_cast<int32_t>(reason))};
            }
        }
    }
}

inline constexpr auto kIceoryx2Ipc = ::iox2::ServiceType::Ipc;
template <class Payload, class Response>
using RequestServer = ::iox2::Server<kIceoryx2Ipc, Payload, RequestHeader, Response, void>;
template <class Payload, class Response>
using RequestClient = ::iox2::Client<kIceoryx2Ipc, Payload, RequestHeader, Response, void>;
template <class Payload, class Response>
using ActiveRequest = ::iox2::ActiveRequest<kIceoryx2Ipc, Payload, RequestHeader, Response, void>;
using Iceoryx2EventListener = ::iox2::Listener<kIceoryx2Ipc>;
using Iceoryx2Notifier = ::iox2::Notifier<kIceoryx2Ipc>;

// Requests a client may hold loaned, and have in flight, at once. iceoryx2
// 0.8.1 crashes on a loan past the limit instead of failing it, so a client
// that loans concurrently counts its loans against this first.
inline constexpr uint64_t kMaxLoansPerClient = 4;

inline tl::unexpected<Failure<TransportError>> transportFailure(TransportError error) {
    return tl::make_unexpected(Failure<TransportError>(error));
}

// The host side: the servers' shared readiness event, answering, and the
// cached reply notifiers of the proxies. Used by one request thread.
class Iceoryx2Responder {
   public:
    using FailureType = Failure<TransportError>;
    // How long the request thread sleeps without requests.
    static constexpr auto kWait = std::chrono::milliseconds(20);

    tl::expected<void, FailureType> open(std::shared_ptr<::rosa::direct::detail::Iceoryx2Node> node,
                                         const std::string& readyName, uint32_t maxProxies,
                                         std::string_view serviceName = {}) {
        serviceName_ = std::string(serviceName);
        node_ = std::move(node);
        maxProxies_ = maxProxies;
        auto name = ::iox2::ServiceName::create(readyName.c_str());
        if (!name.has_value())
            return transportFailure(TransportError::kInvalidArgument);
        // Every proxy notifies once per request, whichever service it calls.
        auto ready =
            node_->service_builder(name.value()).event().max_notifiers(maxProxies).max_listeners(1).open_or_create();
        if (!ready.has_value())
            return transportFailure(TransportError::kUnavailable);
        auto listener = ready.value().listener_builder().create();
        if (!listener.has_value())
            return transportFailure(TransportError::kUnavailable);
        listener_ = std::make_unique<Iceoryx2EventListener>(std::move(listener.value()));
        return {};
    }

    // One request-response service of the device, served by this host alone.
    template <class Payload, class Response>
    tl::expected<std::unique_ptr<RequestServer<Payload, Response>>, FailureType> openServer(
        const std::string& name, std::string_view methodName = {}) {
        auto serviceName = ::iox2::ServiceName::create(name.c_str());
        if (!serviceName.has_value())
            return transportFailure(TransportError::kInvalidArgument);
        auto service = node_->service_builder(serviceName.value())
                           .template request_response<Payload, Response>()
                           .template request_user_header<RequestHeader>()
                           .max_servers(1)
                           .max_clients(maxProxies_)
                           .max_loaned_requests(kMaxLoansPerClient)
                           .max_active_requests_per_client(kMaxLoansPerClient)
                           .open_or_create();
        if (!service.has_value())
            return transportFailure(TransportError::kUnavailable);
        auto server = service.value().server_builder().create();
        if (!server.has_value())
            return transportFailure(TransportError::kUnavailable);
        auto result = std::make_unique<RequestServer<Payload, Response>>(std::move(server.value()));
        ShmMethodInfo metadata{name, std::string(methodName), {}, {}};
        if (::rosa::detail::rpcInterceptionEnabled()) {
            auto factory = std::make_shared<std::decay_t<decltype(service.value())>>(std::move(service.value()));
            metadata.clientProcess = [factory](const ::iox2::UniqueClientId& id) {
                uint32_t pid = 0;
                factory->dynamic_config().list_clients([&](::iox2::ClientDetailsView client) {
                    if (client.client_id() == id) {
                        pid = static_cast<uint32_t>(client.node_id().pid());
                        return ::iox2::CallbackProgression::Stop;
                    }
                    return ::iox2::CallbackProgression::Continue;
                });
                return pid;
            };
        }
        methodNames_[result.get()] = std::move(metadata);
        return result;
    }

    // Answers up to a batch of queued requests with handle(request, reply);
    // whether there was any.
    template <class Payload, class Response, class Handle>
    bool drain(RequestServer<Payload, Response>& server, Handle&& handle) {
        bool handled = false;
        for (size_t i = 0; i < kBatch; ++i) {
            auto received = server.receive();
            if (!received.has_value() || !received->has_value())
                break;
            handled = true;
            answer<Response>(received->value(), handle,
                             ::rosa::detail::rpcInterceptionEnabled() ? &methodNames_.at(&server) : nullptr);
        }
        return handled;
    }

    // One checked request held for a later answer, possibly sent from another
    // thread while the request thread goes on; answer() at most once, before
    // the responder is closed. Its payload is in shared memory: copy it before
    // checking it.
    template <class Payload, class Response>
    class Pending {
       public:
        Pending(Pending&&) noexcept = default;
        Pending& operator=(Pending&&) noexcept = default;
        // A reference for a value payload, or an immutable slice view for a
        // slice one, same as ActiveRequest::payload() itself.
        decltype(auto) payload() const {
            return request_.payload();
        }
        void answer(const Response& reply) {
            responder_->respond(request_, reply, replyReady_, trace_);
        }
        // Whether this request's own deadline has already passed. Worth
        // rechecking before running work that was queued behind a slow one.
        bool expired() const {
            return Iceoryx2Responder::expired(request_.user_header());
        }

       private:
        friend class Iceoryx2Responder;
        Pending(Iceoryx2Responder& responder, ActiveRequest<Payload, Response> request, std::string replyReady,
                ::std::shared_ptr<::rosa::detail::RpcCall> trace)
            : responder_(&responder),
              request_(std::move(request)),
              replyReady_(std::move(replyReady)),
              trace_(std::move(trace)) {
        }
        Iceoryx2Responder* responder_;
        ActiveRequest<Payload, Response> request_;
        std::string replyReady_;
        ::std::shared_ptr<::rosa::detail::RpcCall> trace_;
    };

    // Like drain, but hands each request whose header is valid and whose
    // deadline has not passed to handle(Pending&&), which answers it now or
    // later; the others are answered here without acting.
    template <class Payload, class Response, class Handle>
    bool drainDeferred(RequestServer<Payload, Response>& server, Handle&& handle) {
        bool handled = false;
        for (size_t i = 0; i < kBatch; ++i) {
            auto received = server.receive();
            if (!received.has_value() || !received->has_value())
                break;
            handled = true;
            auto request = std::move(received->value());
            const RequestHeader header = request.user_header();
            auto trace = ::rosa::detail::rpcInterceptionEnabled()
                             ? startShmTrace(request.header().client_port_id(), header.deadlineNs,
                                             methodNames_.at(&server), serviceName_, "server")
                             : nullptr;
            Response reply{};
            if (!named(header)) {
                reply.transportError = static_cast<int32_t>(TransportError::kInvalidArgument);
                respond(request, reply, std::string(), trace);
            } else if (expired(header)) {
                reply.transportError = static_cast<int32_t>(TransportError::kDeadlineExceeded);
                respond(request, reply, std::string(header.replyReady.view()), trace);
            } else {
                handle(Pending<Payload, Response>(*this, std::move(request), std::string(header.replyReady.view()),
                                                  trace));
            }
        }
        return handled;
    }

    void wait() {
        (void)listener_->timed_wait_one(::iox2::bb::Duration::from_millis(kWait.count()));
        const auto now = std::chrono::steady_clock::now();
        if (now >= nextPrune_) {
            nextPrune_ = now + kPruneInterval;
            (void)pruneReplyNotifiers();
        }
    }

    // Drops cached reply notifiers whose reply event no longer has a listener.
    // A RequestSession creates its listener before it can send a request, so
    // an event with no listener belongs to a closed session. Returns how many
    // entries were removed. Called from the request thread; notifyReply may
    // run on another thread and is serialized by notifyMutex_.
    size_t pruneReplyNotifiers() {
        std::lock_guard<std::mutex> lock(notifyMutex_);
        if (!node_)
            return 0;
        size_t removed = 0;
        for (auto it = replyNotifiers_.begin(); it != replyNotifiers_.end();) {
            auto serviceName = ::iox2::ServiceName::create(it->first.c_str());
            bool stale = !serviceName.has_value();
            if (!stale) {
                auto event = node_->service_builder(serviceName.value()).event().open();
                stale = !event.has_value() || event.value().dynamic_config().number_of_listeners() == 0;
            }
            if (!stale) {
                ++it;
                continue;
            }
            replyOrder_.erase(std::remove(replyOrder_.begin(), replyOrder_.end(), it->first), replyOrder_.end());
            it = replyNotifiers_.erase(it);
            ++removed;
        }
        return removed;
    }

    void close() noexcept {
        methodNames_.clear();
        std::lock_guard<std::mutex> lock(notifyMutex_);
        replyNotifiers_.clear();
        replyOrder_.clear();
        listener_.reset();
        node_.reset();
        nextPrune_ = {};
    }

   private:
    static constexpr size_t kBatch = 32;
    static constexpr auto kPruneInterval = std::chrono::seconds(1);

    // Request memory stays writable by the client after it is sent, so the
    // header is read from it exactly once into private storage, and handlers
    // copy the payload before checking it. Requests past their deadline or
    // without a session reply event are answered without acting.
    template <class Response, class Request, class Handle>
    void answer(Request& request, Handle& handle, const ShmMethodInfo* method) {
        const RequestHeader header = request.user_header();
        auto trace = method ? startShmTrace(request.header().client_port_id(), header.deadlineNs, *method, serviceName_,
                                            "server")
                            : nullptr;
        Response reply{};
        const bool replyNamed = named(header);
        if (!replyNamed) {
            reply.transportError = static_cast<int32_t>(TransportError::kInvalidArgument);
        } else if (expired(header)) {
            reply.transportError = static_cast<int32_t>(TransportError::kDeadlineExceeded);
        } else {
            try {
                handle(request, reply);
            } catch (...) {
                reply = Response{};
                reply.transportError = static_cast<int32_t>(TransportError::kInternal);
            }
        }
        respond(request, reply, replyNamed ? std::string(header.replyReady.view()) : std::string(), trace);
    }
    static bool named(const RequestHeader& header) noexcept {
        return header.replyReady.valid() && header.replyReady.view().substr(0, kSessionPrefix.size()) == kSessionPrefix;
    }
    static bool expired(const RequestHeader& header) noexcept {
        return steadyNanos(std::chrono::steady_clock::now()) > header.deadlineNs;
    }
    // Sends the reply and wakes the session's reply event, when there is one.
    template <class Response, class Request>
    void respond(Request& request, const Response& reply, const std::string& replyReady,
                 const ::std::shared_ptr<::rosa::detail::RpcCall>& trace) {
        const auto failed = [&] {
            if (trace)
                trace->finish({"ERROR", "UNKNOWN", "response could not be delivered"});
        };
        if (!request.is_connected()) {
            failed();
            return;
        }
        auto response = request.loan_uninit();
        if (!response.has_value()) {
            failed();
            return;
        }
        new (&response->payload_mut()) Response(reply);
        // A reply without a usable event is still collected when the client's wait times out.
        const bool sent = ::iox2::send(::iox2::assume_init(std::move(response.value()))).has_value();
        if (trace)
            trace->finish(sent ? shmReplyResult(reply)
                               : ::rosa::detail::RpcCallResult{"ERROR", "UNKNOWN", "response send failed"});
        if (sent && !replyReady.empty())
            notifyReply(replyReady);
    }

    // Reply notifiers are cached per proxy and dropped once nobody listens.
    // Each proxy uses one name, so a full cache evicts only its oldest entry.
    void notifyReply(const std::string& name) {
        std::lock_guard<std::mutex> lock(notifyMutex_);
        if (!node_)
            return;
        auto found = replyNotifiers_.find(name);
        if (found == replyNotifiers_.end()) {
            auto serviceName = ::iox2::ServiceName::create(name.c_str());
            if (!serviceName.has_value())
                return;
            auto event = node_->service_builder(serviceName.value()).event().open();
            if (!event.has_value())
                return;
            auto notifier = event.value().notifier_builder().create();
            if (!notifier.has_value())
                return;
            while (replyNotifiers_.size() >= 2 * maxProxies_ && !replyOrder_.empty()) {
                replyNotifiers_.erase(replyOrder_.front());
                replyOrder_.pop_front();
            }
            found =
                replyNotifiers_.emplace(name, std::make_unique<Iceoryx2Notifier>(std::move(notifier.value()))).first;
            replyOrder_.push_back(name);
        }
        auto notified = found->second->notify();
        if (!notified.has_value() || notified.value() == 0) {
            replyOrder_.erase(std::find(replyOrder_.begin(), replyOrder_.end(), name));
            replyNotifiers_.erase(found);
        }
    }

    std::map<const void*, ShmMethodInfo> methodNames_;
    std::string serviceName_;
    std::shared_ptr<::rosa::direct::detail::Iceoryx2Node> node_;
    uint32_t maxProxies_{1};
    std::unique_ptr<Iceoryx2EventListener> listener_;
    // Replies may be sent from threads other than the request thread.
    std::mutex notifyMutex_;
    std::map<std::string, std::unique_ptr<Iceoryx2Notifier>> replyNotifiers_;
    std::deque<std::string> replyOrder_;
    std::chrono::steady_clock::time_point nextPrune_{};
};

// The proxy side: a node, its persistent reply event and the notifier of the
// device's request readiness event. Clients are opened on its node.
struct RequestSession {
    std::unique_ptr<::rosa::direct::detail::Iceoryx2Node> node;
    std::unique_ptr<Iceoryx2EventListener> replyListener;
    std::unique_ptr<Iceoryx2Notifier> requestNotifier;
    std::string replyName;
    std::map<const void*, ShmMethodInfo> methodNames;
    std::string serviceName;

    ~RequestSession() {
        close();
    }

    // Releases this client's ports. The host observes the removal of the
    // reply listener and prunes its cached notifier for this session.
    void close() noexcept {
        methodNames.clear();
        requestNotifier.reset();
        replyListener.reset();
        node.reset();
        replyName.clear();
        serviceName.clear();
    }

    // The node and the reply event.
    tl::expected<void, Failure<TransportError>> open(std::string_view service = {}) {
        close();
        serviceName = std::string(service);
        auto created =
            ::iox2::NodeBuilder().signal_handling_mode(::iox2::SignalHandlingMode::Disabled).create<kIceoryx2Ipc>();
        if (!created.has_value())
            return transportFailure(TransportError::kUnavailable);
        node = std::make_unique<::rosa::direct::detail::Iceoryx2Node>(std::move(created.value()));
        replyName = sessionReplyName();
        auto name = ::iox2::ServiceName::create(replyName.c_str());
        if (!name.has_value())
            return transportFailure(TransportError::kInvalidArgument);
        auto reply = node->service_builder(name.value()).event().open_or_create();
        if (!reply.has_value())
            return transportFailure(TransportError::kUnavailable);
        auto listener = reply.value().listener_builder().create();
        if (!listener.has_value())
            return transportFailure(TransportError::kResourceExhausted);
        replyListener = std::make_unique<Iceoryx2EventListener>(std::move(listener.value()));
        return {};
    }

    // The device's readiness event; opened after the clients, as it exists only with the host.
    tl::expected<void, Failure<TransportError>> openRequestReady(const std::string& readyName) {
        auto name = ::iox2::ServiceName::create(readyName.c_str());
        if (!name.has_value())
            return transportFailure(TransportError::kInvalidArgument);
        auto ready = node->service_builder(name.value()).event().open();
        if (!ready.has_value())
            return transportFailure(TransportError::kUnavailable);
        auto notifier = ready.value().notifier_builder().create();
        if (!notifier.has_value())
            return transportFailure(TransportError::kResourceExhausted);
        requestNotifier = std::make_unique<Iceoryx2Notifier>(std::move(notifier.value()));
        return {};
    }

    // A client of one method's service; slice payloads start at maxSliceLength elements.
    template <class Payload, class Response>
    tl::expected<std::unique_ptr<RequestClient<Payload, Response>>, Failure<TransportError>> openClient(
        const std::string& name, uint64_t maxSliceLength = 1, std::string_view methodName = {}) {
        auto serviceName = ::iox2::ServiceName::create(name.c_str());
        if (!serviceName.has_value())
            return transportFailure(TransportError::kInvalidArgument);
        auto service = node->service_builder(serviceName.value())
                           .template request_response<Payload, Response>()
                           .template request_user_header<RequestHeader>()
                           .open();
        if (!service.has_value())
            return transportFailure(TransportError::kUnavailable);
        auto client = [&] {
            if constexpr (::iox2::bb::IsSlice<Payload>::VALUE)
                return service.value().client_builder().initial_max_slice_len(maxSliceLength).create();
            else
                return service.value().client_builder().create();
        }();
        if (!client.has_value())
            return transportFailure(TransportError::kResourceExhausted);
        auto result = std::make_unique<RequestClient<Payload, Response>>(std::move(client.value()));
        ShmMethodInfo metadata{name, std::string(methodName), {}, {}};
        if (::rosa::detail::rpcInterceptionEnabled()) {
            auto factory = std::make_shared<std::decay_t<decltype(service.value())>>(std::move(service.value()));
            metadata.serverProcess = [factory](const ::iox2::UniqueServerId& id) {
                uint32_t pid = 0;
                factory->dynamic_config().list_servers([&](::iox2::ServerDetailsView server) {
                    if (server.server_id() == id) {
                        pid = static_cast<uint32_t>(server.node_id().pid());
                        return ::iox2::CallbackProgression::Stop;
                    }
                    return ::iox2::CallbackProgression::Continue;
                });
                return pid;
            };
        }
        methodNames[result.get()] = std::move(metadata);
        return result;
    }

    // Names this session's reply event in a freshly loaned request.
    template <class Request>
    tl::expected<void, Failure<TransportError>> address(Request& request) const {
        auto& header = request.user_header_mut();
        header = RequestHeader{};
        if (!header.replyReady.assign(replyName))
            return transportFailure(TransportError::kInternal);
        return {};
    }

    // Sends one addressed request and hands its well-formed reply to onReply
    // in place, waiting at most timeout, which is also the request's
    // deadline. onLost runs when the host is found gone. Callers serialize
    // calls: one reply listener serves every call of the session.
    template <class Response, class Request, class OnReply, class OnLost,
              class Result = decltype(std::declval<OnReply&>()(std::declval<const Response&>()))>
    tl::expected<Result, Failure<TransportError>> call(Request request, std::chrono::nanoseconds timeout,
                                                       OnReply onReply, OnLost onLost,
                                                       const ShmMethodInfo* method = nullptr) const {
        const auto deadline = std::chrono::steady_clock::now() + timeout;
        request.user_header_mut().deadlineNs = steadyNanos(deadline);
        auto trace = method && ::rosa::detail::rpcInterceptionEnabled()
                         ? startShmTrace(request.header().client_port_id(), steadyNanos(deadline), *method, serviceName,
                                         "client")
                         : nullptr;
        tl::optional<::rosa::detail::RpcCallResult> outcome;
        if (trace)
            outcome.emplace();
        auto operation = [&]() -> tl::expected<Result, Failure<TransportError>> {
            auto pending = ::iox2::send(std::move(request));
            if (!pending.has_value()) {
                onLost();
                return transportFailure(TransportError::kUnavailable);
            }
            // Data precedes the hint; a failed hint can still be followed by delivery.
            if (!requestNotifier->notify().has_value())
                return transportFailure(TransportError::kUnavailable);
            for (;;) {
                auto response = pending->receive();
                if (!response.has_value())
                    return transportFailure(TransportError::kUnavailable);
                if (response->has_value()) {
                    const Response& reply = response->value().payload();
                    if (trace) {
                        if (method->serverProcess)
                            trace->context.serverProcessId = method->serverProcess(response->value().origin());
                        outcome = shmReplyResult(reply);
                    }
                    if (!wellFormed(reply))
                        return transportFailure(TransportError::kInvalidArgument);
                    auto decoded = onReply(reply);
                    if (trace)
                        applyDecodedShmOutcome(decoded, *outcome);
                    return tl::expected<Result, Failure<TransportError>>(tl::in_place, std::move(decoded));
                }
                if (pending->number_of_server_connections() == 0) {
                    onLost();
                    return transportFailure(TransportError::kUnavailable);
                }
                const auto now = std::chrono::steady_clock::now();
                if (now >= deadline)
                    return transportFailure(TransportError::kDeadlineExceeded);
                const auto remaining = std::chrono::duration_cast<std::chrono::nanoseconds>(deadline - now);
                if (!replyListener->timed_wait_one(::iox2::bb::Duration::from_nanos(remaining.count())).has_value())
                    return transportFailure(TransportError::kUnavailable);
            }
        };
        auto result = operation();
        if (trace) {
            if (!result) {
                const auto reason = transportReason(result.error());
                outcome = {reason == TransportError::kDeadlineExceeded ? "TIMEOUT" : "ERROR", "UNKNOWN",
                           "transport_error:" + ::std::to_string(static_cast<int>(reason))};
            }
            trace->finish(*outcome);
        }
        return result;
    }

    // Loans a request, copies payload in, addresses it and calls.
    template <class Payload, class Response, class OnReply, class OnLost>
    auto request(RequestClient<Payload, Response>& client, const Payload& payload, std::chrono::nanoseconds timeout,
                 OnReply onReply, OnLost onLost) const
        -> tl::expected<decltype(onReply(std::declval<const Response&>())), Failure<TransportError>> {
        auto loaned = client.loan();
        if (!loaned.has_value())
            return transportFailure(TransportError::kResourceExhausted);
        loaned->payload_mut() = payload;
        auto addressed = address(loaned.value());
        if (!addressed)
            return tl::make_unexpected(addressed.error());
        return call<Response>(std::move(loaned.value()), timeout, std::move(onReply), std::move(onLost),
                              ::rosa::detail::rpcInterceptionEnabled() ? &methodNames.at(&client) : nullptr);
    }
};

// Sizing of a host's publish-subscribe streams.
struct StreamSizing {
    uint32_t maxReaders{};
    uint32_t queueDepth{};
    uint32_t maxLeases{};
};

// A publisher of one fixed-size value per write plus its readiness event.
template <class Payload>
struct StatePublisher {
    ::iox2::PortFactoryPublishSubscribe<kIceoryx2Ipc, Payload, void> service;
    ::iox2::Publisher<kIceoryx2Ipc, Payload, void> publisher;
    Iceoryx2Notifier notifier;
};

// history 1: a reader opened later still gets the latest value.
template <class Payload>
tl::expected<StatePublisher<Payload>, Failure<TransportError>> openStatePublisher(
    ::rosa::direct::detail::Iceoryx2Node& node, const std::string& name, const StreamSizing& sizing,
    uint64_t maxLoans) {
    auto dataName = ::iox2::ServiceName::create(name.c_str());
    auto ready = ::iox2::ServiceName::create(readyName(name).c_str());
    if (!dataName.has_value() || !ready.has_value())
        return transportFailure(TransportError::kInvalidArgument);
    auto service = node.service_builder(dataName.value())
                       .template publish_subscribe<Payload>()
                       .history_size(1)
                       .subscriber_max_buffer_size(sizing.queueDepth)
                       .subscriber_max_borrowed_samples(sizing.maxLeases)
                       .max_subscribers(sizing.maxReaders)
                       .max_publishers(1)
                       .open_or_create();
    if (!service.has_value())
        return transportFailure(TransportError::kUnavailable);
    auto publisher = service.value().publisher_builder().max_loaned_samples(maxLoans).create();
    auto event =
        node.service_builder(ready.value()).event().max_notifiers(1).max_listeners(sizing.maxReaders).open_or_create();
    if (!publisher.has_value() || !event.has_value())
        return transportFailure(TransportError::kUnavailable);
    auto notifier = event.value().notifier_builder().create();
    if (!notifier.has_value())
        return transportFailure(TransportError::kUnavailable);
    return StatePublisher<Payload>{std::move(service.value()), std::move(publisher.value()),
                                   std::move(notifier.value())};
}

// Whether readers joined a service since the last call; readers leaving do
// not count. The buffers keep their capacity, so this does not allocate once
// the reader count is stable.
class JoinWatch {
   public:
    template <class Service>
    bool joined(Service& service) {
        scratch_.clear();
        service.dynamic_config().list_subscribers([this](auto details) {
            scratch_.push_back(details.subscriber_id());
            return ::iox2::CallbackProgression::Continue;
        });
        std::sort(scratch_.begin(), scratch_.end());
        const bool joined = !std::includes(readers_.begin(), readers_.end(), scratch_.begin(), scratch_.end());
        readers_.swap(scratch_);
        return joined;
    }

   private:
    std::vector<::iox2::UniqueSubscriberId> readers_;
    std::vector<::iox2::UniqueSubscriberId> scratch_;
};

// A low-rate state stream: values are copied in, and readers that connect
// between writes are handed the latest one. iceoryx2 gives a new reader the
// history only when the publisher updates its connections, which a write
// does; welcome() does it for readers that joined since the last call.
template <class Payload>
class StateStream {
   public:
    using Writer = ::rosa::direct::detail::Iceoryx2WriterCore<Payload, void, Payload>;
    using FailureType = Failure<TransportError>;

    static tl::expected<std::shared_ptr<StateStream>, FailureType> open(
        const std::shared_ptr<::rosa::direct::detail::Iceoryx2Node>& node, const std::string& name,
        const StreamSizing& sizing) {
        auto opened = openStatePublisher<Payload>(*node, name, sizing, 1);
        if (!opened)
            return tl::make_unexpected(opened.error());
        auto stream = std::shared_ptr<StateStream>(new StateStream(std::move(opened->service)));
        stream->writer_ =
            Writer::assemble(node, std::move(opened->publisher), std::move(opened->notifier), nullptr, nullptr);
        return stream;
    }

    tl::expected<void, FailureType> write(const Payload& value) {
        auto loan = writer_->loan();
        if (!loan)
            return tl::make_unexpected(loan.error());
        **loan = value;
        return ::rosa::direct::detail::HandleFactory::write(std::move(*loan));
    }

    // Hands the latest value to readers that joined since the last call;
    // readers leaving wake nobody.
    void welcome() {
        if (readers_.joined(service_))
            writer_->deliverHistory();
    }

    // Later writes fail with kUnavailable.
    void close() noexcept {
        writer_->close();
    }

   private:
    explicit StateStream(::iox2::PortFactoryPublishSubscribe<kIceoryx2Ipc, Payload, void> service)
        : service_(std::move(service)) {
    }

    ::iox2::PortFactoryPublishSubscribe<kIceoryx2Ipc, Payload, void> service_;
    std::shared_ptr<Writer> writer_;
    JoinWatch readers_;
};

// A history-1 stream of samples a servant writes in place; readers that
// connect between writes are handed the latest one by welcome().
template <class Payload, class Header, class View>
struct SampleStream {
    using Writer = ::rosa::direct::detail::Iceoryx2WriterCore<Payload, Header, View>;
    ::iox2::PortFactoryPublishSubscribe<kIceoryx2Ipc, Payload, Header> service;
    std::shared_ptr<Writer> writer;
    JoinWatch readers;

    void welcome() {
        if (readers.joined(service))
            writer->deliverHistory();
    }
};

} // namespace rosa::hardware::direct::detail
