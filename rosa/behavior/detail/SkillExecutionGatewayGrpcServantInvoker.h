// ts2x-generated: DO NOT EDIT.
#pragma once

#include <grpcpp/grpcpp.h>

#include <memory>

#include "rosa/behavior/detail/BehaviorRemoteRuntime.h"
#include "rosa/behavior/detail/SkillExecutionGateway.h"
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
class SkillExecutionGatewayGrpcServantInvoker final
    : public ::rosa::behavior::grpc::SkillExecutionGateway::AsyncService,
      public ::std::enable_shared_from_this<SkillExecutionGatewayGrpcServantInvoker> {
   public:
    SkillExecutionGatewayGrpcServantInvoker(::std::shared_ptr<::rosa::behavior::detail::SkillExecutionGateway> servant,
                                            ::grpc::ServerBuilder& builder, ::std::shared_ptr<RemoteRuntime> runtime);
    SkillExecutionGatewayGrpcServantInvoker(const SkillExecutionGatewayGrpcServantInvoker&) = delete;
    SkillExecutionGatewayGrpcServantInvoker& operator=(const SkillExecutionGatewayGrpcServantInvoker&) = delete;
    SkillExecutionGatewayGrpcServantInvoker(SkillExecutionGatewayGrpcServantInvoker&&) = delete;
    SkillExecutionGatewayGrpcServantInvoker& operator=(SkillExecutionGatewayGrpcServantInvoker&&) = delete;
    ~SkillExecutionGatewayGrpcServantInvoker() override;

    // Arms one slot per member.  The server must already be running: the
    // service is attached to it by `BuildAndStart`, and a slot armed
    // before that has no server to be armed on.  Every completion arms the
    // next, so this is called once.
    void start();

   private:
    // One slot's state machine per member, defined beside the service that
    // arms them.  A nested class is a member, so a slot reaches the servant
    // and the runtime without the service having to publish them.

    class SkillExecutionGatewayReportProgressSlot;
    class SkillExecutionGatewayReportCheckpointSlot;
    class SkillExecutionGatewayReportPausedSlot;
    class SkillExecutionGatewayReportResumeInterventionSlot;
    class SkillExecutionGatewayClearResumeInterventionSlot;
    class SkillExecutionGatewayReportSucceededSlot;
    class SkillExecutionGatewayReportFailedSlot;
    class SkillExecutionGatewayReportStoppedSlot;
    class SkillExecutionGatewayStartChildSlot;
    class SkillExecutionGatewayPauseChildSlot;
    class SkillExecutionGatewayResumeChildSlot;
    class SkillExecutionGatewayStopChildSlot;
    class SkillExecutionGatewayObserveChildStatusSlot;

    void arm_reportProgress();
    void arm_reportCheckpoint();
    void arm_reportPaused();
    void arm_reportResumeIntervention();
    void arm_clearResumeIntervention();
    void arm_reportSucceeded();
    void arm_reportFailed();
    void arm_reportStopped();
    void arm_startChild();
    void arm_pauseChild();
    void arm_resumeChild();
    void arm_stopChild();
    void arm_observeChildStatus();

    ::std::shared_ptr<::rosa::behavior::detail::SkillExecutionGateway> servant_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
};

} // namespace rosa::behavior::detail
