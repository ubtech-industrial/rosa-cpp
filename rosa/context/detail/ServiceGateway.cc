#include "rosa/context/detail/ServiceGateway.h"

#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace rosa::context {

::tl::expected<::std::vector<detail::ResolvedService>, ServiceGatewayFailure> ServiceGateway::discover(
    const ServiceSelector& selector) const {
    if (!selector.valid()) {
        return ::tl::make_unexpected(ServiceGatewayFailure(ServiceGatewayError::kInvalidSelector, 0,
                                                           "selector contains an empty or repeated condition"));
    }
    if (!selector.namespaces() || !selector.services()) {
        return ::tl::make_unexpected(ServiceGatewayFailure(
            ServiceGatewayError::kInvalidSelector, 0,
            "discovery needs an exact namespace and service name; browsing across them is not supported"));
    }

    ::std::vector<::rosa::service::ServiceKey> queries;
    for (const auto& ns : *selector.namespaces()) {
        for (const auto& name : *selector.services()) {
            if (selector.instances()) {
                for (const auto& instance : *selector.instances()) {
                    queries.push_back(::rosa::service::ServiceKey{ns, name, instance});
                }
            } else {
                queries.push_back(::rosa::service::ServiceKey{ns, name, {}});
            }
        }
    }
    if (queries.empty()) {
        return ::tl::make_unexpected(
            ServiceGatewayFailure(ServiceGatewayError::kInvalidSelector, 0, "discovery produced no query"));
    }

    ::std::vector<detail::ResolvedService> candidates;
    for (const auto& query : queries) {
        auto resolved = resolver_->resolveServices(query).get();
        if (!resolved) {
            return ::tl::make_unexpected(mapResolverFailure(resolved.error()));
        }
        for (auto& descriptor : *resolved) {
            detail::ResolvedService service;
            service.key = query;
            service.descriptor = ::std::move(descriptor);
            fillIdentity(service);
            if (service.key.instance.empty()) {
                continue;
            }
            try {
                if (!detail::selectorMatches(selector, service)) {
                    continue;
                }
            } catch (...) {
                return ::tl::make_unexpected(
                    ServiceGatewayFailure(ServiceGatewayError::kInternal, 0, "service selector failed"));
            }
            candidates.push_back(::std::move(service));
        }
    }
    return detail::routeTargets(::std::move(candidates));
}

ServiceGatewayFailure ServiceGateway::mapResolverFailure(
    const ::rosa::Failure<::rosa::service::ResolveError, ::rosa::TransportError>& failure) {
    return failure.visit([&failure](const auto reason) {
        using Reason = ::std::decay_t<decltype(reason)>;
        ServiceGatewayError mapped = ServiceGatewayError::kInternal;
        if constexpr (::std::is_same_v<Reason, ::rosa::service::ResolveError>) {
            if (reason == ::rosa::service::ResolveError::kUnavailable) {
                mapped = ServiceGatewayError::kUnavailable;
            }
        } else {
            switch (reason) {
            case ::rosa::TransportError::kCancelled:
            case ::rosa::TransportError::kDeadlineExceeded:
            case ::rosa::TransportError::kResourceExhausted:
            case ::rosa::TransportError::kUnavailable:
                mapped = ServiceGatewayError::kUnavailable;
                break;
            case ::rosa::TransportError::kNotFound:
                mapped = ServiceGatewayError::kNotFound;
                break;
            default:
                mapped = ServiceGatewayError::kInternal;
                break;
            }
        }
        return ServiceGatewayFailure(mapped, failure.code(), failure.message());
    });
}

} // namespace rosa::context
