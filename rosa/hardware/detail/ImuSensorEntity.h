#pragma once

#include <async++.h>
#include <rosa/hardware/Imu.h>

#include <chrono>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>

namespace rosa::hardware::detail {

// Adapts the multi-sensor ImuSensorService to the single-device ImuSensor
// interface. The sensor id is a product id passed to every service call; it is
// not a Registry instance and this class performs no discovery or probing.
class ImuSensorEntity final : public ::rosa::hardware::ImuSensor {
   public:
    ImuSensorEntity(::std::shared_ptr<::rosa::hardware::ImuSensorService> service, ::std::string sensorId)
        : service_(::std::move(service)), sensorId_(::std::move(sensorId)) {
        if (!service_ || sensorId_.empty()) {
            throw ::std::invalid_argument("ImuSensorEntity needs a service and a sensor id");
        }
    }

    const ::std::string& sensorId() const override {
        return sensorId_;
    }

    ::rosa::EventStream<::rosa::hardware::ImuMeasurement, ::rosa::Issue<::rosa::TransportError>> measurements()
        const override {
        return service_->subscribeMeasurements(sensorId_);
    }

    ::async::task<::tl::expected<::rosa::hardware::ImuDeviceInfo, ::rosa::Failure<::rosa::TransportError>>>
    getDeviceInfo() override {
        using ServiceResult =
            ::tl::expected<::tl::optional<::rosa::hardware::ImuDeviceInfo>, ::rosa::Failure<::rosa::TransportError>>;
        using EntityResult = ::tl::expected<::rosa::hardware::ImuDeviceInfo, ::rosa::Failure<::rosa::TransportError>>;
        return service_->getDeviceInfo(sensorId_).then([id = sensorId_](ServiceResult result) -> EntityResult {
            if (!result) {
                return ::tl::make_unexpected(result.error());
            }
            if (!*result) {
                return ::tl::make_unexpected(::rosa::Failure<::rosa::TransportError>(::rosa::TransportError::kNotFound,
                                                                                     0, "unknown imu sensor: " + id));
            }
            return ::std::move(**result);
        });
    }

    ::async::task<
        ::tl::expected<::tl::optional<::rosa::hardware::ImuMeasurement>, ::rosa::Failure<::rosa::TransportError>>>
    getLatestMeasurement() override {
        return service_->getLatestMeasurement(sensorId_);
    }

    ::rosa::StateView<::rosa::hardware::ImuSensorStatus, ::rosa::Issue<::rosa::TransportError>> observeStatus()
        override {
        return service_->observeStatus(sensorId_);
    }

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::hardware::ImuCalibrationError, ::rosa::TransportError>>>
    calibrateZeroBias(::std::chrono::duration<int64_t, ::std::nano> duration) override {
        return service_->calibrateZeroBias(sensorId_, duration);
    }

   private:
    ::std::shared_ptr<::rosa::hardware::ImuSensorService> service_;
    ::std::string sensorId_;
};

} // namespace rosa::hardware::detail
