#pragma once

#include <rosa/context/detail/ServiceGateway.h>

#include <vector>

namespace rosa::context {

// Deterministic routing by caller-provided transport and scope preference.
// Health-aware routing can provide another EndpointRouter adapter later.
class PreferredEndpointRouter final : public EndpointRouter {
   public:
    PreferredEndpointRouter(::std::vector<::rosa::service::EndpointKind> kindPreference,
                            ::std::vector<::rosa::service::EndpointScope> scopePreference);

    ::tl::expected<::rosa::service::Endpoint, ServiceGatewayFailure> select(
        const ::rosa::service::ServiceKey& key,
        const ::std::vector<::rosa::service::Endpoint>& endpoints) const override;

   private:
    ::std::vector<::rosa::service::EndpointKind> kindPreference_;
    ::std::vector<::rosa::service::EndpointScope> scopePreference_;
};

} // namespace rosa::context
