#pragma once

#include <chrono>
#include <memory>

#include "rosa/hardware/direct/Chassis.h"

namespace rosa::hardware::direct::detail {

struct ChassisProxyOptions {
    // How long a call waits for the chassis' answer; also the request's
    // deadline, past which the chassis does not act on it.
    std::chrono::milliseconds replyTimeout{2000};
};

// The client half of the iceoryx2 direct chassis binding. The description and
// status are read from the host's history-1 streams and odometry in place, so
// reading takes no place on the host. A method's request client is opened on
// its first call and kept: each proxy takes one place per method it calls
// (kResourceExhausted once the host's maxProxies are taken). One reply
// channel serves the calls, one at a time; a restarted host is reconnected
// to. Status views share one listening per proxy, which stops with the last
// view; getLatestOdometry keeps it for the proxy's lifetime.
class ChassisIceoryx2Proxy final : public Chassis {
   public:
    explicit ChassisIceoryx2Proxy(ChassisProxyOptions options = {});
    ~ChassisIceoryx2Proxy() override;

    ::tl::expected<ChassisDeviceInfo, FailureType> getDeviceInfo() override;
    DriveResult drive(const ChassisVelocity& velocity,
                      ::tl::optional<std::chrono::nanoseconds> watchdogTimeout = ::tl::nullopt) override;
    ::tl::expected<void, FailureType> stop() override;
    FreeDriveResult enterFreeDrive() override;
    ParkResult park() override;
    ::tl::expected<void, FailureType> estop() override;
    ResetEstopResult resetEstop() override;
    ResetOdometryResult resetOdometry(
        const ::tl::optional<::rosa::geometry::direct::Pose>& newPose = ::tl::nullopt) override;
    ::tl::expected<ChassisStatusView, FailureType> observeStatus() override;
    ::tl::expected<::rosa::direct::Reader<Odometry>, FailureType> observeOdometry() override;
    ::tl::expected<::rosa::direct::Lease<Odometry>, FailureType> getLatestOdometry() override;

   private:
    struct Impl;
    std::shared_ptr<Impl> impl_;
};

} // namespace rosa::hardware::direct::detail
