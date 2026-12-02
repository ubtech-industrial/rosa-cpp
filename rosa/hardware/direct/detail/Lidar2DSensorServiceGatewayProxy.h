#pragma once

#include <rosa/context/ServiceSelector.h>
#include <rosa/context/detail/ContextRuntime.h>
#include <rosa/hardware/direct/Lidar2d.h>

#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <vector>

namespace rosa::hardware::direct::detail {

inline constexpr ::std::string_view kDirectLidarServiceNamespace = "hardware.direct";
inline constexpr ::std::string_view kDirectLidarServiceName = "Lidar2DSensorService";

inline ::rosa::service::ServiceKey directLidar2DServiceKey() {
    return {::std::string(kDirectLidarServiceNamespace), ::std::string(kDirectLidarServiceName), {}};
}

class Lidar2DSensorServiceIceoryx2Proxy;

// Synchronous gateway over the shared-memory channel. It resolves every
// matching provider, calls each one, and combines the results. Capability
// methods that hand out a Lease / Reader / StateView require exactly one
// target, because their ownership cannot be merged.
class Lidar2DSensorServiceGatewayProxy final : public ::rosa::hardware::direct::Lidar2DSensorService {
   public:
    Lidar2DSensorServiceGatewayProxy(::std::shared_ptr<::rosa::context::detail::ContextRuntime> runtime,
                                     ::rosa::service::ServiceKey key, ::rosa::context::ServiceSelector selector);
    ~Lidar2DSensorServiceGatewayProxy() override;

    Lidar2DSensorServiceGatewayProxy(const Lidar2DSensorServiceGatewayProxy&) = delete;
    Lidar2DSensorServiceGatewayProxy& operator=(const Lidar2DSensorServiceGatewayProxy&) = delete;

    ::tl::expected<::std::vector<::rosa::hardware::direct::Lidar2DDeviceInfo>, ::rosa::hardware::direct::Lidar2DFailure>
    listSensors() override;
    ::tl::expected<::std::vector<::std::string>, ::rosa::hardware::direct::Lidar2DFailure> listSensorIds() override;
    ::tl::expected<::tl::optional<::rosa::hardware::direct::Lidar2DDeviceInfo>,
                   ::rosa::hardware::direct::Lidar2DFailure>
    getDeviceInfo(::std::string_view sensorId) override;
    ::rosa::hardware::direct::ScanControlResult startScanning(::std::string_view sensorId) override;
    ::tl::expected<void, ::rosa::hardware::direct::Lidar2DFailure> stopScanning(::std::string_view sensorId) override;
    ::rosa::hardware::direct::ScanFrequencyResult setScanFrequency(::std::string_view sensorId,
                                                                   double frequencyHz) override;
    ::tl::expected<::rosa::direct::Lease<::rosa::hardware::direct::LaserScan>, ::rosa::hardware::direct::Lidar2DFailure>
    getLatestScan(::std::string_view sensorId) override;
    ::tl::expected<::rosa::direct::Reader<::rosa::hardware::direct::LaserScan>,
                   ::rosa::hardware::direct::Lidar2DFailure>
    subscribeScans(::std::string_view sensorId) override;
    ::tl::expected<::rosa::hardware::direct::Lidar2DStatusView, ::rosa::hardware::direct::Lidar2DFailure> observeStatus(
        ::std::string_view sensorId) override;

   private:
    using Service = ::rosa::hardware::direct::Lidar2DSensorService;
    using TargetList = ::std::vector<::std::shared_ptr<Service>>;

    // Lazily resolves and caches the target snapshot.
    ::tl::expected<::std::shared_ptr<TargetList>, ::rosa::hardware::direct::Lidar2DFailure> targets() const;
    ::tl::expected<::std::shared_ptr<Service>, ::rosa::hardware::direct::Lidar2DFailure> singleTarget(
        ::std::string_view capability) const;

    ::std::shared_ptr<::rosa::context::detail::ContextRuntime> runtime_;
    ::rosa::service::ServiceKey key_;
    ::rosa::context::ServiceSelector selector_;
    mutable ::std::mutex mutex_;
    mutable ::std::shared_ptr<TargetList> targets_;
};

} // namespace rosa::hardware::direct::detail
