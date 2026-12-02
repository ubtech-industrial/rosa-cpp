#include "rosa/hardware/direct/Imu.h"

#include <cmath>
#include <gsl/assert>
#include <utility>

namespace rosa::hardware::direct {
namespace {
using ::rosa::geometry::direct::finite;

template <class T>
bool finiteOptional(const ::rosa::direct::InplaceOptional<T>& value) noexcept {
    return value.valid() && (!value || finite(*value));
}
} // namespace

bool ImuMeasurement::valid() const noexcept {
    return sensorId.valid() && !sensorId.empty() && frameId.valid() && finite(linearAcceleration) &&
           finite(linearAccelerationCovariance) && finite(angularVelocity) && finite(angularVelocityCovariance) &&
           finiteOptional(orientation) && finite(orientationCovariance) && finiteOptional(magneticField) &&
           finite(magneticFieldCovariance) && temperature.valid() && (!temperature || std::isfinite(*temperature)) &&
           (orientation || !orientationCovariance) && (magneticField || !magneticFieldCovariance);
}

ImuSensor::ImuSensor(std::shared_ptr<ImuSensorService> service, std::string sensorId)
    : service_(std::move(service)), sensorId_(std::move(sensorId)) {
    Expects(service_ != nullptr);
}

ImuSensor::~ImuSensor() = default;

const std::string& ImuSensor::sensorId() const noexcept {
    return sensorId_;
}

::tl::expected<::rosa::direct::Reader<ImuMeasurement>, ImuSensor::FailureType> ImuSensor::measurements() {
    return service_->subscribeMeasurements(sensorId_);
}

::tl::expected<ImuDeviceInfo, ImuSensor::FailureType> ImuSensor::getDeviceInfo() {
    auto info = service_->getDeviceInfo(sensorId_);
    if (!info)
        return ::tl::make_unexpected(info.error());
    if (!*info)
        return ::tl::make_unexpected(FailureType(TransportError::kNotFound));
    return std::move(**info);
}

::tl::expected<::rosa::direct::Lease<ImuMeasurement>, ImuSensor::FailureType> ImuSensor::getLatestMeasurement() {
    return service_->getLatestMeasurement(sensorId_);
}

::tl::expected<ImuSensorStatusView, ImuSensor::FailureType> ImuSensor::observeStatus() {
    return service_->observeStatus(sensorId_);
}

CalibrateResult ImuSensor::calibrateZeroBias(std::chrono::nanoseconds duration) {
    return service_->calibrateZeroBias(sensorId_, duration);
}

} // namespace rosa::hardware::direct
