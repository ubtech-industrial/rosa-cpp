#pragma once

#include <stddef.h>
#include <stdint.h>

#include <gsl/span>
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
#include "rosa/hardware/direct/Common.h"

// On-board 2D laser scanners with scans kept in transport-owned memory end to
// end. Same vocabulary as rosa/hardware/Lidar2d.h (the cross-board RPC
// contract), without depending on it: every call is synchronous, scans arrive
// as leases the scanner wrote in place, the low-rate values are copied and the
// status is a StateView.
namespace rosa::hardware::direct {

namespace detail {
class LaserScanBinder;
} // namespace detail

// Same names and values as in rosa/hardware/Lidar2d.h; checked by the contract tests.
enum class ScanControlError {
    kAlreadyScanning = 0,
    kDeviceBusy = 1,
    kHardwareFault = 2,
};
// Empty for a value that is not an enumerator.
inline constexpr std::string_view toString(ScanControlError value) noexcept {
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

enum class ScanFrequencyError {
    kFrequencyOutOfRange = 0,
    kDeviceBusy = 1,
    kHardwareFault = 2,
};
inline constexpr std::string_view toString(ScanFrequencyError value) noexcept {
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

enum class Lidar2DState {
    kStandby = 0,
    kScanning = 1,
    kFaulted = 2,
};
inline constexpr std::string_view toString(Lidar2DState value) noexcept {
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

// One planar scan in transport memory, as sensor_msgs/LaserScan; radians,
// meters and seconds. Readers get it as `const LaserScan` through a Lease, so
// its ranges are read-only; the scanner gets a mutable scan through a Loan and
// fills it in place. ranges() and intensities() are bound by the transport
// and cannot be re-pointed. Not copyable: a copy would still point into
// shared memory. Keep or share a scan by moving its Lease (or a shared_ptr to
// it); copy the fields and the spans out to own it.
struct LaserScan {
    SensorId sensorId{};
    FrameId frameId{};
    // Of the first ray.
    WallTimestamp timestamp{};
    double angleMin{};
    double angleMax{};
    double angleIncrement{};
    double timeIncrement{};
    double scanTime{};
    double rangeMin{};
    double rangeMax{};

    LaserScan() = default;
    LaserScan(const LaserScan&) = delete;
    LaserScan& operator=(const LaserScan&) = delete;

    // Values outside [rangeMin, rangeMax], including inf and NaN, are invalid returns.
    gsl::span<const float> ranges() const noexcept {
        return ranges_;
    }
    gsl::span<float> ranges() noexcept {
        return ranges_;
    }
    // As many as ranges, or none when the scanner does not measure intensity.
    gsl::span<const float> intensities() const noexcept {
        return intensities_;
    }
    gsl::span<float> intensities() noexcept {
        return intensities_;
    }
    // Sensor id set, ids within capacity, at least one range, intensities
    // empty or as many as ranges, every field finite and rangeMin <= rangeMax.
    bool valid() const noexcept;

   private:
    friend class detail::LaserScanBinder;
    gsl::span<float> ranges_{};
    gsl::span<float> intensities_{};
};

struct Lidar2DDeviceInfo {
    std::string sensorId{};
    ::tl::optional<std::string> vendor{};
    ::tl::optional<std::string> model{};
    // Hz.
    double minFrequency{};
    double maxFrequency{};
    // Meters.
    double minRange{};
    double maxRange{};
    bool supportsIntensity{};
};

struct Lidar2DStatus {
    std::string sensorId{};
    WallTimestamp timestamp{};
    Lidar2DState state{};
    // Hz, as the scanner measures it.
    double currentFrequency{};
    ::tl::optional<double> motorRpm{};
};

using Lidar2DFailure = Failure<TransportError>;
using ScanControlResult = ::tl::expected<void, Failure<ScanControlError, TransportError>>;
using ScanFrequencyResult = ::tl::expected<void, Failure<ScanFrequencyError, TransportError>>;
// The status changes rarely and is copied: snapshot() is the latest value
// (stale with the reason while the scanner is unreachable), observe() follows
// changes.
using Lidar2DStatusView = ::rosa::StateView<Lidar2DStatus, ::rosa::Issue<TransportError>>;

// Every 2D laser scanner on the board. Thread-safe; the calls that act on a
// scanner are serialized per scanner. Readers and leases stay valid after the
// service is destroyed.
//
// An empty or overlong sensor id fails with kInvalidArgument. A scanner that
// is not there makes getDeviceInfo return nullopt and every other call fail
// with a transport error.
class Lidar2DSensorService {
   protected:
    Lidar2DSensorService() = default;

   public:
    using FailureType = Lidar2DFailure;
    Lidar2DSensorService(const Lidar2DSensorService&) = delete;
    Lidar2DSensorService& operator=(const Lidar2DSensorService&) = delete;
    Lidar2DSensorService(Lidar2DSensorService&&) = delete;
    Lidar2DSensorService& operator=(Lidar2DSensorService&&) = delete;
    virtual ~Lidar2DSensorService() = default;

    virtual ::tl::expected<std::vector<Lidar2DDeviceInfo>, FailureType> listSensors() = 0;
    virtual ::tl::expected<std::vector<std::string>, FailureType> listSensorIds() = 0;
    virtual ::tl::expected<::tl::optional<Lidar2DDeviceInfo>, FailureType> getDeviceInfo(std::string_view sensorId) = 0;
    // kHardwareFault while faulted; stopScanning clears the fault.
    virtual ScanControlResult startScanning(std::string_view sensorId) = 0;
    // Succeeds without reaching the scanner when it is in standby.
    virtual ::tl::expected<void, FailureType> stopScanning(std::string_view sensorId) = 0;
    // Also while scanning. kFrequencyOutOfRange outside the device's range or
    // for a value that is not finite.
    virtual ScanFrequencyResult setScanFrequency(std::string_view sensorId, double frequencyHz) = 0;
    // The scan the scanner wrote last, read in place; an empty Lease when it
    // wrote none since it was served. A proxy learns of the first write from
    // the status, so a call right after it may still find none.
    virtual ::tl::expected<::rosa::direct::Lease<LaserScan>, FailureType> getLatestScan(std::string_view sensorId) = 0;
    // Every scan from now on, in order, read in place.
    virtual ::tl::expected<::rosa::direct::Reader<LaserScan>, FailureType> subscribeScans(
        std::string_view sensorId) = 0;
    // The snapshot is current from the first value the scanner publishes.
    virtual ::tl::expected<Lidar2DStatusView, FailureType> observeStatus(std::string_view sensorId) = 0;
};

// One scanner; the on-board counterpart of ::rosa::hardware::Lidar2DSensor.
// It holds a Lidar2DSensorService (a proxy, or a servant in the driver's
// process) and narrows it to one scanner: no transport of its own. Thread-safe
// as far as the service is.
class Lidar2DSensor final {
   public:
    using FailureType = Lidar2DFailure;
    // service must not be null.
    Lidar2DSensor(std::shared_ptr<Lidar2DSensorService> service, std::string sensorId);
    Lidar2DSensor(const Lidar2DSensor&) = delete;
    Lidar2DSensor& operator=(const Lidar2DSensor&) = delete;
    Lidar2DSensor(Lidar2DSensor&&) = delete;
    Lidar2DSensor& operator=(Lidar2DSensor&&) = delete;
    ~Lidar2DSensor();

    const std::string& sensorId() const noexcept;
    ::tl::expected<::rosa::direct::Reader<LaserScan>, FailureType> scans();
    // kNotFound when the scanner is not there.
    ::tl::expected<Lidar2DDeviceInfo, FailureType> getDeviceInfo();
    ScanControlResult startScanning();
    ::tl::expected<void, FailureType> stopScanning();
    ScanFrequencyResult setScanFrequency(double frequencyHz);
    ::tl::expected<::rosa::direct::Lease<LaserScan>, FailureType> getLatestScan();
    ::tl::expected<Lidar2DStatusView, FailureType> observeStatus();

   private:
    const std::shared_ptr<Lidar2DSensorService> service_;
    const std::string sensorId_;
};

} // namespace rosa::hardware::direct
