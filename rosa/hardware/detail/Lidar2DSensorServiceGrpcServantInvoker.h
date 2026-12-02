// ts2x-generated: DO NOT EDIT.
#pragma once

#include <grpcpp/grpcpp.h>

#include <memory>

#include "rosa/hardware/Lidar2d.h"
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
class Lidar2DSensorServiceGrpcServantInvoker final
    : public ::rosa::hardware::grpc::Lidar2DSensorService::AsyncService,
      public ::std::enable_shared_from_this<Lidar2DSensorServiceGrpcServantInvoker> {
   public:
    Lidar2DSensorServiceGrpcServantInvoker(::std::shared_ptr<::rosa::hardware::Lidar2DSensorService> servant,
                                           ::grpc::ServerBuilder& builder, ::std::shared_ptr<RemoteRuntime> runtime);
    Lidar2DSensorServiceGrpcServantInvoker(const Lidar2DSensorServiceGrpcServantInvoker&) = delete;
    Lidar2DSensorServiceGrpcServantInvoker& operator=(const Lidar2DSensorServiceGrpcServantInvoker&) = delete;
    Lidar2DSensorServiceGrpcServantInvoker(Lidar2DSensorServiceGrpcServantInvoker&&) = delete;
    Lidar2DSensorServiceGrpcServantInvoker& operator=(Lidar2DSensorServiceGrpcServantInvoker&&) = delete;
    ~Lidar2DSensorServiceGrpcServantInvoker() override;

    // Arms one slot per member.  The server must already be running: the
    // service is attached to it by `BuildAndStart`, and a slot armed
    // before that has no server to be armed on.  Every completion arms the
    // next, so this is called once.
    void start();

   private:
    // One slot's state machine per member, defined beside the service that
    // arms them.  A nested class is a member, so a slot reaches the servant
    // and the runtime without the service having to publish them.

    class Lidar2DSensorServiceListSensorsSlot;
    class Lidar2DSensorServiceListSensorIdsSlot;
    class Lidar2DSensorServiceGetDeviceInfoSlot;
    class Lidar2DSensorServiceStartScanningSlot;
    class Lidar2DSensorServiceStopScanningSlot;
    class Lidar2DSensorServiceSetScanFrequencySlot;
    class Lidar2DSensorServiceGetLatestScanSlot;
    class Lidar2DSensorServiceSubscribeScansSlot;
    class Lidar2DSensorServiceObserveStatusSlot;

    void arm_listSensors();
    void arm_listSensorIds();
    void arm_getDeviceInfo();
    void arm_startScanning();
    void arm_stopScanning();
    void arm_setScanFrequency();
    void arm_getLatestScan();
    void arm_subscribeScans();
    void arm_observeStatus();

    ::std::shared_ptr<::rosa::hardware::Lidar2DSensorService> servant_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
};

} // namespace rosa::hardware::detail
