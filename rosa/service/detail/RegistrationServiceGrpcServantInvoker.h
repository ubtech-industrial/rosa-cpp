// ts2x-generated: DO NOT EDIT.
#pragma once

#include <grpcpp/grpcpp.h>

#include <memory>

#include "rosa/service/detail/RegistrationService.h"
#include "rosa/service/detail/ServiceRemoteRuntime.h"
#include "rosa/service/grpc/service.grpc.pb.h"

namespace rosa::service::detail {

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
class RegistrationServiceGrpcServantInvoker final
    : public ::rosa::service::grpc::RegistrationService::AsyncService,
      public ::std::enable_shared_from_this<RegistrationServiceGrpcServantInvoker> {
   public:
    RegistrationServiceGrpcServantInvoker(::std::shared_ptr<::rosa::service::detail::RegistrationService> servant,
                                          ::grpc::ServerBuilder& builder, ::std::shared_ptr<RemoteRuntime> runtime);
    RegistrationServiceGrpcServantInvoker(const RegistrationServiceGrpcServantInvoker&) = delete;
    RegistrationServiceGrpcServantInvoker& operator=(const RegistrationServiceGrpcServantInvoker&) = delete;
    RegistrationServiceGrpcServantInvoker(RegistrationServiceGrpcServantInvoker&&) = delete;
    RegistrationServiceGrpcServantInvoker& operator=(RegistrationServiceGrpcServantInvoker&&) = delete;
    ~RegistrationServiceGrpcServantInvoker() override;

    // Arms one slot per member.  The server must already be running: the
    // service is attached to it by `BuildAndStart`, and a slot armed
    // before that has no server to be armed on.  Every completion arms the
    // next, so this is called once.
    void start();

   private:
    // One slot's state machine per member, defined beside the service that
    // arms them.  A nested class is a member, so a slot reaches the servant
    // and the runtime without the service having to publish them.

    class RegistrationServiceOpenSessionSlot;
    class RegistrationServiceRegisterServiceSlot;
    class RegistrationServiceReportServiceStateSlot;
    class RegistrationServiceUnregisterServiceSlot;
    class RegistrationServiceKeepAliveSlot;
    class RegistrationServiceCloseSessionSlot;

    void arm_openSession();
    void arm_registerService();
    void arm_reportServiceState();
    void arm_unregisterService();
    void arm_keepAlive();
    void arm_closeSession();

    ::std::shared_ptr<::rosa::service::detail::RegistrationService> servant_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
};

} // namespace rosa::service::detail
