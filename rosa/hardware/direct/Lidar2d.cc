#include "rosa/hardware/direct/Lidar2d.h"

#include <cmath>
#include <gsl/assert>
#include <utility>

namespace rosa::hardware::direct {

bool LaserScan::valid() const noexcept {
    const double fields[] = {angleMin, angleMax, angleIncrement, timeIncrement, scanTime, rangeMin, rangeMax};
    for (double field : fields)
        if (!std::isfinite(field))
            return false;
    return sensorId.valid() && !sensorId.empty() && frameId.valid() && !ranges_.empty() &&
           (intensities_.empty() || intensities_.size() == ranges_.size()) && rangeMin <= rangeMax;
}

Lidar2DSensor::Lidar2DSensor(std::shared_ptr<Lidar2DSensorService> service, std::string sensorId)
    : service_(std::move(service)), sensorId_(std::move(sensorId)) {
    Expects(service_ != nullptr);
}

Lidar2DSensor::~Lidar2DSensor() = default;

const std::string& Lidar2DSensor::sensorId() const noexcept {
    return sensorId_;
}

::tl::expected<::rosa::direct::Reader<LaserScan>, Lidar2DSensor::FailureType> Lidar2DSensor::scans() {
    return service_->subscribeScans(sensorId_);
}

::tl::expected<Lidar2DDeviceInfo, Lidar2DSensor::FailureType> Lidar2DSensor::getDeviceInfo() {
    auto info = service_->getDeviceInfo(sensorId_);
    if (!info)
        return ::tl::make_unexpected(info.error());
    if (!*info)
        return ::tl::make_unexpected(FailureType(TransportError::kNotFound, 0, "lidar not found: " + sensorId_));
    return std::move(**info);
}

ScanControlResult Lidar2DSensor::startScanning() {
    return service_->startScanning(sensorId_);
}

::tl::expected<void, Lidar2DSensor::FailureType> Lidar2DSensor::stopScanning() {
    return service_->stopScanning(sensorId_);
}

ScanFrequencyResult Lidar2DSensor::setScanFrequency(double frequencyHz) {
    return service_->setScanFrequency(sensorId_, frequencyHz);
}

::tl::expected<::rosa::direct::Lease<LaserScan>, Lidar2DSensor::FailureType> Lidar2DSensor::getLatestScan() {
    return service_->getLatestScan(sensorId_);
}

::tl::expected<Lidar2DStatusView, Lidar2DSensor::FailureType> Lidar2DSensor::observeStatus() {
    return service_->observeStatus(sensorId_);
}

} // namespace rosa::hardware::direct
