// Hand-written ROSA discovery binding over the generated gRPC client (see GENERATION_NOTES.md).
#pragma once

#include <rosa/context/ServiceSelector.h>
#include <rosa/hardware/Chassis.h>
#include <rosa/service/ServiceTypes.h>

#include <memory>
#include <optional>
#include <string>
#include <string_view>

namespace rosa::hardware {
inline constexpr ::std::string_view kChassisServiceNamespace = "hardware.grpc";
inline constexpr ::std::string_view kChassisServiceName = "Chassis";
inline constexpr ::std::string_view kChassisGrpcServiceFqn = "rosa.hardware.grpc.Chassis";

inline ::rosa::service::ServiceKey chassisServiceKey() {
    return {::std::string(kChassisServiceNamespace), ::std::string(kChassisServiceName), {}};
}
} // namespace rosa::hardware

namespace rosa::context::detail {
class ContextRuntime;
}

namespace rosa::hardware::detail {

class ChassisGatewayProxy final : public ::rosa::hardware::Chassis {
   public:
    explicit ChassisGatewayProxy(::std::shared_ptr<::rosa::context::detail::ContextRuntime> runtime,
                                 ::rosa::service::ServiceKey key, ::rosa::context::ServiceSelector selector);
    ~ChassisGatewayProxy() override;

    ChassisGatewayProxy(const ChassisGatewayProxy&) = delete;
    ChassisGatewayProxy& operator=(const ChassisGatewayProxy&) = delete;

    ::async::task<::tl::expected<::rosa::hardware::ChassisDeviceInfo, ::rosa::Failure<::rosa::TransportError>>>
    getDeviceInfo() override;

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::hardware::DriveError, ::rosa::TransportError>>> drive(
        ::rosa::hardware::ChassisVelocity velocity,
        ::tl::optional<::std::chrono::duration<int64_t, ::std::nano>> watchdogTimeout) override;

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>> stop() override;

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::hardware::FreeDriveError, ::rosa::TransportError>>>
    enterFreeDrive() override;

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::hardware::ParkError, ::rosa::TransportError>>> park()
        override;

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>> estop() override;

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::hardware::ResetEstopError, ::rosa::TransportError>>>
    resetEstop() override;

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::hardware::ResetOdometryError, ::rosa::TransportError>>>
    resetOdometry(::tl::optional<::rosa::geometry::Pose> newPose) override;

    ::rosa::StateView<::rosa::hardware::ChassisStatus, ::rosa::Issue<::rosa::TransportError>> observeStatus() override;

    ::rosa::StateView<::rosa::hardware::Odometry, ::rosa::Issue<::rosa::TransportError>> observeOdometry() override;

   public:
    struct Impl;

   private:
    ::std::unique_ptr<Impl> impl_;
};

} // namespace rosa::hardware::detail
