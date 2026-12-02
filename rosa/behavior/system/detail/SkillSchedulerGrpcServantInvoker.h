// ts2x-generated: DO NOT EDIT.
#pragma once

#include <grpcpp/grpcpp.h>

#include <memory>

#include "rosa/behavior/system/SkillScheduler.h"
#include "rosa/behavior/system/detail/SystemRemoteRuntime.h"
#include "rosa/behavior/system/grpc/system.grpc.pb.h"

namespace rosa::behavior::system::detail {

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
class SkillSchedulerGrpcServantInvoker final : public ::rosa::behavior::system::grpc::SkillScheduler::AsyncService,
                                               public ::std::enable_shared_from_this<SkillSchedulerGrpcServantInvoker> {
   public:
    SkillSchedulerGrpcServantInvoker(::std::shared_ptr<::rosa::behavior::system::SkillScheduler> servant,
                                     ::grpc::ServerBuilder& builder, ::std::shared_ptr<RemoteRuntime> runtime);
    SkillSchedulerGrpcServantInvoker(const SkillSchedulerGrpcServantInvoker&) = delete;
    SkillSchedulerGrpcServantInvoker& operator=(const SkillSchedulerGrpcServantInvoker&) = delete;
    SkillSchedulerGrpcServantInvoker(SkillSchedulerGrpcServantInvoker&&) = delete;
    SkillSchedulerGrpcServantInvoker& operator=(SkillSchedulerGrpcServantInvoker&&) = delete;
    ~SkillSchedulerGrpcServantInvoker() override;

    // Arms one slot per member.  The server must already be running: the
    // service is attached to it by `BuildAndStart`, and a slot armed
    // before that has no server to be armed on.  Every completion arms the
    // next, so this is called once.
    void start();

   private:
    // One slot's state machine per member, defined beside the service that
    // arms them.  A nested class is a member, so a slot reaches the servant
    // and the runtime without the service having to publish them.

    class SkillSchedulerStartSkillSlot;
    class SkillSchedulerRestoreSkillSlot;
    class SkillSchedulerPauseSkillSlot;
    class SkillSchedulerResumeSkillSlot;
    class SkillSchedulerClearResumeInterventionSlot;
    class SkillSchedulerStopSkillSlot;
    class SkillSchedulerListInFlightSkillExecutionsSlot;
    class SkillSchedulerGetInFlightSkillExecutionSlot;
    class SkillSchedulerObserveSkillStatusSlot;
    class SkillSchedulerQueryResumeInterventionRequiredSlot;

    void arm_startSkill();
    void arm_restoreSkill();
    void arm_pauseSkill();
    void arm_resumeSkill();
    void arm_clearResumeIntervention();
    void arm_stopSkill();
    void arm_listInFlightSkillExecutions();
    void arm_getInFlightSkillExecution();
    void arm_observeSkillStatus();
    void arm_queryResumeInterventionRequired();

    ::std::shared_ptr<::rosa::behavior::system::SkillScheduler> servant_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
};

} // namespace rosa::behavior::system::detail
