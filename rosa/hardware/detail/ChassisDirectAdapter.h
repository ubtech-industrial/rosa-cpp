#pragma once

#include <async++.h>

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <thread>
#include <tl/expected.hpp>
#include <tl/optional.hpp>

#include "rosa/EventEmitter.h"
#include "rosa/Subscription.h"
#include "rosa/hardware/Chassis.h"
#include "rosa/hardware/SensorTiming.h"
#include "rosa/hardware/detail/StatePublisher.h"
#include "rosa/hardware/direct/Chassis.h"

namespace rosa::hardware::detail {

namespace conversion {
::rosa::hardware::ChassisDescriptor mapDescriptor(const ::rosa::hardware::direct::ChassisDescriptor& info);
::rosa::hardware::ChassisStatus mapStatus(const ::rosa::hardware::direct::ChassisStatus& status);
::rosa::hardware::Odometry mapOdometry(const ::rosa::hardware::direct::Odometry& odometry);
} // namespace conversion

class ChassisDirectAdapter final : public ::rosa::hardware::Chassis {
   public:
    explicit ChassisDirectAdapter(std::shared_ptr<::rosa::hardware::direct::Chassis> servant);
    ~ChassisDirectAdapter() override;

    ChassisDirectAdapter(const ChassisDirectAdapter&) = delete;
    ChassisDirectAdapter& operator=(const ChassisDirectAdapter&) = delete;

    ::rosa::StateView<::rosa::hardware::ChassisStatus, ::rosa::remote::TransportError> status() const override;
    ::rosa::StateView<::rosa::hardware::Odometry, ::rosa::remote::TransportError> odometry() const override;

    ::async::task<
        ::tl::expected<::rosa::hardware::ChassisDescriptor, ::rosa::ErrorInfo<::rosa::remote::TransportError>>>
    queryDescriptor() const override;

    ::async::task<::tl::expected<
        void, ::rosa::ErrorInfo<::rosa::ErrorSet<::rosa::hardware::ChassisError, ::rosa::remote::TransportError>>>>
    drive(::rosa::spatial::Twist2 velocity, ::tl::optional<::std::chrono::nanoseconds> watchdogTimeout) override;

    ::async::task<::tl::expected<
        void, ::rosa::ErrorInfo<::rosa::ErrorSet<::rosa::hardware::ChassisError, ::rosa::remote::TransportError>>>>
    stopControlled() override;

    ::async::task<::tl::expected<
        void, ::rosa::ErrorInfo<::rosa::ErrorSet<::rosa::hardware::ChassisError, ::rosa::remote::TransportError>>>>
    setDriveMode(::rosa::hardware::ChassisDriveMode mode) override;

    ::async::task<::tl::expected<
        void, ::rosa::ErrorInfo<::rosa::ErrorSet<::rosa::hardware::ChassisError, ::rosa::remote::TransportError>>>>
    resetOdometry(::tl::optional<::rosa::spatial::Pose2> newPose) override;

    using TimedOdometry = ::rosa::hardware::TimedSensorSample<::rosa::hardware::Odometry>;
    ::rosa::EventStream<TimedOdometry, ::rosa::remote::TransportError> subscribeOdometryWithTiming() const {
        return timedOdometry_.stream();
    }

   private:
    using DirectStatusSnapshot =
        ::rosa::StateSnapshot<::rosa::hardware::direct::ChassisStatus, ::rosa::remote::TransportError>;
    using StatusSnapshot = ::rosa::StateSnapshot<::rosa::hardware::ChassisStatus, ::rosa::remote::TransportError>;
    using OdometrySnapshot = ::rosa::StateSnapshot<::rosa::hardware::Odometry, ::rosa::remote::TransportError>;
    using StatusSource =
        ::rosa::hardware::detail::StatePublisher<::rosa::hardware::ChassisStatus, ::rosa::remote::TransportError>;
    using OdometrySource =
        ::rosa::hardware::detail::StatePublisher<::rosa::hardware::Odometry, ::rosa::remote::TransportError>;

    void publishStatus(const DirectStatusSnapshot& snapshot);
    void odometryLoop();
    void waitForOdometryRetry();

    std::shared_ptr<::rosa::hardware::direct::Chassis> servant_;
    StatusSource status_;
    OdometrySource odometry_;
    ::rosa::EventEmitter<TimedOdometry, ::rosa::remote::TransportError> timedOdometry_;
    ::rosa::hardware::direct::ChassisStatusView directStatusView_;
    ::rosa::Subscription status_subscription_;

    std::mutex odometry_mutex_;
    std::condition_variable odometry_wake_;
    std::atomic<bool> stopping_{false};
    std::thread odometry_thread_;
};

} // namespace rosa::hardware::detail
