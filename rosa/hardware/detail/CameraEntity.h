#pragma once

#include <async++.h>
#include <rosa/hardware/Camera.h>

#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace rosa::hardware::detail {

// Adapts the multi-camera CameraService to the single-device Camera interface.
// The entity id is a product camera id passed to every service call; it is not
// a Registry instance and this class performs no discovery or probing.
class CameraEntity final : public ::rosa::hardware::Camera {
   public:
    CameraEntity(::std::shared_ptr<::rosa::hardware::CameraService> service, ::std::string cameraId)
        : service_(::std::move(service)), cameraId_(::std::move(cameraId)) {
        if (!service_ || cameraId_.empty()) {
            throw ::std::invalid_argument("CameraEntity needs a service and a camera id");
        }
    }

    const ::std::string& cameraId() const override {
        return cameraId_;
    }

    ::async::task<::tl::expected<::rosa::hardware::CameraDeviceInfo, ::rosa::Failure<::rosa::TransportError>>>
    getDeviceInfo() override {
        using ServiceResult =
            ::tl::expected<::tl::optional<::rosa::hardware::CameraDeviceInfo>, ::rosa::Failure<::rosa::TransportError>>;
        using EntityResult =
            ::tl::expected<::rosa::hardware::CameraDeviceInfo, ::rosa::Failure<::rosa::TransportError>>;
        return service_->getDeviceInfo(cameraId_).then([id = cameraId_](ServiceResult result) -> EntityResult {
            if (!result) {
                return ::tl::make_unexpected(result.error());
            }
            if (!*result) {
                return ::tl::make_unexpected(::rosa::Failure<::rosa::TransportError>(::rosa::TransportError::kNotFound,
                                                                                     0, "unknown camera: " + id));
            }
            return ::std::move(**result);
        });
    }

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::hardware::CameraControlError, ::rosa::TransportError>>>
    open() override {
        return service_->open(cameraId_);
    }

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>> close() override {
        return service_->close(cameraId_);
    }

    ::rosa::StateView<::rosa::hardware::CameraStatus, ::rosa::Issue<::rosa::TransportError>> observeStatus() override {
        return service_->observeStatus(cameraId_);
    }

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::hardware::StreamControlError, ::rosa::TransportError>>>
    startStreams(::std::vector<::std::string> streamIds) override {
        return service_->startStreams(cameraId_, ::std::move(streamIds));
    }

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>> stopStreams(
        ::std::vector<::std::string> streamIds) override {
        return service_->stopStreams(cameraId_, ::std::move(streamIds));
    }

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>> stopAllStreams() override {
        return service_->stopAllStreams(cameraId_);
    }

    ::async::task<::tl::expected<::rosa::hardware::CameraFrame,
                                 ::rosa::Failure<::rosa::hardware::CaptureError, ::rosa::TransportError>>>
    captureFrame(::std::string streamId) override {
        return service_->captureFrame(cameraId_, ::std::move(streamId));
    }

    ::async::task<::tl::expected<::std::vector<::rosa::hardware::CameraFrame>,
                                 ::rosa::Failure<::rosa::hardware::CaptureError, ::rosa::TransportError>>>
    captureFrames(::std::vector<::std::string> streamIds) override {
        return service_->captureFrames(cameraId_, ::std::move(streamIds));
    }

    ::rosa::EventStream<::rosa::hardware::CameraFrame, ::rosa::Issue<::rosa::TransportError>> streamFrames(
        ::std::string streamId) override {
        return service_->streamFrames(cameraId_, ::std::move(streamId));
    }

    ::async::task<
        ::tl::expected<::std::vector<::rosa::hardware::StreamProfile>, ::rosa::Failure<::rosa::TransportError>>>
    listSupportedStreamProfiles() override {
        return service_->listSupportedStreamProfiles(cameraId_);
    }

    ::async::task<
        ::tl::expected<::tl::optional<::rosa::hardware::StreamProfile>, ::rosa::Failure<::rosa::TransportError>>>
    getStreamProfile(::std::string streamId) override {
        return service_->getStreamProfile(cameraId_, ::std::move(streamId));
    }

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::hardware::StreamProfileError, ::rosa::TransportError>>>
    setStreamProfile(::rosa::hardware::StreamProfile profile) override {
        return service_->setStreamProfile(cameraId_, ::std::move(profile));
    }

    ::rosa::StateView<::rosa::hardware::StreamSettings, ::rosa::Issue<::rosa::TransportError>> observeStreamSettings(
        ::std::string streamId) override {
        return service_->observeStreamSettings(cameraId_, ::std::move(streamId));
    }

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::hardware::StreamSettingsError, ::rosa::TransportError>>>
    setStreamSettings(::rosa::hardware::StreamSettings settings) override {
        return service_->setStreamSettings(cameraId_, ::std::move(settings));
    }

    ::async::task<
        ::tl::expected<::std::vector<::rosa::hardware::CameraCalibration>, ::rosa::Failure<::rosa::TransportError>>>
    listCalibrations() override {
        return service_->listCalibrations(cameraId_);
    }

    ::rosa::StateView<::rosa::hardware::CameraCalibration, ::rosa::Issue<::rosa::TransportError>> observeCalibration(
        ::std::string streamId) override {
        return service_->observeCalibration(cameraId_, ::std::move(streamId));
    }

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::hardware::CalibrationError, ::rosa::TransportError>>>
    setCalibration(::rosa::hardware::CameraCalibration calibration) override {
        return service_->setCalibration(cameraId_, ::std::move(calibration));
    }

   private:
    ::std::shared_ptr<::rosa::hardware::CameraService> service_;
    ::std::string cameraId_;
};

} // namespace rosa::hardware::detail
