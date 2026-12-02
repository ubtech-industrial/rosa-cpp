// Hand-written ROSA discovery binding over the generated gRPC client (see GENERATION_NOTES.md).
#pragma once

#include <rosa/context/ServiceSelector.h>
#include <rosa/hardware/Camera.h>
#include <rosa/service/ServiceTypes.h>

#include <memory>
#include <optional>
#include <string>
#include <string_view>

namespace rosa::hardware {
inline constexpr ::std::string_view kCameraServiceServiceNamespace = "hardware.grpc";
inline constexpr ::std::string_view kCameraServiceServiceName = "CameraService";
inline constexpr ::std::string_view kCameraServiceGrpcServiceFqn = "rosa.hardware.grpc.CameraService";

inline ::rosa::service::ServiceKey cameraServiceServiceKey() {
    return {::std::string(kCameraServiceServiceNamespace), ::std::string(kCameraServiceServiceName), {}};
}
} // namespace rosa::hardware

namespace rosa::context::detail {
class ContextRuntime;
}

namespace rosa::hardware::detail {

class CameraServiceGatewayProxy final : public ::rosa::hardware::CameraService {
   public:
    explicit CameraServiceGatewayProxy(::std::shared_ptr<::rosa::context::detail::ContextRuntime> runtime,
                                       ::rosa::service::ServiceKey key, ::rosa::context::ServiceSelector selector);
    ~CameraServiceGatewayProxy() override;

    CameraServiceGatewayProxy(const CameraServiceGatewayProxy&) = delete;
    CameraServiceGatewayProxy& operator=(const CameraServiceGatewayProxy&) = delete;

    ::async::task<
        ::tl::expected<::std::vector<::rosa::hardware::CameraDeviceInfo>, ::rosa::Failure<::rosa::TransportError>>>
    listCameras() override;

    ::async::task<::tl::expected<::std::vector<::std::string>, ::rosa::Failure<::rosa::TransportError>>> listCameraIds()
        override;

    ::async::task<
        ::tl::expected<::tl::optional<::rosa::hardware::CameraDeviceInfo>, ::rosa::Failure<::rosa::TransportError>>>
    getDeviceInfo(::std::string cameraId) override;

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::hardware::CameraControlError, ::rosa::TransportError>>>
    open(::std::string cameraId) override;

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>> close(::std::string cameraId) override;

    ::rosa::StateView<::rosa::hardware::CameraStatus, ::rosa::Issue<::rosa::TransportError>> observeStatus(
        ::std::string cameraId) override;

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::hardware::StreamControlError, ::rosa::TransportError>>>
    startStreams(::std::string cameraId, ::std::vector<::std::string> streamIds) override;

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>> stopStreams(
        ::std::string cameraId, ::std::vector<::std::string> streamIds) override;

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>> stopAllStreams(
        ::std::string cameraId) override;

    ::async::task<::tl::expected<::rosa::hardware::CameraFrame,
                                 ::rosa::Failure<::rosa::hardware::CaptureError, ::rosa::TransportError>>>
    captureFrame(::std::string cameraId, ::std::string streamId) override;

    ::async::task<::tl::expected<::std::vector<::rosa::hardware::CameraFrame>,
                                 ::rosa::Failure<::rosa::hardware::CaptureError, ::rosa::TransportError>>>
    captureFrames(::std::string cameraId, ::std::vector<::std::string> streamIds) override;

    ::rosa::EventStream<::rosa::hardware::CameraFrame, ::rosa::Issue<::rosa::TransportError>> streamFrames(
        ::std::string cameraId, ::std::string streamId) override;

    ::async::task<
        ::tl::expected<::std::vector<::rosa::hardware::StreamProfile>, ::rosa::Failure<::rosa::TransportError>>>
    listSupportedStreamProfiles(::std::string cameraId) override;

    ::async::task<
        ::tl::expected<::tl::optional<::rosa::hardware::StreamProfile>, ::rosa::Failure<::rosa::TransportError>>>
    getStreamProfile(::std::string cameraId, ::std::string streamId) override;

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::hardware::StreamProfileError, ::rosa::TransportError>>>
    setStreamProfile(::std::string cameraId, ::rosa::hardware::StreamProfile profile) override;

    ::rosa::StateView<::rosa::hardware::StreamSettings, ::rosa::Issue<::rosa::TransportError>> observeStreamSettings(
        ::std::string cameraId, ::std::string streamId) override;

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::hardware::StreamSettingsError, ::rosa::TransportError>>>
    setStreamSettings(::std::string cameraId, ::rosa::hardware::StreamSettings settings) override;

    ::async::task<
        ::tl::expected<::std::vector<::rosa::hardware::CameraCalibration>, ::rosa::Failure<::rosa::TransportError>>>
    listCalibrations(::std::string cameraId) override;

    ::rosa::StateView<::rosa::hardware::CameraCalibration, ::rosa::Issue<::rosa::TransportError>> observeCalibration(
        ::std::string cameraId, ::std::string streamId) override;

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::hardware::CalibrationError, ::rosa::TransportError>>>
    setCalibration(::std::string cameraId, ::rosa::hardware::CameraCalibration calibration) override;

   public:
    struct Impl;

   private:
    ::std::unique_ptr<Impl> impl_;
};

} // namespace rosa::hardware::detail
