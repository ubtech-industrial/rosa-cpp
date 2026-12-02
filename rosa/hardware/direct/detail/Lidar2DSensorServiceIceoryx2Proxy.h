#pragma once

#include <chrono>
#include <memory>
#include <string>
#include <vector>

#include "rosa/hardware/direct/Lidar2d.h"

namespace rosa::hardware::direct::detail {

struct Lidar2DProxyOptions {
    // How long a call waits for the scanner's answer; also the request's
    // deadline, past which the scanner does not act on it.
    std::chrono::milliseconds replyTimeout{2000};
};

// The client half of the iceoryx2 direct 2D lidar binding, for every scanner
// on the board. Scanners are discovered from their hosts' info streams, and a
// scanner's description is read from it and cached until its host is found
// gone, so discovering, reading the status and scans send no request and take
// no place on the host. A method's request client is opened on its first call
// and kept: each proxy takes one place per method it calls
// (kResourceExhausted once the host's maxProxies are taken). One reply
// channel per scanner serves its calls, one at a time; a restarted host is
// reconnected to. While a scanner's host is absent, calls fail as for a
// scanner that is not there. Status views of one scanner share one listening
// per proxy, which stops with the last view; getLatestScan keeps it for the
// proxy's lifetime. Scans are read in place.
class Lidar2DSensorServiceIceoryx2Proxy final : public Lidar2DSensorService {
   public:
    explicit Lidar2DSensorServiceIceoryx2Proxy(Lidar2DProxyOptions options = {});
    ~Lidar2DSensorServiceIceoryx2Proxy() override;

    ::tl::expected<std::vector<Lidar2DDeviceInfo>, FailureType> listSensors() override;
    ::tl::expected<std::vector<std::string>, FailureType> listSensorIds() override;
    ::tl::expected<::tl::optional<Lidar2DDeviceInfo>, FailureType> getDeviceInfo(std::string_view sensorId) override;
    ScanControlResult startScanning(std::string_view sensorId) override;
    ::tl::expected<void, FailureType> stopScanning(std::string_view sensorId) override;
    ScanFrequencyResult setScanFrequency(std::string_view sensorId, double frequencyHz) override;
    ::tl::expected<::rosa::direct::Lease<LaserScan>, FailureType> getLatestScan(std::string_view sensorId) override;
    ::tl::expected<::rosa::direct::Reader<LaserScan>, FailureType> subscribeScans(std::string_view sensorId) override;
    ::tl::expected<Lidar2DStatusView, FailureType> observeStatus(std::string_view sensorId) override;

   private:
    struct Impl;
    std::shared_ptr<Impl> impl_;
};

} // namespace rosa::hardware::direct::detail
