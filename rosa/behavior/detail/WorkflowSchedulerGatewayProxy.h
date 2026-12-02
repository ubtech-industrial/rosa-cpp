// Hand-written ROSA binding for the generated gRPC client (see GENERATION_NOTES.md).
#pragma once

#include <rosa/behavior/WorkflowScheduler.h>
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
inline constexpr ::std::string_view kWorkflowSchedulerServiceNamespace = "behavior.grpc";
inline constexpr ::std::string_view kWorkflowSchedulerServiceName = "WorkflowScheduler";
inline constexpr ::std::string_view kWorkflowSchedulerGrpcServiceFqn = "rosa.behavior.grpc.WorkflowScheduler";

inline ::rosa::service::ServiceKey workflowSchedulerServiceKey() {
    return {::std::string(kWorkflowSchedulerServiceNamespace), ::std::string(kWorkflowSchedulerServiceName), {}};
}
} // namespace rosa::behavior

namespace rosa::behavior::detail {

class WorkflowSchedulerGatewayProxy final : public ::rosa::behavior::WorkflowScheduler {
   public:
    explicit WorkflowSchedulerGatewayProxy(::std::shared_ptr<::rosa::context::detail::ContextRuntime> runtime,
                                           ::rosa::service::ServiceKey key, ::rosa::context::ServiceSelector selector);
    ~WorkflowSchedulerGatewayProxy() override;

    WorkflowSchedulerGatewayProxy(const WorkflowSchedulerGatewayProxy&) = delete;
    WorkflowSchedulerGatewayProxy& operator=(const WorkflowSchedulerGatewayProxy&) = delete;

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::behavior::StartWorkflowError, ::rosa::TransportError>>>
    startWorkflow(::rosa::behavior::WorkflowId workflowId) override;

    ::async::task<
        ::tl::expected<void, ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>>
    pauseWorkflow(::rosa::behavior::WorkflowId workflowId) override;

    ::async::task<
        ::tl::expected<void, ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>>
    restoreWorkflow(::rosa::behavior::WorkflowId workflowId) override;

    ::async::task<
        ::tl::expected<void, ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>>
    resumeWorkflow(::rosa::behavior::WorkflowId workflowId) override;

    ::async::task<
        ::tl::expected<void, ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>>
    clearWorkflowResumeIntervention(::rosa::behavior::WorkflowId workflowId) override;

    ::async::task<
        ::tl::expected<void, ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>>
    stopWorkflow(::rosa::behavior::WorkflowId workflowId) override;

    ::rosa::StateView<::tl::optional<::rosa::behavior::WorkflowStatus>, ::rosa::Issue<::rosa::TransportError>>
    inFlightWorkflowStatus() const override;

    ::rosa::StateView<::rosa::behavior::WorkflowStatus,
                      ::rosa::Issue<::rosa::behavior::WorkflowObservationError, ::rosa::TransportError>>
    observeWorkflowStatus(::rosa::behavior::WorkflowId workflowId) const override;

   public:
    struct Impl;

   private:
    ::std::unique_ptr<Impl> impl_;
};

} // namespace rosa::behavior::detail
