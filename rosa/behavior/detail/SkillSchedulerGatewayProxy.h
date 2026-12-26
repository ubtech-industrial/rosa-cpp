// Registry metadata constants for SkillScheduler (transport powered by rosa::remote).
#pragma once

#include <rosa/service/ServiceTypes.h>

#include <string>
#include <string_view>

namespace rosa::behavior {

inline constexpr ::std::string_view kSkillSchedulerServiceNamespace = "behavior.grpc";
inline constexpr ::std::string_view kSkillSchedulerServiceName = "SkillScheduler";
inline constexpr ::std::string_view kSkillSchedulerGrpcServiceFqn = "rosa.behavior.proto.SkillScheduler";

inline ::rosa::service::ServiceKey skillSchedulerServiceKey(::std::string instance = {}) {
    return {::std::string(kSkillSchedulerServiceNamespace), ::std::string(kSkillSchedulerServiceName),
            ::std::move(instance)};
}

} // namespace rosa::behavior
