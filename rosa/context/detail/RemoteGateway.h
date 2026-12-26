#pragma once

#include <async++.h>
#include <rosa/StateSink.h>
#include <rosa/StateSource.h>
#include <rosa/StateView.h>
#include <rosa/Subscription.h>
#include <rosa/context/ServiceSelector.h>
#include <rosa/context/detail/ContextRuntime.h>
#include <rosa/context/detail/GatewayErrors.h>
#include <rosa/context/detail/ServiceGateway.h>
#include <rosa/detail/RemoteInterceptors.h>
#include <rosa/remote/ServiceBinding.h>
#include <rosa/remote/Session.h>
#include <rosa/remote/TargetResolver.h>

#include <atomic>
#include <chrono>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace rosa::context::detail {

// Process-scoped pool of rosa::remote::Session keyed by gRPC host:port.
// Eliminates per-RPC grpc::Channel creation and per-proxy worker thread pools.
class SessionPool final {
   public:
    SessionPool() = default;
    SessionPool(const SessionPool&) = delete;
    SessionPool& operator=(const SessionPool&) = delete;

    ~SessionPool() noexcept {
        closeAll();
    }

    ::rosa::remote::Session getOrOpen(const ::std::string& address) {
        ::std::lock_guard<::std::mutex> lock(mutex_);
        if (closed_) {
            throw ::std::runtime_error("SessionPool is closed");
        }
        const auto existing = sessions_.find(address);
        if (existing != sessions_.end()) {
            return existing->second;
        }
        ::rosa::remote::SessionOptions options;
        options.maxReceiveMessageBytes = 16 * 1024 * 1024;
        options.maxSendMessageBytes = 16 * 1024 * 1024;
        options.useEnvironmentProxy = false;
        options.interceptors.push_back(::std::make_shared<::rosa::detail::RpcTraceClientInterceptor>());
        auto session =
            ::rosa::remote::Session::openSession(::rosa::detail::makeRemoteEndpoint(address), ::std::move(options));
        sessions_.emplace(address, session);
        return session;
    }

    void closeAll() noexcept {
        ::std::unordered_map<::std::string, ::rosa::remote::Session> drained;
        {
            ::std::lock_guard<::std::mutex> lock(mutex_);
            if (closed_) {
                return;
            }
            closed_ = true;
            drained.swap(sessions_);
        }
        for (auto& [address, session] : drained) {
            (void)address;
            session.close();
        }
    }

   private:
    ::std::mutex mutex_;
    ::std::unordered_map<::std::string, ::rosa::remote::Session> sessions_;
    bool closed_{false};
};

// Non-reserved attribute prefix used by providers to advertise the routing keys
// (e.g. CalibrationRecordId / CalibrationProcedureId) they own. Must not start
// with "rosa.", which ServiceHostingManager reserves for runtime-owned keys.
inline constexpr ::std::string_view kRoutingKeyAttributePrefix = "routing_key.";

inline ::std::string routingKeyAttributeName(::std::string_view routingKey) {
    ::std::string key;
    key.reserve(kRoutingKeyAttributePrefix.size() + routingKey.size());
    key.append(kRoutingKeyAttributePrefix);
    key.append(routingKey);
    return key;
}

template <typename AttributeMap>
inline void addRoutingKeys(AttributeMap& attributes, const ::std::vector<::std::string>& keys) {
    for (const auto& key : keys) {
        if (!key.empty()) {
            attributes[routingKeyAttributeName(key)] = "1";
        }
    }
}

// Adapts ROSA Registry discovery (ServiceGateway + ServiceSelector) into
// rosa::remote::TargetResolver backed by SessionPool.
class RegistryTargetResolver final : public ::rosa::remote::TargetResolver,
                                     public ::std::enable_shared_from_this<RegistryTargetResolver> {
   public:
    RegistryTargetResolver(::std::shared_ptr<::rosa::context::ServiceGateway> gateway,
                           ::std::shared_ptr<SessionPool> sessions, ::rosa::service::ServiceKey key,
                           ServiceSelector selector)
        : gateway_(::std::move(gateway)),
          sessions_(::std::move(sessions)),
          key_(::std::move(key)),
          selector_(::std::move(selector)) {
    }

    ::async::task<TargetsResult> resolveTargets(const ::rosa::remote::RouteQuery& query) override {
        auto sessions = sessions_;
        ServiceSelector effectiveSelector = selector_;
        const bool hasRoutingKey = query.routingKey && !query.routingKey->empty();
        if (hasRoutingKey) {
            effectiveSelector.attribute(routingKeyAttributeName(*query.routingKey), "1");
        }
        return gateway_->resolveEndpoints(key_, ::std::move(effectiveSelector), false)
            .then([sessions = ::std::move(sessions),
                   hasRoutingKey](::tl::expected<::std::vector<::rosa::context::ServiceGateway::ResolvedEndpoint>,
                                                 ServiceGatewayFailure>
                                      resolved) -> TargetsResult {
                if (!resolved) {
                    if (hasRoutingKey) {
                        const auto reason = resolved.error().getIf<::rosa::context::ServiceGatewayError>();
                        if (reason && *reason == ::rosa::context::ServiceGatewayError::kNotFound) {
                            return Targets{};
                        }
                    }
                    return ::tl::make_unexpected(::rosa::context::makeEnvelopeFailure<Failure>(resolved.error()));
                }
                Targets targets;
                targets.reserve(resolved->size());
                for (const auto& entry : *resolved) {
                    if (entry.endpoint.kind != ::rosa::service::EndpointKind::kGrpc || !entry.endpoint.grpc ||
                        entry.endpoint.grpc->host.empty() || entry.endpoint.grpc->port == 0) {
                        return ::tl::make_unexpected(Failure(
                            ::rosa::remote::TransportError::kProtocol,
                            ::rosa::context::gatewayErrorCode(::rosa::context::ServiceGatewayError::kInvalidEndpoint),
                            "resolved endpoint is not a valid gRPC locator"));
                    }
                    const ::std::string address =
                        entry.endpoint.grpc->host + ":" + ::std::to_string(entry.endpoint.grpc->port);
                    const ::std::string targetId = !entry.key.instance.empty()
                                                       ? entry.key.instance
                                                       : (!entry.endpoint.id.empty() ? entry.endpoint.id : address);
                    try {
                        targets.emplace_back(targetId, sessions->getOrOpen(address));
                    } catch (const ::std::exception& exception) {
                        return ::tl::make_unexpected(Failure(
                            ::rosa::remote::TransportError::kDisconnected,
                            ::rosa::context::gatewayErrorCode(::rosa::context::ServiceGatewayError::kUnavailable),
                            exception.what()));
                    }
                }
                return targets;
            });
    }

    ::rosa::StateView<Targets, ::rosa::remote::TransportError> observeTargets(
        const ::rosa::remote::RouteQuery& query) override {
        auto resolver = shared_from_this();
        return ::rosa::StateView<Targets, ::rosa::remote::TransportError>::fromSource(
            [resolver = ::std::move(resolver),
             query](::rosa::StateSink<Targets, ::rosa::remote::TransportError> sink) -> ::rosa::ActivationHandle {
                struct State {
                    ::std::atomic<bool> active{true};
                    ::std::mutex mutex;
                    ::std::vector<::rosa::Subscription> connSubs;
                };
                auto state = ::std::make_shared<State>();

                auto refresh = ::std::make_shared<::std::function<void()>>();
                *refresh = [resolver, query, sink, state,
                            weakRefresh = ::std::weak_ptr<::std::function<void()>>(refresh)]() mutable {
                    if (!state->active.load(::std::memory_order_acquire)) {
                        return;
                    }
                    resolver->resolveTargets(query).then(
                        [sink, state, weakRefresh](::async::task<TargetsResult> task) mutable {
                            if (!state->active.load(::std::memory_order_acquire)) {
                                return;
                            }
                            auto resolved = task.get();
                            if (!resolved) {
                                sink.reportFault(resolved.error());
                                return;
                            }
                            auto targets = ::std::move(*resolved);
                            ::std::vector<::rosa::Subscription> nextSubs;
                            nextSubs.reserve(targets.size());
                            for (const auto& target : targets) {
                                auto sawReady = ::std::make_shared<::std::atomic<bool>>(false);
                                nextSubs.push_back(target.session.connectionState().subscribe(
                                    [state, sawReady,
                                     weakRefresh](const ::rosa::StateSnapshot<::rosa::remote::ConnectionState>& snap) {
                                        if (!state->active.load(::std::memory_order_acquire) || !snap.isCurrent()) {
                                            return;
                                        }
                                        const auto conn = snap.current();
                                        if (conn == ::rosa::remote::ConnectionState::kReady) {
                                            sawReady->store(true, ::std::memory_order_release);
                                        } else if (conn == ::rosa::remote::ConnectionState::kDisconnected &&
                                                   sawReady->exchange(false, ::std::memory_order_acq_rel)) {
                                            if (auto fn = weakRefresh.lock()) {
                                                (*fn)();
                                            }
                                        }
                                    }));
                            }
                            {
                                ::std::lock_guard<::std::mutex> lock(state->mutex);
                                if (!state->active.load(::std::memory_order_acquire)) {
                                    for (auto& sub : nextSubs) {
                                        sub.unsubscribe();
                                    }
                                    return;
                                }
                                for (auto& sub : state->connSubs) {
                                    sub.unsubscribe();
                                }
                                state->connSubs = ::std::move(nextSubs);
                            }
                            sink.set(::std::move(targets));
                        });
                };

                (*refresh)();

                return ::rosa::ActivationHandle([state, refresh]() mutable {
                    state->active.store(false, ::std::memory_order_release);
                    ::std::vector<::rosa::Subscription> subs;
                    {
                        ::std::lock_guard<::std::mutex> lock(state->mutex);
                        subs.swap(state->connSubs);
                    }
                    for (auto& sub : subs) {
                        sub.unsubscribe();
                    }
                    refresh.reset();
                });
            });
    }

   private:
    ::std::shared_ptr<::rosa::context::ServiceGateway> gateway_;
    ::std::shared_ptr<SessionPool> sessions_;
    ::rosa::service::ServiceKey key_;
    ServiceSelector selector_;
};

template <typename Service>
::std::shared_ptr<Service> makeRemoteGatewayClient(const ::std::shared_ptr<ContextRuntime>& runtime,
                                                   ::rosa::service::ServiceKey key, ServiceSelector selector) {
    using Client = typename ::rosa::remote::ServiceBinding<Service>::Client;
    auto resolver = ::std::make_shared<RegistryTargetResolver>(runtime->gateway(), runtime->sessions(),
                                                               ::std::move(key), ::std::move(selector));
    return ::std::make_shared<Client>(::std::move(resolver));
}

} // namespace rosa::context::detail
