#pragma once

#include <async++.h>
#include <rosa/hardware/Camera.h>

#include <chrono>
#include <memory>
#include <stdexcept>
#include <string>
#include <tl/optional.hpp>
#include <utility>
#include <vector>

namespace rosa::hardware::detail {

class CameraEntity final : public ::rosa::hardware::Camera {
   public:
    CameraEntity(::std::shared_ptr<::rosa::hardware::CameraService> service, ::std::string cameraId)
        : service_(::std::move(service)), cameraId_(::std::move(cameraId)) {
        if (!service_ || cameraId_.empty()) {
            throw ::std::invalid_argument("CameraEntity needs a service and a camera id");
        }
    }

    ::rosa::hardware::CameraId cameraId() const override {
        return cameraId_;
    }

    ::rosa::StateView<::rosa::hardware::CameraStatus,
                      ::rosa::ErrorSet<::rosa::hardware::CameraError, ::rosa::remote::TransportError>>
    status() const override {
        return service_->observeStatus(cameraId_);
    }

    ::rosa::StateView<::tl::optional<::rosa::hardware::CameraCalibration>,
                      ::rosa::ErrorSet<::rosa::hardware::CameraError, ::rosa::remote::TransportError>>
    calibration() const override {
        return service_->observeCalibration(cameraId_);
    }

    ::async::task<::tl::expected<
        ::rosa::hardware::CameraDescriptor,
        ::rosa::ErrorInfo<::rosa::ErrorSet<::rosa::hardware::CameraError, ::rosa::remote::TransportError>>>>
    queryDescriptor() const override {
        using ServiceResult = ::tl::expected<::tl::optional<::rosa::hardware::CameraDescriptor>,
                                             ::rosa::ErrorInfo<::rosa::remote::TransportError>>;
        using EntityFailure =
            ::rosa::ErrorInfo<::rosa::ErrorSet<::rosa::hardware::CameraError, ::rosa::remote::TransportError>>;
        using EntityResult = ::tl::expected<::rosa::hardware::CameraDescriptor, EntityFailure>;
        return service_->queryDescriptor(cameraId_).then([id = cameraId_](ServiceResult result) -> EntityResult {
            if (!result) {
                auto reason = result.error().getIf<::rosa::remote::TransportError>();
                return ::tl::make_unexpected(EntityFailure(reason ? *reason : ::rosa::remote::TransportError::kUnknown,
                                                           result.error().code(), result.error().message()));
            }
            if (!*result) {
                return ::tl::make_unexpected(
                    EntityFailure(::rosa::hardware::CameraError::kCameraNotFound, 0, "unknown camera: " + id));
            }
            return ::std::move(**result);
        });
    }

    ::rosa::EventStream<::rosa::hardware::CameraFrameSet,
                        ::rosa::ErrorSet<::rosa::hardware::CameraError, ::rosa::remote::TransportError>>
    observeFrames(::std::vector<::rosa::hardware::StreamId> streamIds) const override {
        return service_->observeFrames(cameraId_, ::std::move(streamIds));
    }

    ::async::task<::tl::expected<
        ::rosa::hardware::CameraFrameSet,
        ::rosa::ErrorInfo<::rosa::ErrorSet<::rosa::hardware::CameraError, ::rosa::remote::TransportError>>>>
    captureFrames(::std::vector<::rosa::hardware::StreamId> streamIds,
                  ::tl::optional<::std::chrono::nanoseconds> timeout) const override {
        return service_->captureFrames(cameraId_, ::std::move(streamIds), timeout);
    }

    ::async::task<::tl::expected<
        ::rosa::hardware::StreamProfile,
        ::rosa::ErrorInfo<::rosa::ErrorSet<::rosa::hardware::CameraError, ::rosa::remote::TransportError>>>>
    queryStreamProfile(::rosa::hardware::StreamId streamId) const override {
        return service_->queryStreamProfile({cameraId_, ::std::move(streamId)});
    }

    ::async::task<::tl::expected<
        void, ::rosa::ErrorInfo<::rosa::ErrorSet<::rosa::hardware::CameraError, ::rosa::remote::TransportError>>>>
    setStreamProfile(::rosa::hardware::StreamId streamId, ::rosa::hardware::StreamProfile profile) override {
        return service_->setStreamProfile({cameraId_, ::std::move(streamId)}, ::std::move(profile));
    }

   private:
    ::std::shared_ptr<::rosa::hardware::CameraService> service_;
    ::std::string cameraId_;
};

} // namespace rosa::hardware::detail
