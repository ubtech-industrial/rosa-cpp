#pragma once

#include <chrono>
#include <memory>

#include "rosa/hardware/direct/Chassis.h"

namespace rosa::hardware::direct::detail {

struct ChassisProxyOptions {
    std::chrono::milliseconds replyTimeout{1000};
};

class ChassisIceoryx2Proxy final : public Chassis {
   public:
    explicit ChassisIceoryx2Proxy(ChassisProxyOptions options = {});
    ~ChassisIceoryx2Proxy() override;

    ::tl::expected<ChassisDescriptor, FailureType> queryDescriptor() const override;
    ChassisResult drive(const ::rosa::spatial::direct::Twist2& velocity,
                        ::tl::optional<std::chrono::nanoseconds> watchdogTimeout = ::tl::nullopt) override;
    ChassisResult stopControlled() override;
    ChassisResult setDriveMode(ChassisDriveMode mode) override;
    ChassisResult resetOdometry(const ::tl::optional<::rosa::spatial::direct::Pose2>& newPose = ::tl::nullopt) override;
    ::tl::expected<ChassisStatusView, FailureType> observeStatus() const override;
    ::tl::expected<::rosa::hardware::direct::Reader<Odometry>, FailureType> observeOdometry() const override;

   private:
    struct Impl;
    std::shared_ptr<Impl> impl_;
};

} // namespace rosa::hardware::direct::detail
