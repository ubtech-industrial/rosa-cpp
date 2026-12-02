#pragma once

#include <rosa/context/detail/ContextRuntime.h>
#include <rosa/context/detail/ServiceGateway.h>
#include <rosa/hardware/direct/Chassis.h>

#include <memory>
#include <mutex>
#include <utility>

namespace rosa::hardware::direct::detail {

// One selected provider is retained for stateful operations and capabilities.
class ChassisServiceGatewayProxy final : public Chassis {
   public:
    ChassisServiceGatewayProxy(::std::shared_ptr<::rosa::context::detail::ContextRuntime> runtime,
                               ::rosa::service::ServiceKey key, ::rosa::context::ServiceSelector selector)
        : runtime_(::std::move(runtime)), key_(::std::move(key)), selector_(::std::move(selector)) {
    }

    ::tl::expected<ChassisDeviceInfo, FailureType> getDeviceInfo() override {
        return invoke<::tl::expected<ChassisDeviceInfo, FailureType>>(
            [](auto& service) { return service.getDeviceInfo(); });
    }
    DriveResult drive(const ChassisVelocity& velocity, ::tl::optional<::std::chrono::nanoseconds> timeout) override {
        return invoke<DriveResult>([&](auto& service) { return service.drive(velocity, timeout); });
    }
    ::tl::expected<void, FailureType> stop() override {
        return invoke<::tl::expected<void, FailureType>>([](auto& service) { return service.stop(); });
    }
    FreeDriveResult enterFreeDrive() override {
        return invoke<FreeDriveResult>([](auto& service) { return service.enterFreeDrive(); });
    }
    ParkResult park() override {
        return invoke<ParkResult>([](auto& service) { return service.park(); });
    }
    ::tl::expected<void, FailureType> estop() override {
        return invoke<::tl::expected<void, FailureType>>([](auto& service) { return service.estop(); });
    }
    ResetEstopResult resetEstop() override {
        return invoke<ResetEstopResult>([](auto& service) { return service.resetEstop(); });
    }
    ResetOdometryResult resetOdometry(const ::tl::optional<::rosa::geometry::direct::Pose>& pose) override {
        return invoke<ResetOdometryResult>([&](auto& service) { return service.resetOdometry(pose); });
    }
    ::tl::expected<ChassisStatusView, FailureType> observeStatus() override {
        return invoke<::tl::expected<ChassisStatusView, FailureType>>(
            [](auto& service) { return service.observeStatus(); });
    }
    ::tl::expected<::rosa::direct::Reader<Odometry>, FailureType> observeOdometry() override {
        return invoke<::tl::expected<::rosa::direct::Reader<Odometry>, FailureType>>(
            [](auto& service) { return service.observeOdometry(); });
    }
    ::tl::expected<::rosa::direct::Lease<Odometry>, FailureType> getLatestOdometry() override {
        return invoke<::tl::expected<::rosa::direct::Lease<Odometry>, FailureType>>(
            [](auto& service) { return service.getLatestOdometry(); });
    }

   private:
    ::tl::expected<::std::shared_ptr<Chassis>, ::rosa::context::ServiceGatewayFailure> target();
    template <typename Result, typename Fn>
    Result invoke(Fn&& fn) {
        auto service = target();
        if (!service)
            return ::tl::make_unexpected(
                ::rosa::context::makeEnvelopeFailure<typename Result::error_type>(service.error()));
        return fn(**service);
    }
    ::std::shared_ptr<::rosa::context::detail::ContextRuntime> runtime_;
    ::rosa::service::ServiceKey key_;
    ::rosa::context::ServiceSelector selector_;
    ::std::mutex mutex_;
    ::std::shared_ptr<Chassis> target_;
};
} // namespace rosa::hardware::direct::detail
