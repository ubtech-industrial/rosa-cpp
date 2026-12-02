// ts2x-generated: DO NOT EDIT.
#pragma once

#include <async++.h>
#include <rosa/ErrorHandling.h>
#include <rosa/EventStream.h>
#include <rosa/StateView.h>

#include <chrono>
#include <string>
#include <string_view>
#include <tl/expected.hpp>
#include <tl/optional.hpp>
#include <vector>

namespace rosa::hardware {

struct LaserScan;
struct Lidar2DDeviceInfo;
enum class ScanControlError;
enum class ScanFrequencyError;
struct Lidar2DStatus;
/**
 * One physical 2D planar laser range-finder (laser scanner).
 *
 * @par Remarks
 * Produces periodic planar scans conforming to ROS 2 `sensor_msgs/LaserScan` and REP 103.
 * The scanner features a motorized rotating mirror or head; scanning operations control
 * the motor and laser emission.
 */
class Lidar2DSensor {
   protected:
    Lidar2DSensor() = default;

   public:
    Lidar2DSensor(const Lidar2DSensor&) = delete;
    Lidar2DSensor& operator=(const Lidar2DSensor&) = delete;
    Lidar2DSensor(Lidar2DSensor&&) = delete;
    Lidar2DSensor& operator=(Lidar2DSensor&&) = delete;
    virtual ~Lidar2DSensor() = default;

    /**
     * Stable logical identifier configured by the robot platform, e.g. `laser_front`.
     */
    virtual const ::std::string& sensorId() const = 0;
    /**
     * Continuous event stream emitting complete 2D laser scans upon every rotation cycle.
     *
     * @par Remarks
     * Emits scan packets whenever the scanner is actively spinning and measuring.
     */
    virtual ::rosa::EventStream<LaserScan, ::rosa::Issue<::rosa::TransportError>> scans() const = 0;

    /**
     * Gets static hardware metadata and capability parameters.
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @return Device specifications, scanning frequency range, and angular limits.
     */
    virtual ::async::task<::tl::expected<Lidar2DDeviceInfo, ::rosa::Failure<::rosa::TransportError>>>
    getDeviceInfo() = 0;
    /**
     * Starts rotation motor and begins periodic laser scan measurement.
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @throws @ref ScanControlError::AlreadyScanning Sensor is already actively scanning.
     * @throws @ref ScanControlError::DeviceBusy Device cannot initiate scanning now.
     * @throws @ref ScanControlError::HardwareFault Sensor hardware fault reported.
     */
    virtual ::async::task<::tl::expected<void, ::rosa::Failure<ScanControlError, ::rosa::TransportError>>>
    startScanning() = 0;
    /**
     * Halts rotation motor and stops laser emission, entering low-power standby.
     *
     * @par Remarks
     * Idempotent; has no effect if already in standby.
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     */
    virtual ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>> stopScanning() = 0;
    /**
     * Configures the rotation/scanning frequency.
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param frequencyHz Desired rotational frequency in Hertz.
     * @throws @ref ScanFrequencyError::FrequencyOutOfRange Requested frequency is outside supported limits.
     * @throws @ref ScanFrequencyError::DeviceBusy Device cannot adjust frequency now.
     * @throws @ref ScanFrequencyError::HardwareFault Hardware fault reported.
     */
    virtual ::async::task<::tl::expected<void, ::rosa::Failure<ScanFrequencyError, ::rosa::TransportError>>>
    setScanFrequency(double frequencyHz) = 0;
    /**
     * Gets the most recent laser scan sample, if available.
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @return The latest scan frame, or `none` if no scan has been recorded yet.
     */
    virtual ::async::task<::tl::expected<::tl::optional<LaserScan>, ::rosa::Failure<::rosa::TransportError>>>
    getLatestScan() = 0;
    /**
     * Observes the operational status and rotational state of the sensor.
     */
    virtual ::rosa::StateView<Lidar2DStatus, ::rosa::Issue<::rosa::TransportError>> observeStatus() = 0;
};

/**
 * Single planar scan from a 2D laser range-finder, following ROS 2 `sensor_msgs/LaserScan`.
 *
 * @par Remarks
 * Angles are in radians. Ranges are in meters.
 */
struct LaserScan {
    /**
     * Identifier of the producing sensor.
     */
    ::std::string sensorId{};
    /**
     * Coordinate frame of the laser optical center (REP 103).
     */
    ::std::string frameId{};
    /**
     * Time of the first ray measurement in this scan.
     */
    ::std::chrono::time_point<::std::chrono::system_clock, ::std::chrono::nanoseconds> timestamp{};
    /**
     * Start angle of the scan in radians.
     */
    double angleMin{};
    /**
     * End angle of the scan in radians.
     */
    double angleMax{};
    /**
     * Angular distance between consecutive beams in radians.
     */
    double angleIncrement{};
    /**
     * Time interval between consecutive beam measurements in seconds.
     */
    double timeIncrement{};
    /**
     * Total elapsed time for one full sweep in seconds.
     */
    double scanTime{};
    /**
     * Minimum valid range distance in meters.
     */
    double rangeMin{};
    /**
     * Maximum valid range distance in meters.
     */
    double rangeMax{};
    /**
     * Range values in meters. Values outside [rangeMin, rangeMax] denote invalid/inf returns.
     */
    ::std::vector<float> ranges{};
    /**
     * Echo intensity/reflectivity values, matching the length of `ranges`.
     */
    ::std::vector<float> intensities{};
};

/**
 * Static hardware and operational characteristics of a 2D lidar.
 */
struct Lidar2DDeviceInfo {
    /**
     * Identifier of the sensor.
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
     * Minimum configurable rotational frequency in Hz.
     */
    double minFrequency{};
    /**
     * Maximum configurable rotational frequency in Hz.
     */
    double maxFrequency{};
    /**
     * Minimum detectable range distance in meters.
     */
    double minRange{};
    /**
     * Maximum detectable range distance in meters.
     */
    double maxRange{};
    /**
     * Whether the sensor provides echo intensity/reflectance values.
     */
    bool supportsIntensity{};
};

/**
 * Errors of starting scanning.
 */
enum class ScanControlError {
    kAlreadyScanning = 0,
    kDeviceBusy = 1,
    kHardwareFault = 2,
};

inline constexpr ::std::string_view toString(ScanControlError value) noexcept {
    switch (value) {
    case ScanControlError::kAlreadyScanning:
        return "AlreadyScanning";
    case ScanControlError::kDeviceBusy:
        return "DeviceBusy";
    case ScanControlError::kHardwareFault:
        return "HardwareFault";
    }
    return {};
}

/**
 * Errors of setting scanning frequency.
 */
enum class ScanFrequencyError {
    kFrequencyOutOfRange = 0,
    kDeviceBusy = 1,
    kHardwareFault = 2,
};

inline constexpr ::std::string_view toString(ScanFrequencyError value) noexcept {
    switch (value) {
    case ScanFrequencyError::kFrequencyOutOfRange:
        return "FrequencyOutOfRange";
    case ScanFrequencyError::kDeviceBusy:
        return "DeviceBusy";
    case ScanFrequencyError::kHardwareFault:
        return "HardwareFault";
    }
    return {};
}

/**
 * Operational states of a 2D lidar.
 */
enum class Lidar2DState {
    kStandby = 0,
    kScanning = 1,
    kFaulted = 2,
};

inline constexpr ::std::string_view toString(Lidar2DState value) noexcept {
    switch (value) {
    case Lidar2DState::kStandby:
        return "Standby";
    case Lidar2DState::kScanning:
        return "Scanning";
    case Lidar2DState::kFaulted:
        return "Faulted";
    }
    return {};
}

/**
 * Operational status and motor health of the 2D lidar.
 */
struct Lidar2DStatus {
    /**
     * Identifier of the sensor.
     */
    ::std::string sensorId{};
    /**
     * Sampling timestamp of this status.
     */
    ::std::chrono::time_point<::std::chrono::system_clock, ::std::chrono::nanoseconds> timestamp{};
    /**
     * Current state of the scanner.
     */
    Lidar2DState state{};
    /**
     * Current actual scanning frequency in Hz.
     */
    double currentFrequency{};
    /**
     * Motor rotational speed in RPM, if available.
     */
    ::tl::optional<double> motorRpm{};
};

/**
 * Remote access to all 2D laser range-finders on the robot.
 */
class Lidar2DSensorService {
   protected:
    Lidar2DSensorService() = default;

   public:
    Lidar2DSensorService(const Lidar2DSensorService&) = delete;
    Lidar2DSensorService& operator=(const Lidar2DSensorService&) = delete;
    Lidar2DSensorService(Lidar2DSensorService&&) = delete;
    Lidar2DSensorService& operator=(Lidar2DSensorService&&) = delete;
    virtual ~Lidar2DSensorService() = default;

    /**
     * Lists device specifications for all registered 2D lidars.
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     */
    virtual ::async::task<::tl::expected<::std::vector<Lidar2DDeviceInfo>, ::rosa::Failure<::rosa::TransportError>>>
    listSensors() = 0;
    /**
     * Lists logical identifiers of all registered 2D lidars.
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     */
    virtual ::async::task<::tl::expected<::std::vector<::std::string>, ::rosa::Failure<::rosa::TransportError>>>
    listSensorIds() = 0;
    /**
     * Gets specifications of a specific 2D lidar.
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     */
    virtual ::async::task<::tl::expected<::tl::optional<Lidar2DDeviceInfo>, ::rosa::Failure<::rosa::TransportError>>>
    getDeviceInfo(::std::string sensorId) = 0;
    /**
     * Starts scanning on a specific sensor; see @ref Lidar2DSensor::startScanning.
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     */
    virtual ::async::task<::tl::expected<void, ::rosa::Failure<ScanControlError, ::rosa::TransportError>>>
    startScanning(::std::string sensorId) = 0;
    /**
     * Stops scanning on a specific sensor; see @ref Lidar2DSensor::stopScanning.
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     */
    virtual ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>> stopScanning(
        ::std::string sensorId) = 0;
    /**
     * Configures scanning frequency; see @ref Lidar2DSensor::setScanFrequency.
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     */
    virtual ::async::task<::tl::expected<void, ::rosa::Failure<ScanFrequencyError, ::rosa::TransportError>>>
    setScanFrequency(::std::string sensorId, double frequencyHz) = 0;
    /**
     * Gets latest scan; see @ref Lidar2DSensor::getLatestScan.
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     */
    virtual ::async::task<::tl::expected<::tl::optional<LaserScan>, ::rosa::Failure<::rosa::TransportError>>>
    getLatestScan(::std::string sensorId) = 0;
    /**
     * Subscribes to the continuous scan stream of a specific lidar.
     */
    virtual ::rosa::EventStream<LaserScan, ::rosa::Issue<::rosa::TransportError>> subscribeScans(
        ::std::string sensorId) = 0;
    /**
     * Observes operational status; see @ref Lidar2DSensor::observeStatus.
     */
    virtual ::rosa::StateView<Lidar2DStatus, ::rosa::Issue<::rosa::TransportError>> observeStatus(
        ::std::string sensorId) = 0;
};

} // namespace rosa::hardware
