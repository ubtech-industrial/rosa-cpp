#pragma once

#include <chrono>
#include <memory>
#include <string>
#include <tl/optional.hpp>
#include <unordered_map>
#include <vector>

#include "rosa/hardware/Camera.h"
#include "rosa/hardware/direct/Camera.h"

namespace rosa::hardware::detail {

// Bridges direct::CameraService instances to the cross-board async
// rosa::hardware::CameraService. Frame streams are opened lazily on subscribe
// and released immediately on unsubscribe to preserve demand-driven activation.
class CameraServiceDirectAdapter final : public ::rosa::hardware::CameraService {
   public:
    explicit CameraServiceDirectAdapter(std::vector<std::shared_ptr<::rosa::hardware::direct::CameraService>> servants);
    ~CameraServiceDirectAdapter() override;

    ::async::task<::tl::expected<std::vector<::rosa::hardware::CameraDescriptor>,
                                 ::rosa::ErrorInfo<::rosa::remote::TransportError>>>
    listDescriptors() const override;

    ::async::task<::tl::expected<::tl::optional<::rosa::hardware::CameraDescriptor>,
                                 ::rosa::ErrorInfo<::rosa::remote::TransportError>>>
    queryDescriptor(::rosa::hardware::CameraId cameraId) const override;

    ::rosa::StateView<::rosa::hardware::CameraStatus,
                      ::rosa::ErrorSet<::rosa::hardware::CameraError, ::rosa::remote::TransportError>>
    observeStatus(::rosa::hardware::CameraId cameraId) const override;

    ::rosa::StateView<::tl::optional<::rosa::hardware::CameraCalibration>,
                      ::rosa::ErrorSet<::rosa::hardware::CameraError, ::rosa::remote::TransportError>>
    observeCalibration(::rosa::hardware::CameraId cameraId) const override;

    ::rosa::EventStream<::rosa::hardware::CameraFrameSet,
                        ::rosa::ErrorSet<::rosa::hardware::CameraError, ::rosa::remote::TransportError>>
    observeFrames(::rosa::hardware::CameraId cameraId,
                  std::vector<::rosa::hardware::StreamId> streamIds) const override;

    ::async::task<::tl::expected<
        ::rosa::hardware::CameraFrameSet,
        ::rosa::ErrorInfo<::rosa::ErrorSet<::rosa::hardware::CameraError, ::rosa::remote::TransportError>>>>
    captureFrames(::rosa::hardware::CameraId cameraId, std::vector<::rosa::hardware::StreamId> streamIds,
                  ::tl::optional<std::chrono::nanoseconds> timeout) const override;

    ::async::task<::tl::expected<
        ::rosa::hardware::StreamProfile,
        ::rosa::ErrorInfo<::rosa::ErrorSet<::rosa::hardware::CameraError, ::rosa::remote::TransportError>>>>
    queryStreamProfile(::rosa::hardware::CameraStreamKey streamKey) const override;

    ::async::task<::tl::expected<
        void, ::rosa::ErrorInfo<::rosa::ErrorSet<::rosa::hardware::CameraError, ::rosa::remote::TransportError>>>>
    setStreamProfile(::rosa::hardware::CameraStreamKey streamKey, ::rosa::hardware::StreamProfile profile) override;

   private:
    std::shared_ptr<::rosa::hardware::direct::CameraService> servantFor(const std::string& cameraId) const;

    std::vector<std::shared_ptr<::rosa::hardware::direct::CameraService>> servants_;
    std::unordered_map<std::string, std::shared_ptr<::rosa::hardware::direct::CameraService>> servantById_;
};

} // namespace rosa::hardware::detail
