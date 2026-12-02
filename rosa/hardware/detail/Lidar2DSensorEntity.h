#pragma once

#include <async++.h>
#include <rosa/hardware/Lidar2d.h>

#include <memory>
#include <stdexcept>
#include <string>
#include <utility>

namespace rosa::hardware::detail {

// Adapts the multi-sensor Lidar2DSensorService to the single-device
// Lidar2DSensor interface. The sensor id is a product id passed to every
// service call; it is not a Registry instance and this class performs no
// discovery or probing.
class Lidar2DSensorEntity final : public ::rosa::hardware::Lidar2DSensor {
   public:
    Lidar2DSensorEntity(::std::shared_ptr<::rosa::hardware::Lidar2DSensorService> service, ::std::string sensorId)
        : service_(::std::move(service)), sensorId_(::std::move(sensorId)) {
        if (!service_ || sensorId_.empty()) {
            throw ::std::invalid_argument("Lidar2DSensorEntity needs a service and a sensor id");
        }
    }

    const ::std::string& sensorId() const override {
        return sensorId_;
    }

    ::rosa::EventStream<::rosa::hardware::LaserScan, ::rosa::Issue<::rosa::TransportError>> scans() const override {
        return service_->subscribeScans(sensorId_);
    }

    ::async::task<::tl::expected<::rosa::hardware::Lidar2DDeviceInfo, ::rosa::Failure<::rosa::TransportError>>>
    getDeviceInfo() override {
        using ServiceResult = ::tl::expected<::tl::optional<::rosa::hardware::Lidar2DDeviceInfo>,
                                             ::rosa::Failure<::rosa::TransportError>>;
        using EntityResult =
            ::tl::expected<::rosa::hardware::Lidar2DDeviceInfo, ::rosa::Failure<::rosa::TransportError>>;
        return service_->getDeviceInfo(sensorId_).then([id = sensorId_](ServiceResult result) -> EntityResult {
            if (!result) {
                return ::tl::make_unexpected(result.error());
            }
            if (!*result) {
                return ::tl::make_unexpected(::rosa::Failure<::rosa::TransportError>(::rosa::TransportError::kNotFound,
                                                                                     0, "unknown lidar sensor: " + id));
            }
            return ::std::move(**result);
        });
    }

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::hardware::ScanControlError, ::rosa::TransportError>>>
    startScanning() override {
        return service_->startScanning(sensorId_);
    }

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>> stopScanning() override {
        return service_->stopScanning(sensorId_);
    }

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::hardware::ScanFrequencyError, ::rosa::TransportError>>>
    setScanFrequency(double frequencyHz) override {
        return service_->setScanFrequency(sensorId_, frequencyHz);
    }

    ::async::task<::tl::expected<::tl::optional<::rosa::hardware::LaserScan>, ::rosa::Failure<::rosa::TransportError>>>
    getLatestScan() override {
        return service_->getLatestScan(sensorId_);
    }

    ::rosa::StateView<::rosa::hardware::Lidar2DStatus, ::rosa::Issue<::rosa::TransportError>> observeStatus() override {
        return service_->observeStatus(sensorId_);
    }

   private:
    ::std::shared_ptr<::rosa::hardware::Lidar2DSensorService> service_;
    ::std::string sensorId_;
};

} // namespace rosa::hardware::detail
