// ts2x-generated: DO NOT EDIT.
#pragma once

#include <grpcpp/grpcpp.h>

#include <memory>

#include "rosa/service/Discovery.h"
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
class ServiceResolverGrpcServantInvoker final
    : public ::rosa::service::grpc::ServiceResolver::AsyncService,
      public ::std::enable_shared_from_this<ServiceResolverGrpcServantInvoker> {
   public:
    ServiceResolverGrpcServantInvoker(::std::shared_ptr<::rosa::service::ServiceResolver> servant,
                                      ::grpc::ServerBuilder& builder, ::std::shared_ptr<RemoteRuntime> runtime);
    ServiceResolverGrpcServantInvoker(const ServiceResolverGrpcServantInvoker&) = delete;
    ServiceResolverGrpcServantInvoker& operator=(const ServiceResolverGrpcServantInvoker&) = delete;
    ServiceResolverGrpcServantInvoker(ServiceResolverGrpcServantInvoker&&) = delete;
    ServiceResolverGrpcServantInvoker& operator=(ServiceResolverGrpcServantInvoker&&) = delete;
    ~ServiceResolverGrpcServantInvoker() override;

    // Arms one slot per member.  The server must already be running: the
    // service is attached to it by `BuildAndStart`, and a slot armed
    // before that has no server to be armed on.  Every completion arms the
    // next, so this is called once.
    void start();

   private:
    // One slot's state machine per member, defined beside the service that
    // arms them.  A nested class is a member, so a slot reaches the servant
    // and the runtime without the service having to publish them.

    class ServiceResolverResolveServicesSlot;

    void arm_resolveServices();

    ::std::shared_ptr<::rosa::service::ServiceResolver> servant_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
};

} // namespace rosa::service::detail
