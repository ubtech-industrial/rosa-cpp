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

class CameraServiceGatewayProxy final : public CameraService {
   public:
    CameraServiceGatewayProxy(::std::shared_ptr<::rosa::context::detail::ContextRuntime> runtime,
                              ::rosa::service::ServiceKey key, ::rosa::context::ServiceSelector selector);
    ~CameraServiceGatewayProxy() override;

    CameraServiceGatewayProxy(const CameraServiceGatewayProxy&) = delete;
    CameraServiceGatewayProxy& operator=(const CameraServiceGatewayProxy&) = delete;

    using CameraService::captureFrames;
    using CameraService::observeFrames;

    ::tl::expected<::std::vector<CameraDescriptor>, FailureType> listDescriptors() const override;
    ::tl::expected<::tl::optional<CameraDescriptor>, FailureType> queryDescriptor(
        ::std::string_view cameraId) const override;
    ::tl::expected<CameraStatusView, OpFailureType> observeStatus(::std::string_view cameraId) const override;
    ::tl::expected<CameraCalibrationView, OpFailureType> observeCalibration(::std::string_view cameraId) const override;
    ::tl::expected<CameraFrameStream, OpFailureType> observeFrames(
        ::std::string_view cameraId, gsl::span<const ::std::string_view> streamIds) const override;
    ::tl::expected<CameraFrameSet, OpFailureType> captureFrames(
        ::std::string_view cameraId, gsl::span<const ::std::string_view> streamIds,
        ::tl::optional<::std::chrono::nanoseconds> timeout = ::tl::nullopt) const override;
    ::tl::expected<StreamProfile, OpFailureType> queryStreamProfile(::std::string_view cameraId,
                                                                    ::std::string_view streamId) const override;
    CameraResult setStreamProfile(::std::string_view cameraId, ::std::string_view streamId,
                                  const StreamProfile& profile) override;

   private:
    struct Impl;
    ::std::unique_ptr<Impl> impl_;
};

} // namespace rosa::hardware::direct::detail
