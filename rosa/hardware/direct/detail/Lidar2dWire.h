#pragma once

#include <stdint.h>

#include <chrono>
#include <gsl/span>
#include <tl/optional.hpp>
#include <type_traits>

#include "rosa/direct/Layout.h"
#include "rosa/direct/Payload.h"
#include "rosa/hardware/direct/Lidar2d.h"
#include "rosa/hardware/direct/detail/WireValues.h"

namespace rosa::hardware::direct::detail {

using SensorText = ::rosa::direct::InlineString<kMaxTextLength>;

struct Lidar2DDescriptorWire {
    SensorId lidarId{};
    FrameId frameId{};
    ::rosa::direct::InlineOptional<SensorText> vendor{};
    ::rosa::direct::InlineOptional<SensorText> model{};
    double minFrequencyHz{};
    double maxFrequencyHz{};
    double minRangeMeter{};
    double maxRangeMeter{};
    double minAngleRad{};
    double maxAngleRad{};
    uint8_t capabilitiesMask{};
};

struct Lidar2DStatusWire {
    Lidar2DStatusWire() noexcept {
    }
    SensorId lidarId{};
    Uptime sampledAt{};
    Lidar2DState state{};
    ::rosa::direct::InlineOptional<double> currentFrequencyHz{};
};

struct ScanHeader {
    ScanHeader() noexcept {
    }
    SensorId lidarId{};
    FrameId frameId{};
    uint64_t sequence{};
    Uptime sampledAt{};
    double startAngleRad{};
    double endAngleRad{};
    double angleIncrementRad{};
    int64_t rayTimeIncrementNs{};
    int64_t scanDurationNs{};
    double minRangeMeter{};
    double maxRangeMeter{};
    uint32_t rangeCount{};
    uint32_t intensityCount{};
};

struct ScanFrequencyRequest {
    double frequencyHz{};
};

static_assert(std::is_trivially_copyable<Lidar2DDescriptorWire>::value, "wire type");
static_assert(std::is_trivially_copyable<Lidar2DStatusWire>::value, "wire type");
static_assert(std::is_trivially_copyable<ScanHeader>::value, "wire type");
static_assert(std::is_trivially_copyable<ScanFrequencyRequest>::value, "wire type");

bool toWire(const Lidar2DDescriptor& value, Lidar2DDescriptorWire& wire);
bool toWire(const Lidar2DStatus& value, Lidar2DStatusWire& wire);
::tl::optional<Lidar2DDescriptor> fromWire(const Lidar2DDescriptorWire& wire);
::tl::optional<Lidar2DStatus> fromWire(const Lidar2DStatusWire& wire);

bool validDescriptor(const Lidar2DDescriptor& descriptor) noexcept;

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

namespace rosa::direct {
template <>
struct LayoutTraits<::rosa::hardware::direct::detail::Lidar2DDescriptorWire> {
    static constexpr uint64_t id = 0x524f534100160001ULL;
};
template <>
struct LayoutTraits<::rosa::hardware::direct::detail::Lidar2DStatusWire> {
    static constexpr uint64_t id = 0x524f534100160002ULL;
};
template <>
struct LayoutTraits<::rosa::hardware::direct::detail::ScanHeader> {
    static constexpr uint64_t id = 0x524f534100160003ULL;
};
template <>
struct LayoutTraits<::rosa::hardware::direct::detail::ScanFrequencyRequest> {
    static constexpr uint64_t id = 0x524f534100160004ULL;
};
} // namespace rosa::direct
