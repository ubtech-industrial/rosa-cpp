// ts2x-generated: DO NOT EDIT.
#pragma once

#include <grpcpp/grpcpp.h>

#include <memory>

#include "rosa/behavior/WorkflowStore.h"
#include "rosa/behavior/detail/BehaviorRemoteRuntime.h"
#include "rosa/behavior/grpc/behavior.grpc.pb.h"

namespace rosa::behavior::detail {

// The server half of a Remote binding.
//
// It answers gRPC requests by calling the Domain implementation it is
// given.  It creates no server, starts none and owns no queue: the
// caller builds the server and the queues, drives them, and keeps this
// object alive for as long as the server answers calls.
//
// Constructing it registers it with the builder, and `start` arms one
// slot per member once the server is running; a `Request*` slot cannot
// be armed before then, because the service is only attached to a
// server by `BuildAndStart`.  The armed slots hold the Domain
// implementation and the runtime, so the caller keeps this object for
// exactly as long as it keeps those.
class WorkflowStoreGrpcServantInvoker final : public ::rosa::behavior::grpc::WorkflowStore::AsyncService,
                                              public ::std::enable_shared_from_this<WorkflowStoreGrpcServantInvoker> {
   public:
    WorkflowStoreGrpcServantInvoker(::std::shared_ptr<::rosa::behavior::WorkflowStore> servant,
                                    ::grpc::ServerBuilder& builder, ::std::shared_ptr<RemoteRuntime> runtime);
    WorkflowStoreGrpcServantInvoker(const WorkflowStoreGrpcServantInvoker&) = delete;
    WorkflowStoreGrpcServantInvoker& operator=(const WorkflowStoreGrpcServantInvoker&) = delete;
    WorkflowStoreGrpcServantInvoker(WorkflowStoreGrpcServantInvoker&&) = delete;
    WorkflowStoreGrpcServantInvoker& operator=(WorkflowStoreGrpcServantInvoker&&) = delete;
    ~WorkflowStoreGrpcServantInvoker() override;

    // Arms one slot per member.  The server must already be running: the
    // service is attached to it by `BuildAndStart`, and a slot armed
    // before that has no server to be armed on.  Every completion arms the
    // next, so this is called once.
    void start();

   private:
    // One slot's state machine per member, defined beside the service that
    // arms them.  A nested class is a member, so a slot reaches the servant
    // and the runtime without the service having to publish them.

    class WorkflowStoreCreateWorkflowSlot;
    class WorkflowStoreListWorkflowsSlot;
    class WorkflowStoreGetWorkflowSlot;
    class WorkflowStoreUpdateWorkflowSlot;
    class WorkflowStoreDeleteWorkflowsSlot;
    class WorkflowStoreChangeEventsSlot;

    void arm_createWorkflow();
    void arm_listWorkflows();
    void arm_getWorkflow();
    void arm_updateWorkflow();
    void arm_deleteWorkflows();
    void arm_changeEvents();

    ::std::shared_ptr<::rosa::behavior::WorkflowStore> servant_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
};

} // namespace rosa::behavior::detail
