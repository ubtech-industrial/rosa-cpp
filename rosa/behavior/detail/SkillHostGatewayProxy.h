// Registry metadata constants for SkillHostGateway (transport powered by rosa::remote).
#pragma once

#include <rosa/service/ServiceTypes.h>

#include <string>
#include <string_view>

namespace rosa::behavior::detail {

inline constexpr ::std::string_view kSkillHostGatewayServiceNamespace = "behavior.grpc";
inline constexpr ::std::string_view kSkillHostGatewayServiceName = "SkillHostGateway";
inline constexpr ::std::string_view kSkillHostGatewayGrpcServiceFqn = "rosa.behavior.proto.SkillHostGateway";

inline ::rosa::service::ServiceKey skillHostGatewayServiceKey(::std::string instance = {}) {
    return {::std::string(kSkillHostGatewayServiceNamespace), ::std::string(kSkillHostGatewayServiceName),
            ::std::move(instance)};
}

} // namespace rosa::behavior::detail
