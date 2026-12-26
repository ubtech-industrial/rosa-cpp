#pragma once

#include <chrono>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "rosa/hardware/direct/Camera.h"

namespace rosa::hardware::direct::detail {

struct CameraProxyOptions {
    std::chrono::milliseconds replyTimeout{5000};
    std::chrono::milliseconds leaseTtl{6000};
};

class CameraServiceIceoryx2Proxy final : public CameraService {
   public:
    explicit CameraServiceIceoryx2Proxy(CameraProxyOptions options = {});
    ~CameraServiceIceoryx2Proxy() override;

    using CameraService::captureFrames;
    using CameraService::observeFrames;

    ::tl::expected<std::vector<CameraDescriptor>, FailureType> listDescriptors() const override;
    ::tl::expected<::tl::optional<CameraDescriptor>, FailureType> queryDescriptor(
        std::string_view cameraId) const override;
    ::tl::expected<CameraStatusView, OpFailureType> observeStatus(std::string_view cameraId) const override;
    ::tl::expected<CameraCalibrationView, OpFailureType> observeCalibration(std::string_view cameraId) const override;
    ::tl::expected<CameraFrameStream, OpFailureType> observeFrames(
        std::string_view cameraId, gsl::span<const std::string_view> streamIds) const override;
    ::tl::expected<CameraFrameSet, OpFailureType> captureFrames(
        std::string_view cameraId, gsl::span<const std::string_view> streamIds,
        ::tl::optional<std::chrono::nanoseconds> timeout = ::tl::nullopt) const override;
    ::tl::expected<StreamProfile, OpFailureType> queryStreamProfile(std::string_view cameraId,
                                                                    std::string_view streamId) const override;
    CameraResult setStreamProfile(std::string_view cameraId, std::string_view streamId,
                                  const StreamProfile& profile) override;

   private:
    struct Impl;
    std::shared_ptr<Impl> impl_;
};

} // namespace rosa::hardware::direct::detail
