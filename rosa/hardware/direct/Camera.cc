#include "rosa/hardware/direct/Camera.h"

#include <cstring>
#include <gsl/assert>
#include <utility>

namespace rosa::hardware::direct {

bool CameraFrame::valid() const noexcept {
    // Read the flag's byte without loading it as bool, which a byte other
    // than 0 or 1 would make undefined.
    unsigned char flag = 0;
    std::memcpy(&flag, &isBigEndian, sizeof(flag));
    return streamId.valid() && !streamId.empty() && frameId.valid() && flag <= 1 && height > 0 && width > 0 &&
           step >= width && encoding.valid() && !encoding.empty() &&
           static_cast<uint64_t>(height) * step == data().size();
}

Camera::Camera(std::shared_ptr<CameraService> service, std::string cameraId)
    : service_(std::move(service)), cameraId_(std::move(cameraId)) {
    Expects(service_ != nullptr);
}

Camera::~Camera() = default;

const std::string& Camera::cameraId() const noexcept {
    return cameraId_;
}

::tl::expected<CameraDeviceInfo, Camera::FailureType> Camera::getDeviceInfo() {
    auto info = service_->getDeviceInfo(cameraId_);
    if (!info)
        return ::tl::make_unexpected(info.error());
    if (!*info)
        return ::tl::make_unexpected(FailureType(TransportError::kNotFound));
    return std::move(**info);
}

CameraControlResult Camera::open() {
    return service_->open(cameraId_);
}

::tl::expected<void, Camera::FailureType> Camera::close() {
    return service_->close(cameraId_);
}

::tl::expected<CameraStatusView, Camera::FailureType> Camera::observeStatus() {
    return service_->observeStatus(cameraId_);
}

StreamControlResult Camera::startStreams(gsl::span<const std::string_view> streamIds) {
    return service_->startStreams(cameraId_, streamIds);
}

::tl::expected<void, Camera::FailureType> Camera::stopStreams(gsl::span<const std::string_view> streamIds) {
    return service_->stopStreams(cameraId_, streamIds);
}

::tl::expected<void, Camera::FailureType> Camera::stopAllStreams() {
    return service_->stopAllStreams(cameraId_);
}

CaptureResult Camera::captureFrame(std::string_view streamId, std::chrono::nanoseconds timeout) {
    return service_->captureFrame(cameraId_, streamId, timeout);
}

CapturesResult Camera::captureFrames(gsl::span<const std::string_view> streamIds, std::chrono::nanoseconds timeout) {
    return service_->captureFrames(cameraId_, streamIds, timeout);
}

::tl::expected<::rosa::direct::Reader<CameraFrame>, Camera::FailureType> Camera::streamFrames(
    std::string_view streamId) {
    return service_->streamFrames(cameraId_, streamId);
}

::tl::expected<std::vector<StreamProfile>, Camera::FailureType> Camera::listSupportedStreamProfiles() {
    return service_->listSupportedStreamProfiles(cameraId_);
}

::tl::expected<::tl::optional<StreamProfile>, Camera::FailureType> Camera::getStreamProfile(std::string_view streamId) {
    return service_->getStreamProfile(cameraId_, streamId);
}

StreamProfileResult Camera::setStreamProfile(const StreamProfile& profile) {
    return service_->setStreamProfile(cameraId_, profile);
}

::tl::expected<StreamSettingsView, Camera::FailureType> Camera::observeStreamSettings(std::string_view streamId) {
    return service_->observeStreamSettings(cameraId_, streamId);
}

StreamSettingsResult Camera::setStreamSettings(const StreamSettings& settings) {
    return service_->setStreamSettings(cameraId_, settings);
}

::tl::expected<std::vector<CameraCalibration>, Camera::FailureType> Camera::listCalibrations() {
    return service_->listCalibrations(cameraId_);
}

::tl::expected<CameraCalibrationView, Camera::FailureType> Camera::observeCalibration(std::string_view streamId) {
    return service_->observeCalibration(cameraId_, streamId);
}

CalibrationResult Camera::setCalibration(const CameraCalibration& calibration) {
    return service_->setCalibration(cameraId_, calibration);
}

} // namespace rosa::hardware::direct
