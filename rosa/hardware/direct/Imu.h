#pragma once

#include <chrono>
#include <memory>
#include <string>
#include <string_view>
#include <tl/expected.hpp>
#include <tl/optional.hpp>
#include <vector>

#include "rosa/ErrorHandling.h"
#include "rosa/StateView.h"
#include "rosa/direct/Lease.h"
#include "rosa/direct/Reader.h"
#include "rosa/direct/Values.h"
#include "rosa/geometry/direct/Geometry.h"
#include "rosa/hardware/direct/Common.h"

// On-board inertial measurement units with measurements kept in
// transport-owned memory end to end. Same vocabulary as rosa/hardware/Imu.h
// (the cross-board RPC contract), without depending on it: every call is
// synchronous, measurements arrive as leases the unit wrote in place, the
// low-rate values are copied and the status is a StateView.
namespace rosa::hardware::direct {

// Same names and values as in rosa/hardware/Imu.h; checked by the contract tests.
enum class ImuSensorState {
    kHealthy = 0,
    kCalibrating = 1,
    kFaulted = 2,
};
// Empty for a value that is not an enumerator.
inline constexpr std::string_view toString(ImuSensorState value) noexcept {
    switch (value) {
    case ImuSensorState::kHealthy:
        return "Healthy";
    case ImuSensorState::kCalibrating:
        return "Calibrating";
    case ImuSensorState::kFaulted:
        return "Faulted";
    }
    return {};
}

enum class ImuCalibrationError {
    kMotionDetected = 0,
    kDeviceBusy = 1,
    kHardwareFault = 2,
    kTimeout = 3,
};
inline constexpr std::string_view toString(ImuCalibrationError value) noexcept {
    switch (value) {
    case ImuCalibrationError::kMotionDetected:
        return "MotionDetected";
    case ImuCalibrationError::kDeviceBusy:
        return "DeviceBusy";
    case ImuCalibrationError::kHardwareFault:
        return "HardwareFault";
    case ImuCalibrationError::kTimeout:
        return "Timeout";
    }
    return {};
}

// One inertial sample in transport memory, as sensor_msgs/Imu and
// sensor_msgs/MagneticField (REP 103). Readers get it as `const
// ImuMeasurement` through a Lease; the unit fills it in place through a Loan.
// Covariances are row-major 3x3.
struct ImuMeasurement {
    SensorId sensorId{};
    FrameId frameId{};
    WallTimestamp timestamp{};
    // m/s², gravity included.
    ::rosa::geometry::direct::Vector3 linearAcceleration{};
    ::rosa::direct::InplaceOptional<::rosa::geometry::direct::Covariance3> linearAccelerationCovariance{};
    // rad/s.
    ::rosa::geometry::direct::Vector3 angularVelocity{};
    ::rosa::direct::InplaceOptional<::rosa::geometry::direct::Covariance3> angularVelocityCovariance{};
    // From on-board fusion, when the unit has it.
    ::rosa::direct::InplaceOptional<::rosa::geometry::direct::Quaternion> orientation{};
    ::rosa::direct::InplaceOptional<::rosa::geometry::direct::Covariance3> orientationCovariance{};
    // Tesla, when the unit has a magnetometer.
    ::rosa::direct::InplaceOptional<::rosa::geometry::direct::Vector3> magneticField{};
    ::rosa::direct::InplaceOptional<::rosa::geometry::direct::Covariance3> magneticFieldCovariance{};
    // Degrees Celsius.
    ::rosa::direct::InplaceOptional<double> temperature{};
    // Sensor id set, ids within capacity, optional flags of 0 or 1, every
    // number finite, and no orientation or magnetic field covariance without
    // its value.
    bool valid() const noexcept;
};

struct ImuDeviceInfo {
    std::string sensorId{};
    ::tl::optional<std::string> vendor{};
    ::tl::optional<std::string> model{};
    double nominalRateHz{};
    bool supportsOrientation{};
    bool supportsMagnetometer{};
    bool supportsTemperature{};
};

struct ImuSensorStatus {
    std::string sensorId{};
    WallTimestamp timestamp{};
    ImuSensorState state{};
};

// The longest zero-bias calibration a unit is asked for.
inline constexpr std::chrono::nanoseconds kMaxCalibrationDuration = std::chrono::hours(1);

using ImuFailure = Failure<TransportError>;
using CalibrateResult = ::tl::expected<void, Failure<ImuCalibrationError, TransportError>>;
// The status changes rarely and is copied: snapshot() is the latest value
// (stale with the reason while the unit is unreachable), observe() follows
// changes.
using ImuSensorStatusView = ::rosa::StateView<ImuSensorStatus, ::rosa::Issue<TransportError>>;

// Every IMU on the board. Thread-safe. Readers and leases stay valid after the
// service is destroyed.
//
// An empty or overlong sensor id fails with kInvalidArgument. A unit that is
// not there makes getDeviceInfo return nullopt and every other call fail with
// a transport error.
class ImuSensorService {
   protected:
    ImuSensorService() = default;

   public:
    using FailureType = ImuFailure;
    ImuSensorService(const ImuSensorService&) = delete;
    ImuSensorService& operator=(const ImuSensorService&) = delete;
    ImuSensorService(ImuSensorService&&) = delete;
    ImuSensorService& operator=(ImuSensorService&&) = delete;
    virtual ~ImuSensorService() = default;

    virtual ::tl::expected<std::vector<ImuDeviceInfo>, FailureType> listSensors() = 0;
    virtual ::tl::expected<std::vector<std::string>, FailureType> listSensorIds() = 0;
    virtual ::tl::expected<::tl::optional<ImuDeviceInfo>, FailureType> getDeviceInfo(std::string_view sensorId) = 0;
    // Every measurement from now on, in order, read in place.
    virtual ::tl::expected<::rosa::direct::Reader<ImuMeasurement>, FailureType> subscribeMeasurements(
        std::string_view sensorId) = 0;
    // The measurement the unit wrote last, read in place; an empty Lease when
    // it wrote none since it was served. A proxy learns of the first write
    // from the status, so a call right after it may still find none.
    virtual ::tl::expected<::rosa::direct::Lease<ImuMeasurement>, FailureType> getLatestMeasurement(
        std::string_view sensorId) = 0;
    // The snapshot is current from the first value the unit publishes.
    virtual ::tl::expected<ImuSensorStatusView, FailureType> observeStatus(std::string_view sensorId) = 0;
    // Returns once the calibration ended; the status is Calibrating meanwhile.
    // kInvalidArgument for a duration that is not positive or above
    // kMaxCalibrationDuration, kDeviceBusy while another calibration runs,
    // kHardwareFault while faulted.
    virtual CalibrateResult calibrateZeroBias(std::string_view sensorId, std::chrono::nanoseconds duration) = 0;
};

// One unit; the on-board counterpart of ::rosa::hardware::ImuSensor. It holds
// an ImuSensorService (a proxy, or a servant in the driver's process) and
// narrows it to one unit: no transport of its own. Thread-safe as far as the
// service is.
class ImuSensor final {
   public:
    using FailureType = ImuFailure;
    // service must not be null.
    ImuSensor(std::shared_ptr<ImuSensorService> service, std::string sensorId);
    ImuSensor(const ImuSensor&) = delete;
    ImuSensor& operator=(const ImuSensor&) = delete;
    ImuSensor(ImuSensor&&) = delete;
    ImuSensor& operator=(ImuSensor&&) = delete;
    ~ImuSensor();

    const std::string& sensorId() const noexcept;
    ::tl::expected<::rosa::direct::Reader<ImuMeasurement>, FailureType> measurements();
    // kNotFound when the unit is not there.
    ::tl::expected<ImuDeviceInfo, FailureType> getDeviceInfo();
    ::tl::expected<::rosa::direct::Lease<ImuMeasurement>, FailureType> getLatestMeasurement();
    ::tl::expected<ImuSensorStatusView, FailureType> observeStatus();
    CalibrateResult calibrateZeroBias(std::chrono::nanoseconds duration);

   private:
    const std::shared_ptr<ImuSensorService> service_;
    const std::string sensorId_;
};

} // namespace rosa::hardware::direct
