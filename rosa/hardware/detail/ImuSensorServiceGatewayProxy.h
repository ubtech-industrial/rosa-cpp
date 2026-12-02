// Hand-written ROSA discovery binding over the generated gRPC client (see GENERATION_NOTES.md).
#pragma once

#include <rosa/context/ServiceSelector.h>
#include <rosa/hardware/Imu.h>
#include <rosa/service/ServiceTypes.h>

#include <memory>
#include <optional>
#include <string>
#include <string_view>

namespace rosa::hardware {
inline constexpr ::std::string_view kImuSensorServiceServiceNamespace = "hardware.grpc";
inline constexpr ::std::string_view kImuSensorServiceServiceName = "ImuSensorService";
inline constexpr ::std::string_view kImuSensorServiceGrpcServiceFqn = "rosa.hardware.grpc.ImuSensorService";

inline ::rosa::service::ServiceKey imuSensorServiceServiceKey() {
    return {::std::string(kImuSensorServiceServiceNamespace), ::std::string(kImuSensorServiceServiceName), {}};
}
} // namespace rosa::hardware

namespace rosa::context::detail {
class ContextRuntime;
}

namespace rosa::hardware::detail {

class ImuSensorServiceGatewayProxy final : public ::rosa::hardware::ImuSensorService {
   public:
    explicit ImuSensorServiceGatewayProxy(::std::shared_ptr<::rosa::context::detail::ContextRuntime> runtime,
                                          ::rosa::service::ServiceKey key, ::rosa::context::ServiceSelector selector);
    ~ImuSensorServiceGatewayProxy() override;

    ImuSensorServiceGatewayProxy(const ImuSensorServiceGatewayProxy&) = delete;
    ImuSensorServiceGatewayProxy& operator=(const ImuSensorServiceGatewayProxy&) = delete;

    ::async::task<
        ::tl::expected<::std::vector<::rosa::hardware::ImuDeviceInfo>, ::rosa::Failure<::rosa::TransportError>>>
    listSensors() override;

    ::async::task<::tl::expected<::std::vector<::std::string>, ::rosa::Failure<::rosa::TransportError>>> listSensorIds()
        override;

    ::async::task<
        ::tl::expected<::tl::optional<::rosa::hardware::ImuDeviceInfo>, ::rosa::Failure<::rosa::TransportError>>>
    getDeviceInfo(::std::string sensorId) override;

    ::rosa::EventStream<::rosa::hardware::ImuMeasurement, ::rosa::Issue<::rosa::TransportError>> subscribeMeasurements(
        ::std::string sensorId) override;

    ::async::task<
        ::tl::expected<::tl::optional<::rosa::hardware::ImuMeasurement>, ::rosa::Failure<::rosa::TransportError>>>
    getLatestMeasurement(::std::string sensorId) override;

    ::rosa::StateView<::rosa::hardware::ImuSensorStatus, ::rosa::Issue<::rosa::TransportError>> observeStatus(
        ::std::string sensorId) override;

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::hardware::ImuCalibrationError, ::rosa::TransportError>>>
    calibrateZeroBias(::std::string sensorId, ::std::chrono::duration<int64_t, ::std::nano> duration) override;

   public:
    struct Impl;

   private:
    ::std::unique_ptr<Impl> impl_;
};

} // namespace rosa::hardware::detail
