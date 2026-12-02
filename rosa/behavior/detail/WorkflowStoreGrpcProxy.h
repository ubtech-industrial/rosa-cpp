// ts2x-generated: DO NOT EDIT.
#pragma once

#include <grpcpp/grpcpp.h>

#include <memory>
#include <utility>

#include "rosa/behavior/WorkflowStore.h"
#include "rosa/behavior/detail/BehaviorRemoteRuntime.h"

namespace rosa::behavior::detail {

class WorkflowStoreGrpcClient;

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
class WorkflowStoreGrpcProxy final : public ::rosa::behavior::WorkflowStore {
   public:
    WorkflowStoreGrpcProxy(::std::shared_ptr<::grpc::Channel> channel, ::std::shared_ptr<RemoteRuntime> runtime);
    WorkflowStoreGrpcProxy(const WorkflowStoreGrpcProxy&) = delete;
    WorkflowStoreGrpcProxy& operator=(const WorkflowStoreGrpcProxy&) = delete;
    WorkflowStoreGrpcProxy(WorkflowStoreGrpcProxy&&) = delete;
    WorkflowStoreGrpcProxy& operator=(WorkflowStoreGrpcProxy&&) = delete;
    ~WorkflowStoreGrpcProxy() override;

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

   private:
    friend class WorkflowStoreGrpcClient;
    WorkflowStoreGrpcProxy(::std::shared_ptr<::grpc::Channel> channel, ::std::shared_ptr<RemoteRuntime> runtime,
                           ::std::shared_ptr<ClientResources> calls);

    // One shared state per capability, each of which owns the Domain handle
    // a subscriber holds and the connection that feeds it.
    struct Impl;
    ::std::unique_ptr<Impl> impl_;
};

// Owns calls and capability sources while borrowing host resources. Retained proxies remain safe after close.
class WorkflowStoreGrpcClient final {
   public:
    WorkflowStoreGrpcClient(::std::shared_ptr<::grpc::Channel> channel, ::std::shared_ptr<RemoteRuntime> runtime)
        : calls_(::std::make_shared<ClientResources>(runtime->max_client_unary())),
          proxy_(new WorkflowStoreGrpcProxy(::std::move(channel), ::std::move(runtime), calls_)) {
    }
    ~WorkflowStoreGrpcClient() {
        close();
    }
    WorkflowStoreGrpcClient(const WorkflowStoreGrpcClient&) = delete;
    WorkflowStoreGrpcClient& operator=(const WorkflowStoreGrpcClient&) = delete;
    ::std::shared_ptr<WorkflowStoreGrpcProxy> proxy() const {
        return proxy_;
    }
    void close() noexcept {
        calls_->close();
    }

   private:
    ::std::shared_ptr<ClientResources> calls_;
    ::std::shared_ptr<WorkflowStoreGrpcProxy> proxy_;
};

} // namespace rosa::behavior::detail
