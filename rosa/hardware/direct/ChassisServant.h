#pragma once

#include <chrono>
#include <memory>
#include <tl/expected.hpp>
#include <tl/optional.hpp>

#include "rosa/hardware/direct/Chassis.h"
#include "rosa/hardware/direct/DirectChannel.h"

namespace rosa::hardware::direct {

namespace detail {
class ChassisServantPort;
class ServantAccess;
} // namespace detail

// The device half of direct::Chassis, independent of the transport. Enforces
// drive mode, kinematic/speed limits, safety-stop precedence, and command
// watchdog supervision before calling the driver's apply hooks.
class ChassisServant : public Chassis {
   public:
    struct Description {
        ChassisDescriptor descriptor;
        ChassisDriveMode initialDriveMode{ChassisDriveMode::kPowered};
    };

    ~ChassisServant() override;

    const Description& description() const noexcept;

    ::tl::expected<ChassisDescriptor, FailureType> queryDescriptor() const final;
    ChassisResult drive(const ::rosa::spatial::direct::Twist2& velocity,
                        ::tl::optional<std::chrono::nanoseconds> watchdogTimeout = ::tl::nullopt) final;
    ChassisResult stopControlled() final;
    ChassisResult setDriveMode(ChassisDriveMode mode) final;
    ChassisResult resetOdometry(const ::tl::optional<::rosa::spatial::direct::Pose2>& newPose = ::tl::nullopt) final;
    ::tl::expected<ChassisStatusView, FailureType> observeStatus() const final;
    ::tl::expected<::rosa::hardware::direct::Reader<Odometry>, FailureType> observeOdometry() const final;

   protected:
    explicit ChassisServant(Description description);

    // An odometry sample in transport memory.
    ::tl::expected<::rosa::hardware::direct::Loan<Odometry>, FailureType> loanOdometry();
    // Fills frameId/childFrameId from descriptor when empty and sampledAt if 0.
    ::tl::expected<void, FailureType> writeOdometry(::rosa::hardware::direct::Loan<Odometry>&& odometry);
    // Live feedback from the base controller.
    ::tl::expected<void, FailureType> writeMoving(bool moving);
    ::tl::expected<void, FailureType> writeSafetyStop(bool active);
    ::tl::expected<void, FailureType> writeFault(bool active);
    // For hardware that reports physical mode changes externally.
    ::tl::expected<void, FailureType> writeDriveMode(ChassisDriveMode mode);

    // Apply hooks: called serialized under applyMutex after all contract checks pass.
    virtual ::tl::expected<void, ChassisError> applyDrive(const ::rosa::spatial::direct::Twist2& velocity) = 0;
    // Only inside applyDrive: empty if a safety stop interrupted this command,
    // even when the stop has already been cleared. Keeps the virtual ABI unchanged.
    ::tl::optional<std::chrono::nanoseconds> currentDriveTimeout() const;
    virtual ::tl::expected<void, ChassisError> applyStopControlled() = 0;
    virtual ::tl::expected<void, ChassisError> applyDriveMode(ChassisDriveMode mode) = 0;
    virtual ::tl::expected<void, ChassisError> applyResetOdometry(
        const ::tl::optional<::rosa::spatial::direct::Pose2>& newPose) = 0;

   private:
    friend class detail::ServantAccess;
    struct State;
    std::unique_ptr<State> state_;
};

} // namespace rosa::hardware::direct
