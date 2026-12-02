#pragma once

#include <rosa/context/ServiceSelector.h>
#include <rosa/context/detail/ContextRuntime.h>
#include <rosa/hardware/direct/Camera.h>

#include <chrono>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace rosa::hardware::direct::detail {

inline constexpr ::std::string_view kDirectCameraServiceNamespace = "hardware.direct";
inline constexpr ::std::string_view kDirectCameraServiceName = "CameraService";

inline ::rosa::service::ServiceKey directCameraServiceKey() {
    return {::std::string(kDirectCameraServiceNamespace), ::std::string(kDirectCameraServiceName), {}};
}

// Synchronous gateway over the shared-memory camera channel. Every method is
// Single: it resolves one provider and delegates. Two providers are reported
// as MultipleCandidates instead of merged. Views and readers handed out by the
// capability methods share the one resolved proxy, so their lifetime outlives
// the call.
class CameraServiceGatewayProxy final : public CameraService {
   public:
    CameraServiceGatewayProxy(::std::shared_ptr<::rosa::context::detail::ContextRuntime> runtime,
                              ::rosa::service::ServiceKey key, ::rosa::context::ServiceSelector selector);
    ~CameraServiceGatewayProxy() override;

    CameraServiceGatewayProxy(const CameraServiceGatewayProxy&) = delete;
    CameraServiceGatewayProxy& operator=(const CameraServiceGatewayProxy&) = delete;

    using CameraService::captureFrames;
    using CameraService::startStreams;
    using CameraService::stopStreams;

    ::tl::expected<::std::vector<CameraDeviceInfo>, FailureType> listCameras() override;
    ::tl::expected<::std::vector<::std::string>, FailureType> listCameraIds() override;
    ::tl::expected<::tl::optional<CameraDeviceInfo>, FailureType> getDeviceInfo(::std::string_view cameraId) override;
    CameraControlResult open(::std::string_view cameraId) override;
    ::tl::expected<void, FailureType> close(::std::string_view cameraId) override;
    ::tl::expected<CameraStatusView, FailureType> observeStatus(::std::string_view cameraId) override;
    StreamControlResult startStreams(::std::string_view cameraId,
                                     gsl::span<const ::std::string_view> streamIds) override;
    ::tl::expected<void, FailureType> stopStreams(::std::string_view cameraId,
                                                  gsl::span<const ::std::string_view> streamIds) override;
    ::tl::expected<void, FailureType> stopAllStreams(::std::string_view cameraId) override;
    CaptureResult captureFrame(::std::string_view cameraId, ::std::string_view streamId,
                               ::std::chrono::nanoseconds timeout = kDefaultCaptureTimeout) override;
    CapturesResult captureFrames(::std::string_view cameraId, gsl::span<const ::std::string_view> streamIds,
                                 ::std::chrono::nanoseconds timeout = kDefaultCaptureTimeout) override;
    ::tl::expected<::rosa::direct::Reader<CameraFrame>, FailureType> streamFrames(::std::string_view cameraId,
                                                                                  ::std::string_view streamId) override;
    ::tl::expected<::std::vector<StreamProfile>, FailureType> listSupportedStreamProfiles(
        ::std::string_view cameraId) override;
    ::tl::expected<::tl::optional<StreamProfile>, FailureType> getStreamProfile(::std::string_view cameraId,
                                                                                ::std::string_view streamId) override;
    StreamProfileResult setStreamProfile(::std::string_view cameraId, const StreamProfile& profile) override;
    ::tl::expected<StreamSettingsView, FailureType> observeStreamSettings(::std::string_view cameraId,
                                                                          ::std::string_view streamId) override;
    StreamSettingsResult setStreamSettings(::std::string_view cameraId, const StreamSettings& settings) override;
    ::tl::expected<::std::vector<CameraCalibration>, FailureType> listCalibrations(
        ::std::string_view cameraId) override;
    ::tl::expected<CameraCalibrationView, FailureType> observeCalibration(::std::string_view cameraId,
                                                                          ::std::string_view streamId) override;
    CalibrationResult setCalibration(::std::string_view cameraId, const CameraCalibration& calibration) override;

   private:
    struct Impl;
    ::std::unique_ptr<Impl> impl_;
};

} // namespace rosa::hardware::direct::detail
