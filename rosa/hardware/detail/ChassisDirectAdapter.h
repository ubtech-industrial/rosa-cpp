#pragma once

// 把板内 direct 底盘（rosa::hardware::direct::Chassis）适配成跨板 RPC 契约
// rosa::hardware::Chassis，供生成的 ChassisGrpcServantInvoker 使用。
//
// 与 direct Chassis 共用同一业务状态：gRPC 服务端只认 domain 契约，
// 而 navigation-board 的驱动实现的是 direct 契约，两者之间的类型与错误映射集中在
// 本类。命令直接转发，模式、限速与看门狗仍由 ChassisDirectServant 的基类负责。

#include <async++.h>

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <thread>
#include <tl/expected.hpp>
#include <tl/optional.hpp>

#include "rosa/Subscription.h"
#include "rosa/detail/RemoteStateSource.h"
#include "rosa/hardware/Chassis.h"
#include "rosa/hardware/direct/Chassis.h"

namespace rosa::hardware::detail {

namespace conversion {
::rosa::hardware::ChassisDeviceInfo mapDeviceInfo(const ::rosa::hardware::direct::ChassisDeviceInfo& info);
::rosa::hardware::ChassisStatus mapStatus(const ::rosa::hardware::direct::ChassisStatus& status);
::rosa::hardware::Odometry mapOdometry(const ::rosa::hardware::direct::Odometry& odometry);
} // namespace conversion

class ChassisDirectAdapter final : public ::rosa::hardware::Chassis {
   public:
    explicit ChassisDirectAdapter(std::shared_ptr<::rosa::hardware::direct::Chassis> servant);
    ~ChassisDirectAdapter() override;

    ChassisDirectAdapter(const ChassisDirectAdapter&) = delete;
    ChassisDirectAdapter& operator=(const ChassisDirectAdapter&) = delete;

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

   private:
    using DirectStatusSnapshot =
        ::rosa::StateSnapshot<::rosa::hardware::direct::ChassisStatus, ::rosa::Issue<::rosa::TransportError>>;
    using StatusSnapshot =
        ::rosa::StateSnapshot<::rosa::hardware::ChassisStatus, ::rosa::Issue<::rosa::TransportError>>;
    using OdometrySnapshot = ::rosa::StateSnapshot<::rosa::hardware::Odometry, ::rosa::Issue<::rosa::TransportError>>;
    using StatusSource =
        ::rosa::detail::RemoteStateSource<::rosa::hardware::ChassisStatus, ::rosa::Issue<::rosa::TransportError>>;
    using OdometrySource =
        ::rosa::detail::RemoteStateSource<::rosa::hardware::Odometry, ::rosa::Issue<::rosa::TransportError>>;

    void publishStatus(const DirectStatusSnapshot& snapshot);
    void odometryLoop();
    void waitForOdometryRetry();

    std::shared_ptr<::rosa::hardware::direct::Chassis> servant_;
    StatusSource status_;
    OdometrySource odometry_;
    // The adapter continuously consumes the direct state/odometry for its
    // lifetime; retain their latest snapshots for late public subscribers.
    ::rosa::Subscription statusKeepAlive_;
    ::rosa::Subscription odometryKeepAlive_;
    // Keep the SHM feed alive until its subscription has been cancelled.
    ::rosa::hardware::direct::ChassisStatusView directStatusView_;
    // 声明在 source 之后，析构时先取消订阅。
    ::rosa::Subscription status_subscription_;

    std::mutex odometry_mutex_;
    std::condition_variable odometry_wake_;
    std::atomic<bool> stopping_{false};
    std::thread odometry_thread_;
};

} // namespace rosa::hardware::detail
