#pragma once

#include <chrono>
#include <memory>
#include <string>
#include <vector>

#include "rosa/hardware/direct/Camera.h"

namespace rosa::hardware::direct::detail {

struct CameraProxyOptions {
    // How long a call waits for the camera's answer; also the request's
    // deadline, past which the camera does not act on it. Opening a camera
    // may take a while.
    std::chrono::milliseconds replyTimeout{2000};
};

// The client half of the iceoryx2 direct camera binding, for every camera on
// the board. Cameras are discovered from their hosts' info streams, and a
// camera's description is read from it and cached until its host is found
// gone, so discovering, reading states and frames send no request and take no
// place on the host. A method's request client is opened on its first call
// and kept: each proxy takes one place per method it calls (kResourceExhausted
// once the host's maxProxies are taken). One reply channel per camera serves
// its calls, one at a time; a restarted host is reconnected to. While a
// camera's host is absent, calls fail as for a camera that is not there. State
// views of one camera share one listening per proxy, which stops with the
// last view; captureFrame keeps the camera's status listening for the proxy's
// lifetime. Frames are read in place.
class CameraServiceIceoryx2Proxy final : public CameraService {
   public:
    explicit CameraServiceIceoryx2Proxy(CameraProxyOptions options = {});
    ~CameraServiceIceoryx2Proxy() override;

    using CameraService::captureFrames;
    using CameraService::startStreams;
    using CameraService::stopStreams;
    ::tl::expected<std::vector<CameraDeviceInfo>, FailureType> listCameras() override;
    ::tl::expected<std::vector<std::string>, FailureType> listCameraIds() override;
    ::tl::expected<::tl::optional<CameraDeviceInfo>, FailureType> getDeviceInfo(std::string_view cameraId) override;
    CameraControlResult open(std::string_view cameraId) override;
    ::tl::expected<void, FailureType> close(std::string_view cameraId) override;
    ::tl::expected<CameraStatusView, FailureType> observeStatus(std::string_view cameraId) override;
    StreamControlResult startStreams(std::string_view cameraId, gsl::span<const std::string_view> streamIds) override;
    ::tl::expected<void, FailureType> stopStreams(std::string_view cameraId,
                                                  gsl::span<const std::string_view> streamIds) override;
    ::tl::expected<void, FailureType> stopAllStreams(std::string_view cameraId) override;
    CaptureResult captureFrame(std::string_view cameraId, std::string_view streamId,
                               std::chrono::nanoseconds timeout = kDefaultCaptureTimeout) override;
    CapturesResult captureFrames(std::string_view cameraId, gsl::span<const std::string_view> streamIds,
                                 std::chrono::nanoseconds timeout = kDefaultCaptureTimeout) override;
    ::tl::expected<::rosa::direct::Reader<CameraFrame>, FailureType> streamFrames(std::string_view cameraId,
                                                                                  std::string_view streamId) override;
    ::tl::expected<std::vector<StreamProfile>, FailureType> listSupportedStreamProfiles(
        std::string_view cameraId) override;
    ::tl::expected<::tl::optional<StreamProfile>, FailureType> getStreamProfile(std::string_view cameraId,
                                                                                std::string_view streamId) override;
    StreamProfileResult setStreamProfile(std::string_view cameraId, const StreamProfile& profile) override;
    ::tl::expected<StreamSettingsView, FailureType> observeStreamSettings(std::string_view cameraId,
                                                                          std::string_view streamId) override;
    StreamSettingsResult setStreamSettings(std::string_view cameraId, const StreamSettings& settings) override;
    ::tl::expected<std::vector<CameraCalibration>, FailureType> listCalibrations(std::string_view cameraId) override;
    ::tl::expected<CameraCalibrationView, FailureType> observeCalibration(std::string_view cameraId,
                                                                          std::string_view streamId) override;
    CalibrationResult setCalibration(std::string_view cameraId, const CameraCalibration& calibration) override;

   private:
    struct Impl;
    std::shared_ptr<Impl> impl_;
};

} // namespace rosa::hardware::direct::detail
