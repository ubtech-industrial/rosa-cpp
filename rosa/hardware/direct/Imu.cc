#include "rosa/hardware/direct/Imu.h"

#include <gsl/assert>
#include <utility>

namespace rosa::hardware::direct {
namespace {
using ::rosa::spatial::direct::finite;

template <class Value>
bool validOptional(const ::rosa::direct::InlineOptional<Value>& value) noexcept {
    return value.isValid() && (!value.hasValue() || finite(value.value()));
}
} // namespace

bool ImuMeasurement::valid() const noexcept {
    return imuId.isValid() && !imuId.empty() && frameId.isValid() && validUptime(sampledAt) &&
           finite(linearAccelerationMeterPerSecSq) && finite(angularVelocityRadPerSec) && validOptional(orientation) &&
           validOptional(magneticFieldTesla);
}

Imu::Imu(std::shared_ptr<ImuService> service, std::string imuId)
    : service_(std::move(service)), imuId_(std::move(imuId)) {
    Expects(service_ != nullptr);
}

Imu::~Imu() = default;

const std::string& Imu::imuId() const noexcept {
    return imuId_;
}

::tl::expected<::rosa::hardware::direct::Reader<ImuMeasurement>, Imu::OpFailureType> Imu::measurements() const {
    return service_->observeMeasurements(imuId_);
}

::tl::expected<ImuStatusView, Imu::OpFailureType> Imu::status() const {
    return service_->observeStatus(imuId_);
}

::tl::expected<ImuDescriptor, Imu::OpFailureType> Imu::queryDescriptor() const {
    auto info = service_->queryDescriptor(imuId_);
    if (!info) {
        auto reason = info.error().getIf<::rosa::remote::TransportError>();
        return ::tl::make_unexpected(OpFailureType(reason ? *reason : ::rosa::remote::TransportError::kUnknown,
                                                   info.error().code(), info.error().message()));
    }
    if (!*info)
        return ::tl::make_unexpected(OpFailureType(ImuError::kImuNotFound));
    return std::move(**info);
}

} // namespace rosa::hardware::direct
