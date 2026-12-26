#pragma once

#include <rosa/context/detail/ContextRuntime.h>
#include <rosa/context/detail/ServiceGateway.h>
#include <rosa/hardware/direct/Chassis.h>

#include <memory>
#include <mutex>
#include <utility>

namespace rosa::hardware::direct::detail {

class ChassisServiceGatewayProxy final : public Chassis {
   public:
    ChassisServiceGatewayProxy(::std::shared_ptr<::rosa::context::detail::ContextRuntime> runtime,
                               ::rosa::service::ServiceKey key, ::rosa::context::ServiceSelector selector)
        : runtime_(::std::move(runtime)), key_(::std::move(key)), selector_(::std::move(selector)) {
    }

    ::tl::expected<ChassisDescriptor, FailureType> queryDescriptor() const override {
        return invoke<::tl::expected<ChassisDescriptor, FailureType>>(
            [](const auto& service) { return service.queryDescriptor(); });
    }
    ChassisResult drive(const ::rosa::spatial::direct::Twist2& velocity,
                        ::tl::optional<::std::chrono::nanoseconds> timeout) override {
        return invoke<ChassisResult>([&](auto& service) { return service.drive(velocity, timeout); });
    }
    ChassisResult stopControlled() override {
        return invoke<ChassisResult>([](auto& service) { return service.stopControlled(); });
    }
    ChassisResult setDriveMode(ChassisDriveMode mode) override {
        return invoke<ChassisResult>([&](auto& service) { return service.setDriveMode(mode); });
    }
    ChassisResult resetOdometry(const ::tl::optional<::rosa::spatial::direct::Pose2>& pose) override {
        return invoke<ChassisResult>([&](auto& service) { return service.resetOdometry(pose); });
    }
    ::tl::expected<ChassisStatusView, FailureType> observeStatus() const override {
        return invoke<::tl::expected<ChassisStatusView, FailureType>>(
            [](const auto& service) { return service.observeStatus(); });
    }
    ::tl::expected<::rosa::hardware::direct::Reader<Odometry>, FailureType> observeOdometry() const override {
        return invoke<::tl::expected<::rosa::hardware::direct::Reader<Odometry>, FailureType>>(
            [](const auto& service) { return service.observeOdometry(); });
    }

   private:
    ::tl::expected<::std::shared_ptr<Chassis>, ::rosa::context::ServiceGatewayFailure> target() const;
    template <typename Result, typename Fn>
    Result invoke(Fn&& fn) const {
        auto service = target();
        if (!service)
            return ::tl::make_unexpected(
                ::rosa::context::makeEnvelopeFailure<typename Result::error_type>(service.error()));
        return fn(**service);
    }
    ::std::shared_ptr<::rosa::context::detail::ContextRuntime> runtime_;
    ::rosa::service::ServiceKey key_;
    ::rosa::context::ServiceSelector selector_;
    mutable ::std::mutex mutex_;
    mutable ::std::shared_ptr<Chassis> target_;
};

} // namespace rosa::hardware::direct::detail
