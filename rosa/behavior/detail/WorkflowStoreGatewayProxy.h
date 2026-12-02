// Hand-written ROSA discovery binding over the generated gRPC client (see GENERATION_NOTES.md).
#pragma once

#include <rosa/behavior/WorkflowStore.h>
#include <rosa/context/ServiceSelector.h>
#include <rosa/service/ServiceTypes.h>

#include <memory>
#include <optional>
#include <string>
#include <string_view>

namespace rosa::context::detail {
class ContextRuntime;
}

namespace rosa::behavior {
inline constexpr ::std::string_view kWorkflowStoreServiceNamespace = "behavior.grpc";
inline constexpr ::std::string_view kWorkflowStoreServiceName = "WorkflowStore";
inline constexpr ::std::string_view kWorkflowStoreGrpcServiceFqn = "rosa.behavior.grpc.WorkflowStore";

inline ::rosa::service::ServiceKey workflowStoreServiceKey() {
    return {::std::string(kWorkflowStoreServiceNamespace), ::std::string(kWorkflowStoreServiceName), {}};
}
} // namespace rosa::behavior

namespace rosa::behavior::detail {

class WorkflowStoreGatewayProxy final : public ::rosa::behavior::WorkflowStore {
   public:
    explicit WorkflowStoreGatewayProxy(::std::shared_ptr<::rosa::context::detail::ContextRuntime> runtime,
                                       ::rosa::service::ServiceKey key, ::rosa::context::ServiceSelector selector);
    ~WorkflowStoreGatewayProxy() override;

    WorkflowStoreGatewayProxy(const WorkflowStoreGatewayProxy&) = delete;
    WorkflowStoreGatewayProxy& operator=(const WorkflowStoreGatewayProxy&) = delete;

    ::async::task<::tl::expected<::rosa::behavior::Workflow,
                                 ::rosa::Failure<::rosa::behavior::CreateWorkflowError, ::rosa::TransportError>>>
    createWorkflow(::rosa::behavior::CreateWorkflowInput input) override;

    ::async::task<::tl::expected<::std::vector<::rosa::behavior::Workflow>, ::rosa::Failure<::rosa::TransportError>>>
    listWorkflows() const override;

    ::async::task<::tl::expected<::tl::optional<::rosa::behavior::Workflow>, ::rosa::Failure<::rosa::TransportError>>>
    getWorkflow(::rosa::behavior::WorkflowId workflowId) const override;

    ::async::task<::tl::expected<::rosa::behavior::Workflow,
                                 ::rosa::Failure<::rosa::behavior::UpdateWorkflowError, ::rosa::TransportError>>>
    updateWorkflow(::rosa::behavior::WorkflowId workflowId, ::rosa::behavior::UpdateWorkflowInput input) override;

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::behavior::DeleteWorkflowError, ::rosa::TransportError>>>
    deleteWorkflows(::std::unordered_set<::std::string> workflowIds) override;

    ::rosa::EventStream<::rosa::behavior::WorkflowChangeEvent, ::rosa::Issue<::rosa::TransportError>> changeEvents()
        const override;

   public:
    struct Impl;

   private:
    ::std::unique_ptr<Impl> impl_;
};

} // namespace rosa::behavior::detail
