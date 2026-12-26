// Registry metadata constants for SkillCatalog (transport powered by rosa::remote).
#pragma once

#include <rosa/service/ServiceTypes.h>

#include <string>
#include <string_view>

namespace rosa::behavior {

inline constexpr ::std::string_view kSkillCatalogServiceNamespace = "behavior.grpc";
inline constexpr ::std::string_view kSkillCatalogServiceName = "SkillCatalog";
inline constexpr ::std::string_view kSkillCatalogGrpcServiceFqn = "rosa.behavior.proto.SkillCatalog";

inline ::rosa::service::ServiceKey skillCatalogServiceKey(::std::string instance = {}) {
    return {::std::string(kSkillCatalogServiceNamespace), ::std::string(kSkillCatalogServiceName),
            ::std::move(instance)};
}

} // namespace rosa::behavior
