#include "rosa/context/detail/EndpointRouting.h"

#include <algorithm>
#include <string_view>
#include <tuple>
#include <utility>

namespace rosa::context {

PreferredEndpointRouter::PreferredEndpointRouter(::std::vector<::rosa::service::EndpointKind> kindPreference,
                                                 ::std::vector<::rosa::service::EndpointScope> scopePreference)
    : kindPreference_(::std::move(kindPreference)), scopePreference_(::std::move(scopePreference)) {
}

::tl::expected<::rosa::service::Endpoint, ServiceGatewayFailure> PreferredEndpointRouter::select(
    const ::rosa::service::ServiceKey&, const ::std::vector<::rosa::service::Endpoint>& endpoints) const {
    for (const auto preferredScope : scopePreference_) {
        for (const auto preferredKind : kindPreference_) {
            const auto order = [](const auto& endpoint) {
                return ::std::make_tuple(endpoint.kind, endpoint.scope, endpoint.id,
                                         endpoint.grpc ? endpoint.grpc->host : ::std::string{},
                                         endpoint.grpc ? endpoint.grpc->port : 0,
                                         endpoint.iceoryx2 ? endpoint.iceoryx2->serviceName : ::std::string{});
            };
            auto found = endpoints.end();
            for (auto candidate = endpoints.begin(); candidate != endpoints.end(); ++candidate) {
                if (candidate->kind == preferredKind && candidate->scope == preferredScope &&
                    (found == endpoints.end() || order(*candidate) < order(*found))) {
                    found = candidate;
                }
            }
            if (found != endpoints.end()) {
                return *found;
            }
        }
    }
    return ::tl::make_unexpected(
        ServiceGatewayFailure(ServiceGatewayError::kNotFound, 0, "no endpoint matched the routing policy"));
}

} // namespace rosa::context
