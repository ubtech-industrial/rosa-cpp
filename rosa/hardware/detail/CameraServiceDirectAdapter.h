#pragma once

#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include "rosa/EventEmitter.h"
#include "rosa/detail/RemoteStateSource.h"
#include "rosa/hardware/Camera.h"
#include "rosa/hardware/direct/Camera.h"

namespace rosa::hardware::detail {

// Bridges direct camera services to the public asynchronous CameraService.
// Accepts device servants or direct proxies without depending on a vendor SDK.
class CameraServiceDirectAdapter final : public rosa::hardware::CameraService {
   public:
    // Routes each cameraId to the direct service that reports it.
    explicit CameraServiceDirectAdapter(std::vector<std::shared_ptr<rosa::hardware::direct::CameraService>> servants);
    ~CameraServiceDirectAdapter() override;

    ::async::task<::tl::expected<std::vector<rosa::hardware::CameraDeviceInfo>, rosa::Failure<rosa::TransportError>>>
    listCameras() override;

    ::async::task<::tl::expected<std::vector<std::string>, rosa::Failure<rosa::TransportError>>> listCameraIds()
        override;

    ::async::task<::tl::expected<::tl::optional<rosa::hardware::CameraDeviceInfo>, rosa::Failure<rosa::TransportError>>>
    getDeviceInfo(std::string cameraId) override;

    ::async::task<::tl::expected<void, rosa::Failure<rosa::hardware::CameraControlError, rosa::TransportError>>> open(
        std::string cameraId) override;

    ::async::task<::tl::expected<void, rosa::Failure<rosa::TransportError>>> close(std::string cameraId) override;

    rosa::StateView<rosa::hardware::CameraStatus, rosa::Issue<rosa::TransportError>> observeStatus(
        std::string cameraId) override;

    ::async::task<::tl::expected<void, rosa::Failure<rosa::hardware::StreamControlError, rosa::TransportError>>>
    startStreams(std::string cameraId, std::vector<std::string> streamIds) override;

    ::async::task<::tl::expected<void, rosa::Failure<rosa::TransportError>>> stopStreams(
        std::string cameraId, std::vector<std::string> streamIds) override;

    ::async::task<::tl::expected<void, rosa::Failure<rosa::TransportError>>> stopAllStreams(
        std::string cameraId) override;

    ::async::task<
        ::tl::expected<rosa::hardware::CameraFrame, rosa::Failure<rosa::hardware::CaptureError, rosa::TransportError>>>
    captureFrame(std::string cameraId, std::string streamId) override;

    ::async::task<::tl::expected<std::vector<rosa::hardware::CameraFrame>,
                                 rosa::Failure<rosa::hardware::CaptureError, rosa::TransportError>>>
    captureFrames(std::string cameraId, std::vector<std::string> streamIds) override;

    rosa::EventStream<rosa::hardware::CameraFrame, rosa::Issue<rosa::TransportError>> streamFrames(
        std::string cameraId, std::string streamId) override;

    ::async::task<::tl::expected<std::vector<rosa::hardware::StreamProfile>, rosa::Failure<rosa::TransportError>>>
    listSupportedStreamProfiles(std::string cameraId) override;

    ::async::task<::tl::expected<::tl::optional<rosa::hardware::StreamProfile>, rosa::Failure<rosa::TransportError>>>
    getStreamProfile(std::string cameraId, std::string streamId) override;

    ::async::task<::tl::expected<void, rosa::Failure<rosa::hardware::StreamProfileError, rosa::TransportError>>>
    setStreamProfile(std::string cameraId, rosa::hardware::StreamProfile profile) override;

    rosa::StateView<rosa::hardware::StreamSettings, rosa::Issue<rosa::TransportError>> observeStreamSettings(
        std::string cameraId, std::string streamId) override;

    ::async::task<::tl::expected<void, rosa::Failure<rosa::hardware::StreamSettingsError, rosa::TransportError>>>
    setStreamSettings(std::string cameraId, rosa::hardware::StreamSettings settings) override;

    ::async::task<::tl::expected<std::vector<rosa::hardware::CameraCalibration>, rosa::Failure<rosa::TransportError>>>
    listCalibrations(std::string cameraId) override;

    rosa::StateView<rosa::hardware::CameraCalibration, rosa::Issue<rosa::TransportError>> observeCalibration(
        std::string cameraId, std::string streamId) override;

    ::async::task<::tl::expected<void, rosa::Failure<rosa::hardware::CalibrationError, rosa::TransportError>>>
    setCalibration(std::string cameraId, rosa::hardware::CameraCalibration calibration) override;

   private:
    std::shared_ptr<rosa::hardware::direct::CameraService> servantFor(const std::string& cameraId) const;

    std::vector<std::shared_ptr<rosa::hardware::direct::CameraService>> servants_;
    std::unordered_map<std::string, std::shared_ptr<rosa::hardware::direct::CameraService>> servantById_;
};

} // namespace rosa::hardware::detail
