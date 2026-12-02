// ts2x-generated: DO NOT EDIT.
#pragma once

#include <async++.h>
#include <rosa/ErrorHandling.h>
#include <rosa/EventStream.h>
#include <rosa/StateView.h>
#include <stdint.h>

#include <chrono>
#include <string>
#include <string_view>
#include <tl/expected.hpp>
#include <tl/optional.hpp>
#include <vector>

#include "rosa/geometry/GeometryTypes.h"

namespace rosa::hardware {

struct ImuMeasurement;
struct ImuDeviceInfo;
struct ImuSensorStatus;
enum class ImuCalibrationError;
/**
 * One physical Inertial Measurement Unit (IMU).
 *
 * @par Remarks
 * A pure passive sensing unit measuring linear acceleration (m/s²) and angular velocity (rad/s),
 * with optional on-board attitude fusion (quaternion) and magnetic field estimation.
 * Follows ROS 2 `sensor_msgs/Imu` and REP 103 (right-handed frame: X forward, Y left, Z up).
 */
class ImuSensor {
   protected:
    ImuSensor() = default;

   public:
    ImuSensor(const ImuSensor&) = delete;
    ImuSensor& operator=(const ImuSensor&) = delete;
    ImuSensor(ImuSensor&&) = delete;
    ImuSensor& operator=(ImuSensor&&) = delete;
    virtual ~ImuSensor() = default;

    /**
     * Stable logical identifier configured for the IMU, e.g. `imu_center`.
     */
    virtual const ::std::string& sensorId() const = 0;
    /**
     * Continuous high-frequency stream of inertial measurements.
     *
     * @par Remarks
     * Emitted continuously at the sensor's native sampling rate (typically 100 Hz - 1 kHz).
     * Intended for high-bandwidth consumers such as EKF state estimators and SLAM pipelines.
     */
    virtual ::rosa::EventStream<ImuMeasurement, ::rosa::Issue<::rosa::TransportError>> measurements() const = 0;

    /**
     * Gets hardware metadata, nominal sampling rates, and available modalities.
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     */
    virtual ::async::task<::tl::expected<ImuDeviceInfo, ::rosa::Failure<::rosa::TransportError>>> getDeviceInfo() = 0;
    /**
     * Gets the most recent inertial measurement sample, if available.
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @return The latest sample, or `none` if no sample has arrived yet.
     */
    virtual ::async::task<::tl::expected<::tl::optional<ImuMeasurement>, ::rosa::Failure<::rosa::TransportError>>>
    getLatestMeasurement() = 0;
    /**
     * Observes device health, calibration state, and hardware status.
     */
    virtual ::rosa::StateView<ImuSensorStatus, ::rosa::Issue<::rosa::TransportError>> observeStatus() = 0;
    /**
     * Performs an on-board zero-bias calibration on gyroscopes and accelerometers.
     *
     * @par Remarks
     * The robot platform must remain strictly stationary throughout the calibration window.
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param duration Accumulation duration for zero-motion sampling.
     * @throws @ref ImuCalibrationError::MotionDetected Disturbance or motion detected during calibration.
     * @throws @ref ImuCalibrationError::DeviceBusy Sensor is busy or calibration in progress.
     * @throws @ref ImuCalibrationError::HardwareFault Calibration routine failed.
     * @throws @ref ImuCalibrationError::Timeout Calibration operation timed out.
     */
    virtual ::async::task<::tl::expected<void, ::rosa::Failure<ImuCalibrationError, ::rosa::TransportError>>>
    calibrateZeroBias(::std::chrono::duration<int64_t, ::std::nano> duration) = 0;
};

/**
 * Inertial measurement sample, following ROS 2 `sensor_msgs/Imu` and `sensor_msgs/MagneticField`.
 */
struct ImuMeasurement {
    /**
     * Identifier of the producing IMU sensor.
     */
    ::std::string sensorId{};
    /**
     * Coordinate frame ID of the IMU center (REP 103).
     */
    ::std::string frameId{};
    /**
     * Acquisition timestamp of this measurement.
     */
    ::std::chrono::time_point<::std::chrono::system_clock, ::std::chrono::nanoseconds> timestamp{};
    /**
     * Linear acceleration in m/s² (includes gravity component).
     */
    ::rosa::geometry::Vector3 linearAcceleration{};
    /**
     * 3x3 covariance matrix (row-major order, 9 elements) for linear acceleration.
     */
    ::tl::optional<::std::vector<double>> linearAccelerationCovariance{};
    /**
     * Angular velocity around sensor axes in rad/s.
     */
    ::rosa::geometry::Vector3 angularVelocity{};
    /**
     * 3x3 covariance matrix (row-major order, 9 elements) for angular velocity.
     */
    ::tl::optional<::std::vector<double>> angularVelocityCovariance{};
    /**
     * Fused absolute orientation quaternion, if supported by on-board AHRS/EKF.
     */
    ::tl::optional<::rosa::geometry::Quaternion> orientation{};
    /**
     * 3x3 covariance matrix (row-major order, 9 elements) for orientation.
     */
    ::tl::optional<::std::vector<double>> orientationCovariance{};
    /**
     * Ambient magnetic field vector in Tesla, if magnetometer is present.
     */
    ::tl::optional<::rosa::geometry::Vector3> magneticField{};
    /**
     * 3x3 covariance matrix (row-major order, 9 elements) for magnetic field.
     */
    ::tl::optional<::std::vector<double>> magneticFieldCovariance{};
    /**
     * Internal sensor die temperature in degrees Celsius, if available.
     */
    ::tl::optional<double> temperature{};
};

/**
 * Static hardware specifications of an IMU.
 */
struct ImuDeviceInfo {
    /**
     * Logical identifier of the sensor.
     */
    ::std::string sensorId{};
    /**
     * Device manufacturer name, if available.
     */
    ::tl::optional<::std::string> vendor{};
    /**
     * Device model, if available.
     */
    ::tl::optional<::std::string> model{};
    /**
     * Output sampling frequency in Hertz under normal operation.
     */
    double nominalRateHz{};
    /**
     * Whether on-board attitude fusion (quaternion) is supported.
     */
    bool supportsOrientation{};
    /**
     * Whether a 3-axis magnetometer is integrated.
     */
    bool supportsMagnetometer{};
    /**
     * Whether internal temperature sensing is available.
     */
    bool supportsTemperature{};
};

/**
 * Operating state of an IMU sensor.
 */
enum class ImuSensorState {
    kHealthy = 0,
    kCalibrating = 1,
    kFaulted = 2,
};

inline constexpr ::std::string_view toString(ImuSensorState value) noexcept {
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

/**
 * Operational health and calibration status of an IMU.
 */
struct ImuSensorStatus {
    /**
     * Identifier of the sensor.
     */
    ::std::string sensorId{};
    /**
     * Timestamp of status sampling.
     */
    ::std::chrono::time_point<::std::chrono::system_clock, ::std::chrono::nanoseconds> timestamp{};
    /**
     * Current state of the IMU.
     */
    ImuSensorState state{};
};

/**
 * Errors of performing zero-bias calibration.
 */
enum class ImuCalibrationError {
    kMotionDetected = 0,
    kDeviceBusy = 1,
    kHardwareFault = 2,
    kTimeout = 3,
};

inline constexpr ::std::string_view toString(ImuCalibrationError value) noexcept {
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

/**
 * Remote access to all IMU sensors on the robot.
 */
class ImuSensorService {
   protected:
    ImuSensorService() = default;

   public:
    ImuSensorService(const ImuSensorService&) = delete;
    ImuSensorService& operator=(const ImuSensorService&) = delete;
    ImuSensorService(ImuSensorService&&) = delete;
    ImuSensorService& operator=(ImuSensorService&&) = delete;
    virtual ~ImuSensorService() = default;

    /**
     * Lists specifications of all registered IMUs.
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     */
    virtual ::async::task<::tl::expected<::std::vector<ImuDeviceInfo>, ::rosa::Failure<::rosa::TransportError>>>
    listSensors() = 0;
    /**
     * Lists logical identifiers of all registered IMUs.
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     */
    virtual ::async::task<::tl::expected<::std::vector<::std::string>, ::rosa::Failure<::rosa::TransportError>>>
    listSensorIds() = 0;
    /**
     * Gets specifications of a specific IMU.
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     */
    virtual ::async::task<::tl::expected<::tl::optional<ImuDeviceInfo>, ::rosa::Failure<::rosa::TransportError>>>
    getDeviceInfo(::std::string sensorId) = 0;
    /**
     * Subscribes to the continuous high-frequency measurement stream of an IMU.
     */
    virtual ::rosa::EventStream<ImuMeasurement, ::rosa::Issue<::rosa::TransportError>> subscribeMeasurements(
        ::std::string sensorId) = 0;
    /**
     * Gets latest sample snapshot; see @ref ImuSensor::getLatestMeasurement.
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     */
    virtual ::async::task<::tl::expected<::tl::optional<ImuMeasurement>, ::rosa::Failure<::rosa::TransportError>>>
    getLatestMeasurement(::std::string sensorId) = 0;
    /**
     * Observes health and calibration status; see @ref ImuSensor::observeStatus.
     */
    virtual ::rosa::StateView<ImuSensorStatus, ::rosa::Issue<::rosa::TransportError>> observeStatus(
        ::std::string sensorId) = 0;
    /**
     * Runs zero-bias calibration; see @ref ImuSensor::calibrateZeroBias.
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     */
    virtual ::async::task<::tl::expected<void, ::rosa::Failure<ImuCalibrationError, ::rosa::TransportError>>>
    calibrateZeroBias(::std::string sensorId, ::std::chrono::duration<int64_t, ::std::nano> duration) = 0;
};

} // namespace rosa::hardware
