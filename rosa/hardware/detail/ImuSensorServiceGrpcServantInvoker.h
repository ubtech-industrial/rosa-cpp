// ts2x-generated: DO NOT EDIT.
#pragma once

#include <grpcpp/grpcpp.h>

#include <memory>

#include "rosa/hardware/Imu.h"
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
class ImuSensorServiceGrpcServantInvoker final
    : public ::rosa::hardware::grpc::ImuSensorService::AsyncService,
      public ::std::enable_shared_from_this<ImuSensorServiceGrpcServantInvoker> {
   public:
    ImuSensorServiceGrpcServantInvoker(::std::shared_ptr<::rosa::hardware::ImuSensorService> servant,
                                       ::grpc::ServerBuilder& builder, ::std::shared_ptr<RemoteRuntime> runtime);
    ImuSensorServiceGrpcServantInvoker(const ImuSensorServiceGrpcServantInvoker&) = delete;
    ImuSensorServiceGrpcServantInvoker& operator=(const ImuSensorServiceGrpcServantInvoker&) = delete;
    ImuSensorServiceGrpcServantInvoker(ImuSensorServiceGrpcServantInvoker&&) = delete;
    ImuSensorServiceGrpcServantInvoker& operator=(ImuSensorServiceGrpcServantInvoker&&) = delete;
    ~ImuSensorServiceGrpcServantInvoker() override;

    // Arms one slot per member.  The server must already be running: the
    // service is attached to it by `BuildAndStart`, and a slot armed
    // before that has no server to be armed on.  Every completion arms the
    // next, so this is called once.
    void start();

   private:
    // One slot's state machine per member, defined beside the service that
    // arms them.  A nested class is a member, so a slot reaches the servant
    // and the runtime without the service having to publish them.

    class ImuSensorServiceListSensorsSlot;
    class ImuSensorServiceListSensorIdsSlot;
    class ImuSensorServiceGetDeviceInfoSlot;
    class ImuSensorServiceSubscribeMeasurementsSlot;
    class ImuSensorServiceGetLatestMeasurementSlot;
    class ImuSensorServiceObserveStatusSlot;
    class ImuSensorServiceCalibrateZeroBiasSlot;

    void arm_listSensors();
    void arm_listSensorIds();
    void arm_getDeviceInfo();
    void arm_subscribeMeasurements();
    void arm_getLatestMeasurement();
    void arm_observeStatus();
    void arm_calibrateZeroBias();

    ::std::shared_ptr<::rosa::hardware::ImuSensorService> servant_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
};

} // namespace rosa::hardware::detail
