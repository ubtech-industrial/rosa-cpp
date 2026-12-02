#pragma once

#include <stddef.h>
#include <stdint.h>

#include <memory>
#include <tl/expected.hpp>
#include <tl/optional.hpp>

#include "rosa/direct/Loan.h"
#include "rosa/direct/Reader.h"
#include "rosa/hardware/direct/CameraServant.h"
#include "rosa/hardware/direct/ChassisServant.h"
#include "rosa/hardware/direct/ImuServant.h"
#include "rosa/hardware/direct/JointServant.h"
#include "rosa/hardware/direct/Lidar2dServant.h"
#include "rosa/hardware/direct/detail/JointSelection.h"

// What a host attaches to a servant: the transport memory the driver writes
// into and the readers handed to users in the servant's own process.
namespace rosa::hardware::direct::detail {

class JointServantPort {
   public:
    using FailureType = Failure<TransportError>;
    virtual ~JointServantPort() = default;
    virtual ::tl::expected<::rosa::direct::Loan<JointStateGroup>, FailureType> loanStates() = 0;
    // kInvalidArgument for a loan this port did not issue.
    virtual ::tl::expected<void, FailureType> writeStates(::rosa::direct::Loan<JointStateGroup>&& states) = 0;
    virtual ::tl::expected<::rosa::direct::Reader<JointStates>, FailureType> openStates(
        std::shared_ptr<const JointSelection> selection) = 0;
    // Copies a validated, stamped group into transport memory for remote readers.
    virtual ::tl::expected<void, FailureType> writeStatuses(const JointStatusGroup& group) = 0;
};

// Streams are addressed by their index in the servant's description.
class CameraServantPort {
   public:
    using FailureType = Failure<TransportError>;
    virtual ~CameraServantPort() = default;
    virtual ::tl::expected<::rosa::direct::Loan<CameraFrame>, FailureType> loanFrame(size_t stream, uint64_t bytes) = 0;
    // The stream of a loan this port issued; nullopt for any other.
    virtual ::tl::optional<size_t> streamOf(const ::rosa::direct::Loan<CameraFrame>& frame) const = 0;
    // kInvalidArgument for a loan this port did not issue.
    virtual ::tl::expected<void, FailureType> writeFrame(::rosa::direct::Loan<CameraFrame>&& frame) = 0;
    virtual ::tl::expected<::rosa::direct::Reader<CameraFrame>, FailureType> openFrames(size_t stream) = 0;
    // Copy checked values into transport memory for remote readers.
    virtual ::tl::expected<void, FailureType> writeStatus(const CameraStatus& status) = 0;
    virtual ::tl::expected<void, FailureType> writeStreamSettings(size_t stream, const StreamSettings& settings) = 0;
    virtual ::tl::expected<void, FailureType> writeCalibration(size_t stream, const CameraCalibration& calibration) = 0;
};

class ChassisServantPort {
   public:
    using FailureType = Failure<TransportError>;
    virtual ~ChassisServantPort() = default;
    virtual ::tl::expected<::rosa::direct::Loan<Odometry>, FailureType> loanOdometry() = 0;
    // kInvalidArgument for a loan this port did not issue.
    virtual ::tl::expected<void, FailureType> writeOdometry(::rosa::direct::Loan<Odometry>&& odometry) = 0;
    virtual ::tl::expected<::rosa::direct::Reader<Odometry>, FailureType> openOdometry() = 0;
    // Copies a status into transport memory for remote readers.
    virtual ::tl::expected<void, FailureType> writeStatus(const ChassisStatus& status, bool odometryWritten) = 0;
};

class Lidar2DServantPort {
   public:
    using FailureType = Failure<TransportError>;
    virtual ~Lidar2DServantPort() = default;
    // beams ranges, and as many intensities when the scanner measures them.
    virtual ::tl::expected<::rosa::direct::Loan<LaserScan>, FailureType> loanScan(uint32_t beams) = 0;
    virtual bool issued(const ::rosa::direct::Loan<LaserScan>& scan) const = 0;
    // kInvalidArgument for a loan this port did not issue.
    virtual ::tl::expected<void, FailureType> writeScan(::rosa::direct::Loan<LaserScan>&& scan) = 0;
    virtual ::tl::expected<::rosa::direct::Reader<LaserScan>, FailureType> openScans() = 0;
    virtual ::tl::expected<void, FailureType> writeStatus(const Lidar2DStatus& status, bool scansWritten) = 0;
};

class ImuServantPort {
   public:
    using FailureType = Failure<TransportError>;
    virtual ~ImuServantPort() = default;
    virtual ::tl::expected<::rosa::direct::Loan<ImuMeasurement>, FailureType> loanMeasurement() = 0;
    // kInvalidArgument for a loan this port did not issue.
    virtual ::tl::expected<void, FailureType> writeMeasurement(::rosa::direct::Loan<ImuMeasurement>&& measurement) = 0;
    virtual ::tl::expected<::rosa::direct::Reader<ImuMeasurement>, FailureType> openMeasurements() = 0;
    virtual ::tl::expected<void, FailureType> writeStatus(const ImuSensorStatus& status, bool measurementsWritten) = 0;
};

// The host's way into a servant. A servant has at most one port at a time.
class ServantAccess {
   public:
    // Whether a port is attached; checked before a host opens anything.
    static bool attached(const JointControlServant& servant) noexcept;
    // False when another port is attached.
    static bool attach(JointControlServant& servant, std::shared_ptr<JointServantPort> port) noexcept;
    // Only detaches this port; loans it issued then fail to write.
    static void detach(JointControlServant& servant, const JointServantPort& port) noexcept;
    // Runs applyTargets serialized with the servant's own setTargets.
    static ::tl::expected<void, SetJointTargetError> apply(JointControlServant& servant,
                                                           gsl::span<const JointTarget> targets);
    // Expand an empty list to every joint, check the ids, then run
    // applyEnable/applyDisable under the same lock as applyTargets.
    static EnableResult enable(JointControlServant& servant, gsl::span<const JointId> jointIds);
    static ::tl::expected<void, Failure<TransportError>> disable(JointControlServant& servant,
                                                                 gsl::span<const JointId> jointIds);

    static bool attached(const CameraServant& servant) noexcept;
    // Also writes the current status, settings and calibrations through the port.
    static bool attach(CameraServant& servant, std::shared_ptr<CameraServantPort> port);
    static void detach(CameraServant& servant, const CameraServantPort& port) noexcept;

    // Each also writes the current status through the port; samples written
    // before are not this port's, so the status says none were written.
    static bool attached(const ChassisServant& servant) noexcept;
    static bool attach(ChassisServant& servant, std::shared_ptr<ChassisServantPort> port);
    static void detach(ChassisServant& servant, const ChassisServantPort& port) noexcept;
    static bool attached(const Lidar2DSensorServant& servant) noexcept;
    static bool attach(Lidar2DSensorServant& servant, std::shared_ptr<Lidar2DServantPort> port);
    static void detach(Lidar2DSensorServant& servant, const Lidar2DServantPort& port) noexcept;
    static bool attached(const ImuSensorServant& servant) noexcept;
    static bool attach(ImuSensorServant& servant, std::shared_ptr<ImuServantPort> port);
    static void detach(ImuSensorServant& servant, const ImuServantPort& port) noexcept;
    // calibrateZeroBias in two steps, so a host can answer a request that
    // finds the unit busy while a calibration runs on another thread: begin
    // checks and enters Calibrating, run calls the hook and leaves it. run
    // follows a successful begin exactly once.
    static CalibrateResult beginCalibration(ImuSensorServant& servant, std::chrono::nanoseconds duration);
    static CalibrateResult runCalibration(ImuSensorServant& servant, std::chrono::nanoseconds duration);
};

} // namespace rosa::hardware::direct::detail
