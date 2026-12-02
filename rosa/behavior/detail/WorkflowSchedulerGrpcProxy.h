// ts2x-generated: DO NOT EDIT.
#pragma once

#include <grpcpp/grpcpp.h>

#include <memory>
#include <utility>

#include "rosa/behavior/WorkflowScheduler.h"
#include "rosa/behavior/detail/BehaviorRemoteRuntime.h"

namespace rosa::behavior::detail {

class WorkflowSchedulerGrpcClient;

// The client half of a Remote binding.
//
// It implements the Domain interface over the channel it is given and
// the runtime whose event loop delivers its completions.  It creates no
// channel, starts no server and holds no thread: the connection, the
// queues and the executor belong to the caller, and so does driving them.
//
// A capability is opened by its first subscriber and cancelled by its
// last, so a proxy that is built and never subscribed to issues no RPC.
// Destruction cancels this proxy's unary calls. Capability
// handles independently retain their sources and active subscriptions.
class WorkflowSchedulerGrpcProxy final : public ::rosa::behavior::WorkflowScheduler {
   public:
    WorkflowSchedulerGrpcProxy(::std::shared_ptr<::grpc::Channel> channel, ::std::shared_ptr<RemoteRuntime> runtime);
    WorkflowSchedulerGrpcProxy(const WorkflowSchedulerGrpcProxy&) = delete;
    WorkflowSchedulerGrpcProxy& operator=(const WorkflowSchedulerGrpcProxy&) = delete;
    WorkflowSchedulerGrpcProxy(WorkflowSchedulerGrpcProxy&&) = delete;
    WorkflowSchedulerGrpcProxy& operator=(WorkflowSchedulerGrpcProxy&&) = delete;
    ~WorkflowSchedulerGrpcProxy() override;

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

   private:
    friend class WorkflowSchedulerGrpcClient;
    WorkflowSchedulerGrpcProxy(::std::shared_ptr<::grpc::Channel> channel, ::std::shared_ptr<RemoteRuntime> runtime,
                               ::std::shared_ptr<ClientResources> calls);

    // One shared state per capability, each of which owns the Domain handle
    // a subscriber holds and the connection that feeds it.
    struct Impl;
    ::std::unique_ptr<Impl> impl_;
};

// Owns calls and capability sources while borrowing host resources. Retained proxies remain safe after close.
class WorkflowSchedulerGrpcClient final {
   public:
    WorkflowSchedulerGrpcClient(::std::shared_ptr<::grpc::Channel> channel, ::std::shared_ptr<RemoteRuntime> runtime)
        : calls_(::std::make_shared<ClientResources>(runtime->max_client_unary())),
          proxy_(new WorkflowSchedulerGrpcProxy(::std::move(channel), ::std::move(runtime), calls_)) {
    }
    ~WorkflowSchedulerGrpcClient() {
        close();
    }
    WorkflowSchedulerGrpcClient(const WorkflowSchedulerGrpcClient&) = delete;
    WorkflowSchedulerGrpcClient& operator=(const WorkflowSchedulerGrpcClient&) = delete;
    ::std::shared_ptr<WorkflowSchedulerGrpcProxy> proxy() const {
        return proxy_;
    }
    void close() noexcept {
        calls_->close();
    }

   private:
    ::std::shared_ptr<ClientResources> calls_;
    ::std::shared_ptr<WorkflowSchedulerGrpcProxy> proxy_;
};

} // namespace rosa::behavior::detail
