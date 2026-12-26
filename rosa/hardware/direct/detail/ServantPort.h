#pragma once

#include <stddef.h>
#include <stdint.h>

#include <chrono>
#include <gsl/span>
#include <memory>
#include <string_view>
#include <tl/expected.hpp>
#include <tl/optional.hpp>

#include "rosa/hardware/direct/CameraServant.h"
#include "rosa/hardware/direct/ChassisServant.h"
#include "rosa/hardware/direct/DirectChannel.h"
#include "rosa/hardware/direct/ImuServant.h"
#include "rosa/hardware/direct/JointServant.h"
#include "rosa/hardware/direct/Lidar2dServant.h"
#include "rosa/hardware/direct/detail/JointSelection.h"

// What a host attaches to a servant: the transport memory the driver writes
// into and the readers handed to users in the servant's own process.
namespace rosa::hardware::direct::detail {

class JointServantPort {
   public:
    using FailureType = ::rosa::ErrorInfo<::rosa::remote::TransportError>;
    virtual ~JointServantPort() = default;
    virtual ::tl::expected<::rosa::hardware::direct::Loan<JointStateGroup>, FailureType> loanStates() = 0;
    virtual ::tl::expected<void, FailureType> writeStates(::rosa::hardware::direct::Loan<JointStateGroup>&& states) = 0;
    virtual ::tl::expected<::rosa::hardware::direct::Reader<JointStates>, FailureType> openStates(
        std::shared_ptr<const JointSelection> selection) = 0;
};

// Streams are addressed by their index in the servant's description.
class CameraServantPort {
   public:
    using FailureType = ::rosa::ErrorInfo<::rosa::remote::TransportError>;
    virtual ~CameraServantPort() = default;
    virtual ::tl::expected<::rosa::hardware::direct::Loan<CameraFrame>, FailureType> loanFrame(size_t stream,
                                                                                               uint64_t bytes) = 0;
    virtual ::tl::optional<size_t> streamOf(const ::rosa::hardware::direct::Loan<CameraFrame>& frame) const = 0;
    virtual ::tl::expected<void, FailureType> writeFrame(::rosa::hardware::direct::Loan<CameraFrame>&& frame) = 0;
    virtual ::tl::expected<::rosa::hardware::direct::Reader<CameraFrame>, FailureType> openFrames(size_t stream) = 0;
    virtual ::tl::expected<void, FailureType> writeStatus(const CameraStatus& status) = 0;
    virtual ::tl::expected<void, FailureType> writeCalibration(
        const ::tl::optional<CameraCalibration>& calibration) = 0;
};

class ChassisServantPort {
   public:
    using FailureType = ::rosa::ErrorInfo<::rosa::remote::TransportError>;
    virtual ~ChassisServantPort() = default;
    virtual ::tl::expected<::rosa::hardware::direct::Loan<Odometry>, FailureType> loanOdometry() = 0;
    virtual ::tl::expected<void, FailureType> writeOdometry(::rosa::hardware::direct::Loan<Odometry>&& odometry) = 0;
    virtual ::tl::expected<::rosa::hardware::direct::Reader<Odometry>, FailureType> openOdometry() = 0;
    virtual ::tl::expected<void, FailureType> writeStatus(const ChassisStatus& status) = 0;
};

class Lidar2DServantPort {
   public:
    using FailureType = ::rosa::ErrorInfo<::rosa::remote::TransportError>;
    virtual ~Lidar2DServantPort() = default;
    virtual ::tl::expected<::rosa::hardware::direct::Loan<LaserScan>, FailureType> loanScan(uint32_t beams) = 0;
    virtual bool issued(const ::rosa::hardware::direct::Loan<LaserScan>& scan) const = 0;
    virtual ::tl::expected<void, FailureType> writeScan(::rosa::hardware::direct::Loan<LaserScan>&& scan) = 0;
    virtual ::tl::expected<::rosa::hardware::direct::Reader<LaserScan>, FailureType> openScans() = 0;
    virtual ::tl::expected<void, FailureType> writeStatus(const Lidar2DStatus& status) = 0;
};

class ImuServantPort {
   public:
    using FailureType = ::rosa::ErrorInfo<::rosa::remote::TransportError>;
    virtual ~ImuServantPort() = default;
    virtual ::tl::expected<::rosa::hardware::direct::Loan<ImuMeasurement>, FailureType> loanMeasurement() = 0;
    virtual ::tl::expected<void, FailureType> writeMeasurement(
        ::rosa::hardware::direct::Loan<ImuMeasurement>&& measurement) = 0;
    virtual ::tl::expected<::rosa::hardware::direct::Reader<ImuMeasurement>, FailureType> openMeasurements() = 0;
    virtual ::tl::expected<void, FailureType> writeStatus(const ImuStatus& status) = 0;
};

// The host's way into a servant. A servant has at most one port at a time.
class ServantAccess {
   public:
    static bool attached(const JointControlServant& servant) noexcept;
    static bool attach(JointControlServant& servant, std::shared_ptr<JointServantPort> port) noexcept;
    static void detach(JointControlServant& servant, const JointServantPort& port) noexcept;
    static ::tl::expected<void, JointControlError> applyTargets(
        JointControlServant& servant, gsl::span<const JointTarget> targets,
        ::tl::optional<std::chrono::nanoseconds> watchdogTimeout);
    static JointControlResult enable(JointControlServant& servant, gsl::span<const JointId> jointIds);
    static JointControlResult disable(JointControlServant& servant, gsl::span<const JointId> jointIds);
    static JointControlResult stopControlled(JointControlServant& servant, gsl::span<const JointId> jointIds);

    static bool attached(const CameraServant& servant) noexcept;
    static bool attach(CameraServant& servant, std::shared_ptr<CameraServantPort> port);
    static void detach(CameraServant& servant, const CameraServantPort& port) noexcept;
    static ::tl::expected<uint64_t, CameraError> upsertCameraLease(CameraServant& servant, uint64_t clientSessionId,
                                                                   uint64_t requestId,
                                                                   gsl::span<const std::string_view> streamIds,
                                                                   std::chrono::nanoseconds ttl);
    static void expireCameraLeases(CameraServant& servant) noexcept;

    static bool attached(const ChassisServant& servant) noexcept;
    static bool attach(ChassisServant& servant, std::shared_ptr<ChassisServantPort> port);
    static void detach(ChassisServant& servant, const ChassisServantPort& port) noexcept;

    static bool attached(const Lidar2DServant& servant) noexcept;
    static bool attach(Lidar2DServant& servant, std::shared_ptr<Lidar2DServantPort> port);
    static void detach(Lidar2DServant& servant, const Lidar2DServantPort& port) noexcept;

    static bool attached(const ImuServant& servant) noexcept;
    static bool attach(ImuServant& servant, std::shared_ptr<ImuServantPort> port);
    static void detach(ImuServant& servant, const ImuServantPort& port) noexcept;
};

} // namespace rosa::hardware::direct::detail
