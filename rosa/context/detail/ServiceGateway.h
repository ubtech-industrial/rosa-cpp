#pragma once

#include <async++.h>
#include <rosa/ErrorHandling.h>
#include <rosa/context/ServiceSelector.h>
#include <rosa/context/detail/GatewayErrors.h>
#include <rosa/context/detail/InvocationOptions.h>
#include <rosa/context/detail/ResolvedService.h>
#include <rosa/context/detail/SelectorMatcher.h>
#include <rosa/context/detail/ServiceRouter.h>
#include <rosa/service/Discovery.h>

#include <algorithm>
#include <atomic>
#include <cassert>
#include <functional>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <tl/expected.hpp>
#include <tl/optional.hpp>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

namespace rosa::context {

class EndpointRouter {
   protected:
    EndpointRouter() = default;

   public:
    EndpointRouter(const EndpointRouter&) = delete;
    EndpointRouter& operator=(const EndpointRouter&) = delete;
    virtual ~EndpointRouter() = default;

    virtual ::tl::expected<::rosa::service::Endpoint, ServiceGatewayFailure> select(
        const ::rosa::service::ServiceKey& key, const ::std::vector<::rosa::service::Endpoint>& endpoints) const = 0;
};

template <typename T>
struct ServiceHandle final {
    ::rosa::service::ServiceKey key;
    ::std::shared_ptr<T> proxy;
};

namespace detail {

// The task a call policy produces for one service type, invocation shape and
// envelope mapper. The gateway uses it so both invoke() and the policies agree
// on one result type.
template <typename Policy, typename T, typename Invocation, typename MapFailure>
using PolicyTaskOf = ::std::decay_t<decltype(::std::declval<const Policy&>()(
    ::std::declval<::std::vector<ServiceHandle<T>>>(), ::std::declval<Invocation>(),
    ::std::declval<const InvocationOptions&>(), ::std::declval<MapFailure&>()))>;

} // namespace detail

// Shared implementation behind generated XxxGatewayProxy classes. It owns all
// transport-independent mechanics: discovery, filtering, identity
// deduplication, endpoint routing, endpoint-proxy construction, fan-out and
// policy-based reduction. It never decides a method policy itself; the caller
// passes the binding's policy (default Single).
class ServiceGateway final {
   public:
    explicit ServiceGateway(::std::shared_ptr<::rosa::service::ServiceResolver> resolver,
                            ::std::shared_ptr<EndpointRouter> router)
        : resolver_(::std::move(resolver)), router_(::std::move(router)) {
        if (!resolver_ || !router_) {
            throw ::std::invalid_argument("ServiceGateway needs a resolver and router");
        }
    }

    template <typename T, typename ProxyFactory, typename Invocation, typename Policy, typename MapGatewayFailure>
    auto invoke(::rosa::service::ServiceKey key, ProxyFactory proxyFactory, Invocation invocation, Policy policy,
                MapGatewayFailure mapGatewayFailure, ServiceSelector selector = {},
                InvocationOptions options = {}) const
        -> ::async::task<typename detail::PolicyTaskOf<Policy, T, Invocation, MapGatewayFailure>::result_type> {
        using PolicyTask = detail::PolicyTaskOf<Policy, T, Invocation, MapGatewayFailure>;
        using DomainResult = typename PolicyTask::result_type;

        ServiceSelector snapshotSelector = selector;
        return resolveTargets<T>(::std::move(key), ::std::move(proxyFactory), std::move(snapshotSelector),
                                 !Policy::kFanoutAll)
            .then([invocation = ::std::move(invocation), policy = ::std::move(policy), options,
                   mapGatewayFailure = ::std::move(mapGatewayFailure)](TargetResult<T> targets) mutable -> PolicyTask {
                if (!targets) {
                    return ::async::make_task(DomainResult(::tl::make_unexpected(mapGatewayFailure(targets.error()))));
                }
                // The method policy is validated against the fixed snapshot
                // before any provider is called: a default-Single method that
                // matched several providers must not invoke any of them.
                if (!Policy::kFanoutAll && targets->size() > 1) {
                    return ::async::make_task(DomainResult(::tl::make_unexpected(mapGatewayFailure(
                        ServiceGatewayFailure(ServiceGatewayError::kMultipleCandidates,
                                              gatewayErrorCode(ServiceGatewayError::kMultipleCandidates),
                                              "a single-target method matched multiple providers")))));
                }
                return policy(::std::move(*targets), ::std::move(invocation), options, mapGatewayFailure);
            });
    }

    // Resolve one selected provider and return a proxy whose lifetime belongs
    // to the caller. Capability methods (EventStream/StateView/Reader/Lease/
    // Loan) are Single-only: zero providers is NotFound, several providers is
    // MultipleCandidates, and neither creates a subscription or borrow.
    template <typename T, typename ProxyFactory>
    ::async::task<::tl::expected<::std::shared_ptr<T>, ServiceGatewayFailure>> resolveOne(
        ::rosa::service::ServiceKey key, ProxyFactory proxyFactory, ServiceSelector selector = {}) const {
        return resolveTargets<T>(::std::move(key), ::std::move(proxyFactory), std::move(selector), true)
            .then([](TargetResult<T> targets) -> ::tl::expected<::std::shared_ptr<T>, ServiceGatewayFailure> {
                if (!targets) {
                    return ::tl::make_unexpected(::std::move(targets.error()));
                }
                if (targets->size() > 1) {
                    return ::tl::make_unexpected(
                        ServiceGatewayFailure(ServiceGatewayError::kMultipleCandidates,
                                              gatewayErrorCode(ServiceGatewayError::kMultipleCandidates),
                                              "a capability method matched multiple providers"));
                }
                return ::std::move(targets->front().proxy);
            });
    }

    // Blocking form for channels whose public contract is synchronous, such
    // as the on-board shared-memory services. Must not be called from the
    // transport completion-queue thread.
    template <typename T, typename ProxyFactory>
    ::tl::expected<::std::shared_ptr<T>, ServiceGatewayFailure> resolveOneBlocking(
        ::rosa::service::ServiceKey key, ProxyFactory proxyFactory, ServiceSelector selector = {}) const {
        return resolveOne<T>(::std::move(key), ::std::move(proxyFactory), ::std::move(selector)).get();
    }

    // Blocking form of the whole target snapshot. The synchronous channels
    // use it to call every matched provider themselves.
    template <typename T, typename ProxyFactory>
    ::tl::expected<::std::vector<ServiceHandle<T>>, ServiceGatewayFailure> resolveAllBlocking(
        ::rosa::service::ServiceKey key, ProxyFactory proxyFactory, ServiceSelector selector = {}) const {
        return resolveTargets<T>(::std::move(key), ::std::move(proxyFactory), ::std::move(selector), false).get();
    }

    struct ResolvedEndpoint final {
        ::rosa::service::ServiceKey key;
        ::rosa::service::Endpoint endpoint;
    };

    // Resolves matched providers and their selected endpoints using the full
    // ServiceGateway pipeline (selector compatibility, dedup, identity conflict,
    // contract version, channel/protocolFqn filtering, and endpoint routing).
    ::async::task<::tl::expected<::std::vector<ResolvedEndpoint>, ServiceGatewayFailure>> resolveEndpoints(
        ::rosa::service::ServiceKey key, ServiceSelector selector = {}, bool requireUnique = false) const {
        return resolveTargets<::rosa::service::Endpoint>(
                   ::std::move(key),
                   [](const ::rosa::service::Endpoint& endpoint)
                       -> ::tl::expected<::std::shared_ptr<::rosa::service::Endpoint>, ServiceGatewayFailure> {
                       return ::std::make_shared<::rosa::service::Endpoint>(endpoint);
                   },
                   ::std::move(selector), requireUnique)
            .then([](TargetResult<::rosa::service::Endpoint> targets)
                      -> ::tl::expected<::std::vector<ResolvedEndpoint>, ServiceGatewayFailure> {
                if (!targets) {
                    return ::tl::make_unexpected(::std::move(targets.error()));
                }
                ::std::vector<ResolvedEndpoint> resolved;
                resolved.reserve(targets->size());
                for (auto& handle : *targets) {
                    resolved.push_back(ResolvedEndpoint{::std::move(handle.key), *handle.proxy});
                }
                return resolved;
            });
    }

    // Control-plane discovery without a typed binding. The current Registry
    // query needs one namespace and one service name, so a selector that does
    // not name both is rejected instead of pretending to browse everything.
    ::tl::expected<::std::vector<detail::ResolvedService>, ServiceGatewayFailure> discover(
        const ServiceSelector& selector) const;

   private:
    template <typename T>
    using TargetResult = ::tl::expected<::std::vector<ServiceHandle<T>>, ServiceGatewayFailure>;

    using ResolveResult = ::tl::expected<
        ::std::vector<::rosa::service::ServiceDescriptor>,
        ::rosa::ErrorInfo<::rosa::ErrorSet<::rosa::service::ResolveError, ::rosa::remote::TransportError>>>;

    static ::std::vector<::rosa::service::ServiceKey> queryKeys(const ::rosa::service::ServiceKey& key,
                                                                const ServiceSelector& selector) {
        ::std::vector<::rosa::service::ServiceKey> queries;
        if (selector.instances()) {
            for (const auto& instance : *selector.instances()) {
                if (!key.instance.empty() && key.instance != instance) {
                    continue;
                }
                ::rosa::service::ServiceKey query = key;
                query.instance = instance;
                queries.push_back(::std::move(query));
            }
            return queries;
        }
        queries.push_back(key);
        return queries;
    }

    static bool fillIdentity(detail::ResolvedService& service) {
        const auto found = service.descriptor.attributes.find(::std::string(detail::kInstanceAttribute));
        if (!service.key.instance.empty()) {
            return found == service.descriptor.attributes.end() || found->second == service.key.instance;
        }
        if (found != service.descriptor.attributes.end() && !found->second.empty()) {
            service.key.instance = found->second;
        }
        return true;
    }

    template <typename T, typename ProxyFactory>
    static TargetResult<T> materialize(::std::vector<detail::ResolvedService> services,
                                       const ::std::shared_ptr<EndpointRouter>& router,
                                       const ::std::shared_ptr<ProxyFactory>& factory,
                                       const ServiceSelector& selector) {
        ::std::vector<ServiceHandle<T>> targets;
        targets.reserve(services.size());
        for (auto& service : services) {
            auto& endpoints = service.descriptor.endpoints;
            endpoints.erase(::std::remove_if(endpoints.begin(), endpoints.end(),
                                             [&selector](const auto& endpoint) {
                                                 if (!selector.channel()) {
                                                     return false;
                                                 }
                                                 if (endpoint.kind != *selector.channel()) {
                                                     return true;
                                                 }
                                                 if (endpoint.kind == ::rosa::service::EndpointKind::kGrpc) {
                                                     return !endpoint.grpc || endpoint.iceoryx2 ||
                                                            endpoint.grpc->host.empty() || endpoint.grpc->port == 0 ||
                                                            (!selector.protocolFqn().empty() &&
                                                             endpoint.grpc->serviceFqn != selector.protocolFqn());
                                                 }
                                                 return endpoint.scope != ::rosa::service::EndpointScope::kIntraHost ||
                                                        !endpoint.iceoryx2 || endpoint.grpc;
                                             }),
                            endpoints.end());
            // Exactly one endpoint per provider. A binding that cannot use the
            // selected endpoint fails this provider here; it never tries the
            // next endpoint or the other channel.
            auto endpoint = router->select(service.key, service.descriptor.endpoints);
            if (!endpoint) {
                return ::tl::make_unexpected(ServiceGatewayFailure(
                    ServiceGatewayError::kInvalidEndpoint, gatewayErrorCode(ServiceGatewayError::kInvalidEndpoint),
                    endpoint.error().message()));
            }
            auto proxy = (*factory)(*endpoint);
            if (!proxy) {
                return ::tl::make_unexpected(ServiceGatewayFailure(
                    ServiceGatewayError::kInvalidEndpoint, gatewayErrorCode(ServiceGatewayError::kInvalidEndpoint),
                    proxy.error().message()));
            }
            if (!*proxy) {
                return ::tl::make_unexpected(ServiceGatewayFailure(ServiceGatewayError::kInternal,
                                                                   gatewayErrorCode(ServiceGatewayError::kInternal),
                                                                   "proxy factory returned success with a null proxy"));
            }
            // Generated endpoint factories own transport resources such as a
            // gRPC completion queue. Keep the factory with every selected
            // proxy, including proxies returned to long-lived StateView and
            // EventStream adapters.
            auto lifetime = ::std::make_shared<::std::pair<::std::shared_ptr<T>, ::std::shared_ptr<ProxyFactory>>>(
                ::std::move(*proxy), factory);
            targets.push_back(
                ServiceHandle<T>{::std::move(service.key), ::std::shared_ptr<T>(lifetime, lifetime->first.get())});
        }

        if (targets.empty()) {
            return ::tl::make_unexpected(ServiceGatewayFailure(ServiceGatewayError::kNotFound,
                                                               gatewayErrorCode(ServiceGatewayError::kNotFound),
                                                               "no service instances were found"));
        }
        return targets;
    }

    template <typename T, typename ProxyFactory>
    ::async::task<TargetResult<T>> resolveTargets(::rosa::service::ServiceKey key, ProxyFactory proxyFactory,
                                                  ServiceSelector selector, bool requireUnique) const {
        ::std::string reason;
        if (!detail::selectorCompatible(selector, key, &reason)) {
            return ::async::make_task(TargetResult<T>(::tl::make_unexpected(
                ServiceGatewayFailure(ServiceGatewayError::kInvalidSelector,
                                      gatewayErrorCode(ServiceGatewayError::kInvalidSelector), ::std::move(reason)))));
        }

        auto queries = queryKeys(key, selector);
        if (queries.size() > kMaxResolutionQueries) {
            return ::async::make_task(TargetResult<T>(::tl::make_unexpected(ServiceGatewayFailure(
                ServiceGatewayError::kResourceExhausted, gatewayErrorCode(ServiceGatewayError::kResourceExhausted),
                "too many resolver queries for one call"))));
        }
        if (queries.empty()) {
            return ::async::make_task(TargetResult<T>(::tl::make_unexpected(
                ServiceGatewayFailure(ServiceGatewayError::kNotFound, gatewayErrorCode(ServiceGatewayError::kNotFound),
                                      "no service instances were found"))));
        }

        const auto resolutionGate = resolutionGate_;
        if (resolutionGate->fetch_add(1) + 1 > kMaxInFlightResolutions) {
            resolutionGate->fetch_sub(1);
            return ::async::make_task(TargetResult<T>(::tl::make_unexpected(ServiceGatewayFailure(
                ServiceGatewayError::kResourceExhausted, gatewayErrorCode(ServiceGatewayError::kResourceExhausted),
                "resolver resources are exhausted"))));
        }
        ::std::shared_ptr<void> releaseResolution(nullptr,
                                                  [resolutionGate](void*) noexcept { resolutionGate->fetch_sub(1); });

        auto router = router_;
        auto factory = ::std::make_shared<ProxyFactory>(::std::move(proxyFactory));
        ::std::vector<::async::task<ResolveResult>> tasks;
        tasks.reserve(queries.size());
        for (const auto& query : queries) {
            tasks.push_back(resolver_->resolveServices(query));
        }

        return ::async::when_all(tasks.begin(), tasks.end())
            .then([router, selector = ::std::move(selector), factory = ::std::move(factory),
                   queries = ::std::move(queries), requireUnique, releaseResolution](
                      ::std::vector<::async::task<ResolveResult>> completed) mutable -> TargetResult<T> {
                (void)releaseResolution;
                ::std::vector<detail::ResolvedService> observed;
                for (::std::size_t index = 0; index < completed.size(); ++index) {
                    auto resolved = completed[index].get();
                    if (!resolved) {
                        return ::tl::make_unexpected(mapResolverFailure(resolved.error()));
                    }
                    for (auto& descriptor : *resolved) {
                        detail::ResolvedService service;
                        service.key = queries[index];
                        service.descriptor = ::std::move(descriptor);
                        if (!fillIdentity(service)) {
                            return ::tl::make_unexpected(ServiceGatewayFailure(
                                ServiceGatewayError::kIdentityConflict,
                                gatewayErrorCode(ServiceGatewayError::kIdentityConflict),
                                "the descriptor instance disagrees with the Registry query identity"));
                        }
                        // A record without a published identity cannot be
                        // deduplicated and is not a target.
                        if (service.key.instance.empty()) {
                            continue;
                        }
                        observed.push_back(::std::move(service));
                    }
                }

                // Identity conflicts are checked on the raw ownership records,
                // before attributes or contract version can hide them.
                auto routed = detail::routeTargets(::std::move(observed));
                if (!routed) {
                    return ::tl::make_unexpected(::std::move(routed.error()));
                }

                // Attribute and instance conditions select the usable
                // providers. No record after this filter is NotFound.
                ::std::vector<detail::ResolvedService> selected;
                selected.reserve(routed->size());
                for (auto& service : *routed) {
                    if (detail::selectorMatches(selector, service)) {
                        selected.push_back(::std::move(service));
                    }
                }
                if (selected.empty()) {
                    return ::tl::make_unexpected(ServiceGatewayFailure(ServiceGatewayError::kNotFound,
                                                                       gatewayErrorCode(ServiceGatewayError::kNotFound),
                                                                       "no service instances were found"));
                }

                // Exact version only. Records that are missing the version or
                // carry another version do not participate in the count; when
                // no exact match remains the result is ContractVersionMismatch,
                // not NotFound.
                const auto& expectedContractVersion = selector.contractVersion();
                ::std::vector<detail::ResolvedService> matched;
                matched.reserve(selected.size());
                if (expectedContractVersion.empty()) {
                    matched = ::std::move(selected);
                } else {
                    for (auto& service : selected) {
                        const auto version = service.descriptor.attributes.find("rosa.contract_version");
                        if (version != service.descriptor.attributes.end() &&
                            version->second == expectedContractVersion) {
                            matched.push_back(::std::move(service));
                        }
                    }
                    if (matched.empty()) {
                        return ::tl::make_unexpected(ServiceGatewayFailure(
                            ServiceGatewayError::kContractVersionMismatch,
                            gatewayErrorCode(ServiceGatewayError::kContractVersionMismatch),
                            "every discovered provider has a missing or mismatched contract version"));
                    }
                }

                // Single uniqueness is decided before endpoint validation:
                // several compatible providers are MultipleCandidates even if
                // one of their endpoints would be unusable.
                if (requireUnique && matched.size() > 1) {
                    return ::tl::make_unexpected(
                        ServiceGatewayFailure(ServiceGatewayError::kMultipleCandidates,
                                              gatewayErrorCode(ServiceGatewayError::kMultipleCandidates),
                                              "a single-target method matched multiple providers"));
                }
                return materialize<T>(::std::move(matched), router, factory, selector);
            });
    }

    static ServiceGatewayFailure mapResolverFailure(
        const ::rosa::ErrorInfo<::rosa::ErrorSet<::rosa::service::ResolveError, ::rosa::remote::TransportError>>&
            failure);

    ::std::shared_ptr<::rosa::service::ServiceResolver> resolver_;
    ::std::shared_ptr<EndpointRouter> router_;
    ::std::shared_ptr<::std::atomic<::std::size_t>> resolutionGate_ =
        ::std::make_shared<::std::atomic<::std::size_t>>(0);
    static constexpr ::std::size_t kMaxResolutionQueries = 64;
    static constexpr ::std::size_t kMaxInFlightResolutions = 64;
};

} // namespace rosa::context
