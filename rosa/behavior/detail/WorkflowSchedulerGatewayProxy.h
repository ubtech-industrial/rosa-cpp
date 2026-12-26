// Registry metadata constants for WorkflowScheduler (transport powered by rosa::remote).
#pragma once

#include <rosa/service/ServiceTypes.h>

#include <string>
#include <string_view>

namespace rosa::behavior {

inline constexpr ::std::string_view kWorkflowSchedulerServiceNamespace = "behavior.grpc";
inline constexpr ::std::string_view kWorkflowSchedulerServiceName = "WorkflowScheduler";
inline constexpr ::std::string_view kWorkflowSchedulerGrpcServiceFqn = "rosa.behavior.proto.WorkflowScheduler";

inline ::rosa::service::ServiceKey workflowSchedulerServiceKey(::std::string instance = {}) {
    return {::std::string(kWorkflowSchedulerServiceNamespace), ::std::string(kWorkflowSchedulerServiceName),
            ::std::move(instance)};
}

} // namespace rosa::behavior
