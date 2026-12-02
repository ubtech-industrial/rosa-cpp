#pragma once

#include <stdint.h>

#include <chrono>
#include <memory>
#include <tl/expected.hpp>
#include <tl/optional.hpp>

#include "rosa/direct/Loan.h"
#include "rosa/hardware/direct/Chassis.h"

namespace rosa::hardware::direct {

namespace detail {
class ChassisServantPort;
class ServantAccess;
} // namespace detail

// The device half of Chassis, independent of the transport. The base keeps
// the mode, checks every call against it and the device's limits, runs the
// drive watchdog and publishes the status; a driver derives from it, acts on
// the base in the apply hooks, reports motion, faults and a pressed
// emergency button, and writes odometry in place through
// loanOdometry/writeOdometry. Users in the driver's process call it as a
// Chassis; a host (for example detail::ChassisIceoryx2Host) serves the same
// odometry and status to other processes. Odometry is never copied; the
// status is.
//
// Own it by a std::shared_ptr: the watchdog stops the base from its own
// thread only while the servant is alive, and drive fails with
// kFailedPrecondition otherwise. Everything but odometry works without a
// host: observeOdometry, getLatestOdometry, loanOdometry and writeOdometry
// fail with kUnavailable until a host is started on it.
class ChassisServant : public Chassis, public std::enable_shared_from_this<ChassisServant> {
   public:
    struct Description {
        ChassisDeviceInfo info;
        ChassisMode initialMode{ChassisMode::kParked};
        // The watchdog of a drive given none.
        std::chrono::nanoseconds defaultWatchdogTimeout{std::chrono::milliseconds(500)};
    };

    ~ChassisServant() override;

    const Description& description() const noexcept;

    ::tl::expected<ChassisDeviceInfo, FailureType> getDeviceInfo() final;
    DriveResult drive(const ChassisVelocity& velocity,
                      ::tl::optional<std::chrono::nanoseconds> watchdogTimeout = ::tl::nullopt) final;
    ::tl::expected<void, FailureType> stop() final;
    FreeDriveResult enterFreeDrive() final;
    ParkResult park() final;
    ::tl::expected<void, FailureType> estop() final;
    ResetEstopResult resetEstop() final;
    ResetOdometryResult resetOdometry(
        const ::tl::optional<::rosa::geometry::direct::Pose>& newPose = ::tl::nullopt) final;
    ::tl::expected<ChassisStatusView, FailureType> observeStatus() final;
    ::tl::expected<::rosa::direct::Reader<Odometry>, FailureType> observeOdometry() final;
    ::tl::expected<::rosa::direct::Lease<Odometry>, FailureType> getLatestOdometry() final;

   protected:
    explicit ChassisServant(Description description);

    // An estimate in transport memory; fill it in place and write it.
    ::tl::expected<::rosa::direct::Loan<Odometry>, FailureType> loanOdometry();
    // Stamps the timestamp when unset. kInvalidArgument unless the estimate
    // is valid().
    ::tl::expected<void, FailureType> writeOdometry(::rosa::direct::Loan<Odometry>&& odometry);
    // What the device reports by itself; the status changes only when a value does.
    ::tl::expected<void, FailureType> writeMotion(bool moving);
    // drive and enterFreeDrive fail with kFaulted while a fault is present.
    ::tl::expected<void, FailureType> writeFault(bool fault);
    // The physical emergency button was pressed: the base is EStopped until
    // resetEstop succeeds.
    ::tl::expected<void, FailureType> writeEstop();

    // The apply hooks act on input the base has checked against the mode and
    // the limits: in the caller's thread for a local call, in the host's
    // request thread for a remote one, in the watchdog's thread for its
    // stop, never two at once. Keep them short: an estop waits for the hook
    // that runs. They may call the write methods above, but not this
    // servant's Chassis methods. Status changes are published after the call
    // releases its locks, in the order they happened, so observe callbacks
    // of local views may call the servant.
    //
    // A velocity within the limits, with the watchdog in effect; the base
    // stops by applyStop when no drive follows within it.
    virtual ::tl::expected<void, DriveError> applyDrive(const ChassisVelocity& velocity,
                                                        std::chrono::nanoseconds watchdogTimeout) = 0;
    // Decelerate to zero and hold with the drives active.
    virtual void applyStop() = 0;
    virtual ::tl::expected<void, FreeDriveError> applyEnterFreeDrive() = 0;
    // The base is not moving and not emergency stopped.
    virtual ::tl::expected<void, ParkError> applyPark() = 0;
    virtual void applyEstop() = 0;
    virtual ::tl::expected<void, ResetEstopError> applyResetEstop() = 0;
    // A finite pose with a non-zero orientation, or nullopt for the origin.
    virtual ::tl::expected<void, ResetOdometryError> applyResetOdometry(
        const ::tl::optional<::rosa::geometry::direct::Pose>& newPose) = 0;

   private:
    friend class detail::ServantAccess;
    // The watchdog's stop, from its thread, unless the arming was superseded.
    void expire(uint64_t generation);
    struct State;
    std::unique_ptr<State> state_;
};

} // namespace rosa::hardware::direct
