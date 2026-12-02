// ts2x-generated: DO NOT EDIT.
#pragma once

#include <grpcpp/grpcpp.h>

#include <memory>

#include "rosa/hardware/Camera.h"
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
class CameraServiceGrpcServantInvoker final : public ::rosa::hardware::grpc::CameraService::AsyncService,
                                              public ::std::enable_shared_from_this<CameraServiceGrpcServantInvoker> {
   public:
    CameraServiceGrpcServantInvoker(::std::shared_ptr<::rosa::hardware::CameraService> servant,
                                    ::grpc::ServerBuilder& builder, ::std::shared_ptr<RemoteRuntime> runtime);
    CameraServiceGrpcServantInvoker(const CameraServiceGrpcServantInvoker&) = delete;
    CameraServiceGrpcServantInvoker& operator=(const CameraServiceGrpcServantInvoker&) = delete;
    CameraServiceGrpcServantInvoker(CameraServiceGrpcServantInvoker&&) = delete;
    CameraServiceGrpcServantInvoker& operator=(CameraServiceGrpcServantInvoker&&) = delete;
    ~CameraServiceGrpcServantInvoker() override;

    // Arms one slot per member.  The server must already be running: the
    // service is attached to it by `BuildAndStart`, and a slot armed
    // before that has no server to be armed on.  Every completion arms the
    // next, so this is called once.
    void start();

   private:
    // One slot's state machine per member, defined beside the service that
    // arms them.  A nested class is a member, so a slot reaches the servant
    // and the runtime without the service having to publish them.

    class CameraServiceListCamerasSlot;
    class CameraServiceListCameraIdsSlot;
    class CameraServiceGetDeviceInfoSlot;
    class CameraServiceOpenSlot;
    class CameraServiceCloseSlot;
    class CameraServiceObserveStatusSlot;
    class CameraServiceStartStreamsSlot;
    class CameraServiceStopStreamsSlot;
    class CameraServiceStopAllStreamsSlot;
    class CameraServiceCaptureFrameSlot;
    class CameraServiceCaptureFramesSlot;
    class CameraServiceStreamFramesSlot;
    class CameraServiceListSupportedStreamProfilesSlot;
    class CameraServiceGetStreamProfileSlot;
    class CameraServiceSetStreamProfileSlot;
    class CameraServiceObserveStreamSettingsSlot;
    class CameraServiceSetStreamSettingsSlot;
    class CameraServiceListCalibrationsSlot;
    class CameraServiceObserveCalibrationSlot;
    class CameraServiceSetCalibrationSlot;

    void arm_listCameras();
    void arm_listCameraIds();
    void arm_getDeviceInfo();
    void arm_open();
    void arm_close();
    void arm_observeStatus();
    void arm_startStreams();
    void arm_stopStreams();
    void arm_stopAllStreams();
    void arm_captureFrame();
    void arm_captureFrames();
    void arm_streamFrames();
    void arm_listSupportedStreamProfiles();
    void arm_getStreamProfile();
    void arm_setStreamProfile();
    void arm_observeStreamSettings();
    void arm_setStreamSettings();
    void arm_listCalibrations();
    void arm_observeCalibration();
    void arm_setCalibration();

    ::std::shared_ptr<::rosa::hardware::CameraService> servant_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
};

} // namespace rosa::hardware::detail
