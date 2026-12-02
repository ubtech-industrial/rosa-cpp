// Hand-written ROSA discovery binding over the generated gRPC client (see GENERATION_NOTES.md).
#pragma once

#include <rosa/context/ServiceSelector.h>
#include <rosa/hardware/Lidar2d.h>
#include <rosa/service/ServiceTypes.h>

#include <memory>
#include <optional>
#include <string>
#include <string_view>

namespace rosa::hardware {
inline constexpr ::std::string_view kLidar2DSensorServiceServiceNamespace = "hardware.grpc";
inline constexpr ::std::string_view kLidar2DSensorServiceServiceName = "Lidar2DSensorService";
inline constexpr ::std::string_view kLidar2DSensorServiceGrpcServiceFqn = "rosa.hardware.grpc.Lidar2DSensorService";

inline ::rosa::service::ServiceKey lidar2DSensorServiceServiceKey() {
    return {::std::string(kLidar2DSensorServiceServiceNamespace), ::std::string(kLidar2DSensorServiceServiceName), {}};
}
} // namespace rosa::hardware

namespace rosa::context::detail {
class ContextRuntime;
}

namespace rosa::hardware::detail {

class Lidar2DSensorServiceGatewayProxy final : public ::rosa::hardware::Lidar2DSensorService {
   public:
    explicit Lidar2DSensorServiceGatewayProxy(::std::shared_ptr<::rosa::context::detail::ContextRuntime> runtime,
                                              ::rosa::service::ServiceKey key,
                                              ::rosa::context::ServiceSelector selector);
    ~Lidar2DSensorServiceGatewayProxy() override;

    Lidar2DSensorServiceGatewayProxy(const Lidar2DSensorServiceGatewayProxy&) = delete;
    Lidar2DSensorServiceGatewayProxy& operator=(const Lidar2DSensorServiceGatewayProxy&) = delete;

    ::async::task<
        ::tl::expected<::std::vector<::rosa::hardware::Lidar2DDeviceInfo>, ::rosa::Failure<::rosa::TransportError>>>
    listSensors() override;

    ::async::task<::tl::expected<::std::vector<::std::string>, ::rosa::Failure<::rosa::TransportError>>> listSensorIds()
        override;

    ::async::task<
        ::tl::expected<::tl::optional<::rosa::hardware::Lidar2DDeviceInfo>, ::rosa::Failure<::rosa::TransportError>>>
    getDeviceInfo(::std::string sensorId) override;

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::hardware::ScanControlError, ::rosa::TransportError>>>
    startScanning(::std::string sensorId) override;

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>> stopScanning(
        ::std::string sensorId) override;

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::hardware::ScanFrequencyError, ::rosa::TransportError>>>
    setScanFrequency(::std::string sensorId, double frequencyHz) override;

    ::async::task<::tl::expected<::tl::optional<::rosa::hardware::LaserScan>, ::rosa::Failure<::rosa::TransportError>>>
    getLatestScan(::std::string sensorId) override;

    ::rosa::EventStream<::rosa::hardware::LaserScan, ::rosa::Issue<::rosa::TransportError>> subscribeScans(
        ::std::string sensorId) override;

    ::rosa::StateView<::rosa::hardware::Lidar2DStatus, ::rosa::Issue<::rosa::TransportError>> observeStatus(
        ::std::string sensorId) override;

   public:
    struct Impl;

   private:
    ::std::unique_ptr<Impl> impl_;
};

} // namespace rosa::hardware::detail
