#pragma once

#include <stdint.h>

#include <gsl/span>
#include <tl/optional.hpp>
#include <type_traits>

#include "rosa/direct/Values.h"
#include "rosa/hardware/direct/Lidar2d.h"

// Wire schema of the iceoryx2 direct 2D lidar binding: fixed-size,
// pointer-free mirrors of the public lidar values. Both ends must be built
// from the same revision; layouts change together with the v1 prefix.
// Received bytes are untrusted: read them once into private memory, then
// convert with fromWire, which checks every length, enumerator and flag byte.
namespace rosa::hardware::direct::detail {

using SensorText = ::rosa::direct::InplaceString<kMaxTextLength>;

struct Lidar2DDeviceInfoWire {
    SensorId sensorId{};
    ::rosa::direct::InplaceOptional<SensorText> vendor{};
    ::rosa::direct::InplaceOptional<SensorText> model{};
    double minFrequency{};
    double maxFrequency{};
    double minRange{};
    double maxRange{};
    uint8_t supportsIntensity{};
};
struct Lidar2DStatusWire {
    SensorId sensorId{};
    WallTimestamp timestamp{};
    Lidar2DState state{};
    double currentFrequency{};
    ::rosa::direct::InplaceOptional<double> motorRpm{};
    // Whether the scanner wrote scans since it was served; not part of the
    // public status, it lets getLatestScan answer without waiting.
    uint8_t scansWritten{};
};
// The user header of every scan sample; the payload is the ranges followed by
// the intensities.
struct ScanHeader {
    SensorId sensorId{};
    FrameId frameId{};
    WallTimestamp timestamp{};
    double angleMin{};
    double angleMax{};
    double angleIncrement{};
    double timeIncrement{};
    double scanTime{};
    double rangeMin{};
    double rangeMax{};
    uint32_t rangeCount{};
    uint32_t intensityCount{};
};
struct ScanFrequencyRequest {
    double frequencyHz{};
};

static_assert(std::is_trivially_copyable<Lidar2DDeviceInfoWire>::value, "wire type");
static_assert(std::is_trivially_copyable<Lidar2DStatusWire>::value, "wire type");
static_assert(std::is_trivially_copyable<ScanHeader>::value, "wire type");
static_assert(std::is_trivially_copyable<ScanFrequencyRequest>::value, "wire type");

// false when a string exceeds the transport limits.
bool toWire(const Lidar2DDeviceInfo& value, Lidar2DDeviceInfoWire& wire);
bool toWire(const Lidar2DStatus& value, bool scansWritten, Lidar2DStatusWire& wire);
// nullopt unless every length, enumerator and flag byte is well formed.
::tl::optional<Lidar2DDeviceInfo> fromWire(const Lidar2DDeviceInfoWire& wire);
::tl::optional<Lidar2DStatus> fromWire(const Lidar2DStatusWire& wire);

// A description a scanner can be served with: an id and texts within the
// transport limits, finite positive frequencies with min <= max and finite
// non-negative ranges with min <= max.
bool validInfo(const Lidar2DDeviceInfo& info) noexcept;
// A rotation a status can carry: a finite non-negative frequency and rpm.
bool validRotation(double frequency, const ::tl::optional<double>& motorRpm) noexcept;

// Gives adapters write access to LaserScan's private payload binding. A
// reader binds read-only memory; that is safe because readers only ever hand
// out const LaserScan, whose spans are read-only.
class LaserScanBinder {
   public:
    static void bind(LaserScan& scan, gsl::span<float> ranges, gsl::span<float> intensities) noexcept {
        scan.ranges_ = ranges;
        scan.intensities_ = intensities;
    }
    static void bind(LaserScan& scan, gsl::span<const float> ranges, gsl::span<const float> intensities) noexcept {
        bind(scan, gsl::span<float>(const_cast<float*>(ranges.data()), ranges.size()),
             gsl::span<float>(const_cast<float*>(intensities.data()), intensities.size()));
    }
};

} // namespace rosa::hardware::direct::detail
