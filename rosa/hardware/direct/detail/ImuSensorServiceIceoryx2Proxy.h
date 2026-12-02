#pragma once

#include <chrono>
#include <memory>
#include <string>
#include <vector>

#include "rosa/hardware/direct/Imu.h"

namespace rosa::hardware::direct::detail {

struct ImuProxyOptions {
    // How long a call waits for the unit's answer beyond the calibration
    // itself; also the request's deadline, past which the unit does not act
    // on it.
    std::chrono::milliseconds replyTimeout{2000};
};

// The client half of the iceoryx2 direct IMU binding, for every unit on the
// board. Units are discovered from their hosts' info streams, so discovering,
// reading the status and measurements send no request and take no place on
// the host; calibrateZeroBias opens its request client on its first call and
// keeps it (kResourceExhausted once the host's maxProxies are taken), and
// waits for the calibration's duration plus replyTimeout. One reply channel
// per unit serves its calls, one at a time, so a second calibration through
// the same proxy waits for the first instead of finding the unit busy. Status
// views of one unit share one listening per proxy, which stops with the last
// view; getLatestMeasurement keeps it for the proxy's lifetime. Measurements
// are read in place.
class ImuSensorServiceIceoryx2Proxy final : public ImuSensorService {
   public:
    explicit ImuSensorServiceIceoryx2Proxy(ImuProxyOptions options = {});
    ~ImuSensorServiceIceoryx2Proxy() override;

    ::tl::expected<std::vector<ImuDeviceInfo>, FailureType> listSensors() override;
    ::tl::expected<std::vector<std::string>, FailureType> listSensorIds() override;
    ::tl::expected<::tl::optional<ImuDeviceInfo>, FailureType> getDeviceInfo(std::string_view sensorId) override;
    ::tl::expected<::rosa::direct::Reader<ImuMeasurement>, FailureType> subscribeMeasurements(
        std::string_view sensorId) override;
    ::tl::expected<::rosa::direct::Lease<ImuMeasurement>, FailureType> getLatestMeasurement(
        std::string_view sensorId) override;
    ::tl::expected<ImuSensorStatusView, FailureType> observeStatus(std::string_view sensorId) override;
    CalibrateResult calibrateZeroBias(std::string_view sensorId, std::chrono::nanoseconds duration) override;

   private:
    struct Impl;
    std::shared_ptr<Impl> impl_;
};

} // namespace rosa::hardware::direct::detail
