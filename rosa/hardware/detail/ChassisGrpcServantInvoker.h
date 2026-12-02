// ts2x-generated: DO NOT EDIT.
#pragma once

#include <grpcpp/grpcpp.h>

#include <memory>

#include "rosa/hardware/Chassis.h"
#include "rosa/hardware/detail/HardwareRemoteRuntime.h"
#include "rosa/hardware/grpc/hardware.grpc.pb.h"

namespace rosa::hardware::detail {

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
class ChassisGrpcServantInvoker final : public ::rosa::hardware::grpc::Chassis::AsyncService,
                                        public ::std::enable_shared_from_this<ChassisGrpcServantInvoker> {
   public:
    ChassisGrpcServantInvoker(::std::shared_ptr<::rosa::hardware::Chassis> servant, ::grpc::ServerBuilder& builder,
                              ::std::shared_ptr<RemoteRuntime> runtime);
    ChassisGrpcServantInvoker(const ChassisGrpcServantInvoker&) = delete;
    ChassisGrpcServantInvoker& operator=(const ChassisGrpcServantInvoker&) = delete;
    ChassisGrpcServantInvoker(ChassisGrpcServantInvoker&&) = delete;
    ChassisGrpcServantInvoker& operator=(ChassisGrpcServantInvoker&&) = delete;
    ~ChassisGrpcServantInvoker() override;

    // Arms one slot per member.  The server must already be running: the
    // service is attached to it by `BuildAndStart`, and a slot armed
    // before that has no server to be armed on.  Every completion arms the
    // next, so this is called once.
    void start();

   private:
    // One slot's state machine per member, defined beside the service that
    // arms them.  A nested class is a member, so a slot reaches the servant
    // and the runtime without the service having to publish them.

    class ChassisGetDeviceInfoSlot;
    class ChassisDriveSlot;
    class ChassisStopSlot;
    class ChassisEnterFreeDriveSlot;
    class ChassisParkSlot;
    class ChassisEstopSlot;
    class ChassisResetEstopSlot;
    class ChassisResetOdometrySlot;
    class ChassisObserveStatusSlot;
    class ChassisObserveOdometrySlot;

    void arm_getDeviceInfo();
    void arm_drive();
    void arm_stop();
    void arm_enterFreeDrive();
    void arm_park();
    void arm_estop();
    void arm_resetEstop();
    void arm_resetOdometry();
    void arm_observeStatus();
    void arm_observeOdometry();

    ::std::shared_ptr<::rosa::hardware::Chassis> servant_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
};

} // namespace rosa::hardware::detail
