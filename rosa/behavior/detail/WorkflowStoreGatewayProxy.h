// Registry metadata constants for WorkflowStore (transport powered by rosa::remote).
#pragma once

#include <rosa/service/ServiceTypes.h>

#include <string>
#include <string_view>

namespace rosa::behavior {

inline constexpr ::std::string_view kWorkflowStoreServiceNamespace = "behavior.grpc";
inline constexpr ::std::string_view kWorkflowStoreServiceName = "WorkflowStore";
inline constexpr ::std::string_view kWorkflowStoreGrpcServiceFqn = "rosa.behavior.proto.WorkflowStore";

inline ::rosa::service::ServiceKey workflowStoreServiceKey(::std::string instance = {}) {
    return {::std::string(kWorkflowStoreServiceNamespace), ::std::string(kWorkflowStoreServiceName),
            ::std::move(instance)};
}

} // namespace rosa::behavior
