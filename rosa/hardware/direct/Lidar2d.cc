#include "rosa/hardware/direct/Lidar2d.h"

#include <cmath>
#include <gsl/assert>
#include <utility>

namespace rosa::hardware::direct {

bool LaserScan::valid() const noexcept {
    return lidarId.isValid() && !lidarId.empty() && frameId.isValid() && validUptime(sampledAt) &&
           std::isfinite(startAngleRad) && std::isfinite(endAngleRad) && std::isfinite(angleIncrementRad) &&
           scanDuration.count() >= 0 && std::isfinite(minRangeMeter) && std::isfinite(maxRangeMeter) &&
           minRangeMeter >= 0.0 && minRangeMeter <= maxRangeMeter && !ranges_.empty() &&
           (intensities_.empty() || intensities_.size() == ranges_.size());
}

Lidar2D::Lidar2D(std::shared_ptr<Lidar2DService> service, std::string lidarId)
    : service_(std::move(service)), lidarId_(std::move(lidarId)) {
    Expects(service_ != nullptr);
}

Lidar2D::~Lidar2D() = default;

const std::string& Lidar2D::lidarId() const noexcept {
    return lidarId_;
}

::tl::expected<::rosa::hardware::direct::Reader<LaserScan>, Lidar2D::OpFailureType> Lidar2D::scans() const {
    return service_->observeScans(lidarId_);
}

::tl::expected<Lidar2DStatusView, Lidar2D::OpFailureType> Lidar2D::status() const {
    return service_->observeStatus(lidarId_);
}

::tl::expected<Lidar2DDescriptor, Lidar2D::OpFailureType> Lidar2D::queryDescriptor() const {
    auto info = service_->queryDescriptor(lidarId_);
    if (!info) {
        auto reason = info.error().getIf<::rosa::remote::TransportError>();
        return ::tl::make_unexpected(OpFailureType(reason ? *reason : ::rosa::remote::TransportError::kUnknown,
                                                   info.error().code(), info.error().message()));
    }
    if (!*info)
        return ::tl::make_unexpected(OpFailureType(Lidar2DError::kLidar2DNotFound));
    return std::move(**info);
}

Lidar2DResult Lidar2D::setScanFrequency(double frequencyHz) {
    return service_->setScanFrequency(lidarId_, frequencyHz);
}

} // namespace rosa::hardware::direct
