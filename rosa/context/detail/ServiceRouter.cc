#include "rosa/context/detail/ServiceRouter.h"

#include <algorithm>
#include <string>
#include <utility>

namespace rosa::context::detail {
namespace {

::std::string identityOf(const ::rosa::service::ServiceKey& key) {
    ::std::string identity;
    identity.reserve(key.ns.size() + key.name.size() + key.instance.size() + 2);
    identity.append(key.ns);
    identity.push_back('\0');
    identity.append(key.name);
    identity.push_back('\0');
    identity.append(key.instance);
    return identity;
}

bool sameOptionalGrpc(const ::tl::optional<::rosa::service::GrpcLocator>& left,
                      const ::tl::optional<::rosa::service::GrpcLocator>& right) {
    if (!left || !right) {
        return left.has_value() == right.has_value();
    }
    return left->host == right->host && left->port == right->port && left->serviceFqn == right->serviceFqn;
}

bool sameOptionalIceoryx2(const ::tl::optional<::rosa::service::Iceoryx2Locator>& left,
                          const ::tl::optional<::rosa::service::Iceoryx2Locator>& right) {
    if (!left || !right) {
        return left.has_value() == right.has_value();
    }
    return left->domain == right->domain && left->serviceName == right->serviceName;
}

bool sameEndpoint(const ::rosa::service::Endpoint& left, const ::rosa::service::Endpoint& right) {
    return left.id == right.id && left.scope == right.scope && left.kind == right.kind &&
           sameOptionalGrpc(left.grpc, right.grpc) && sameOptionalIceoryx2(left.iceoryx2, right.iceoryx2);
}

// Two records with the same complete identity describe the same provider when
// they advertise the same endpoints and attributes. Re-observing that record
// is a duplicate, not a conflict.
bool sameDescriptor(const ::rosa::service::ServiceDescriptor& left, const ::rosa::service::ServiceDescriptor& right) {
    if (left.endpoints.size() != right.endpoints.size() || left.attributes != right.attributes) {
        return false;
    }
    for (const auto& endpoint : left.endpoints) {
        const auto found =
            ::std::find_if(right.endpoints.begin(), right.endpoints.end(),
                           [&endpoint](const auto& candidate) { return sameEndpoint(endpoint, candidate); });
        if (found == right.endpoints.end()) {
            return false;
        }
    }
    return true;
}

} // namespace

::tl::expected<::std::vector<ResolvedService>, ServiceGatewayFailure> routeTargets(
    ::std::vector<ResolvedService> candidates) {
    ::std::vector<ResolvedService> targets;
    targets.reserve(candidates.size());
    ::std::vector<ResolvedService> seen;

    for (auto& candidate : candidates) {
        // Only a complete identity can prove a conflict. A wildcard record
        // whose instance is unknown is kept as its own target.
        if (!candidate.key.instance.empty()) {
            const auto duplicate = ::std::find_if(seen.begin(), seen.end(), [&candidate](const auto& prior) {
                return identityOf(prior.key) == identityOf(candidate.key);
            });
            if (duplicate != seen.end()) {
                // The same valid record observed twice is deduplicated: it is
                // still one provider and must be called once. Conflicting
                // records for the same identity are an error.
                if (!sameDescriptor(duplicate->descriptor, candidate.descriptor)) {
                    return ::tl::make_unexpected(
                        ServiceGatewayFailure(ServiceGatewayError::kIdentityConflict,
                                              gatewayErrorCode(ServiceGatewayError::kIdentityConflict),
                                              "the same service identity was discovered with conflicting records"));
                }
                continue;
            }
            seen.push_back(candidate);
        }
        targets.push_back(::std::move(candidate));
    }
    return targets;
}

} // namespace rosa::context::detail
