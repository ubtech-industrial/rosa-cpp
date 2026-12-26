#include "rosa/hardware/direct/detail/Lidar2dWire.h"

#include <cmath>
#include <utility>

#include "rosa/hardware/direct/detail/WireValues.h"

namespace rosa::hardware::direct::detail {
namespace {
using wire::assign;
using wire::read;

constexpr uint8_t kCapIntensity = 1u << 0;
constexpr uint8_t kCapFrequencyConfig = 1u << 1;
constexpr uint8_t kAllLidarCaps = kCapIntensity | kCapFrequencyConfig;
} // namespace

bool toWire(const Lidar2DDescriptor& value, Lidar2DDescriptorWire& wire) {
    wire = Lidar2DDescriptorWire{};
    wire.minFrequencyHz = value.minFrequencyHz;
    wire.maxFrequencyHz = value.maxFrequencyHz;
    wire.minRangeMeter = value.minRangeMeter;
    wire.maxRangeMeter = value.maxRangeMeter;
    wire.minAngleRad = value.minAngleRad;
    wire.maxAngleRad = value.maxAngleRad;
    uint8_t mask = 0;
    for (Lidar2DCapability cap : value.supportedCapabilities) {
        switch (cap) {
        case Lidar2DCapability::kIntensity:
            mask |= kCapIntensity;
            break;
        case Lidar2DCapability::kFrequencyConfig:
            mask |= kCapFrequencyConfig;
            break;
        default:
            return false;
        }
    }
    wire.capabilitiesMask = mask;
    return assign(wire.lidarId, value.lidarId) && assign(wire.frameId, value.frameId) &&
           assign(wire.vendor, value.vendor) && assign(wire.model, value.model);
}

bool toWire(const Lidar2DStatus& value, Lidar2DStatusWire& wire) {
    wire = Lidar2DStatusWire{};
    wire.sampledAt = value.sampledAt;
    wire.state = value.state;
    wire.currentFrequencyHz = value.currentFrequencyHz;
    return assign(wire.lidarId, value.lidarId);
}

::tl::optional<Lidar2DDescriptor> fromWire(const Lidar2DDescriptorWire& wire) {
    if ((wire.capabilitiesMask & ~kAllLidarCaps) != 0)
        return ::tl::nullopt;
    Lidar2DDescriptor value;
    value.minFrequencyHz = wire.minFrequencyHz;
    value.maxFrequencyHz = wire.maxFrequencyHz;
    value.minRangeMeter = wire.minRangeMeter;
    value.maxRangeMeter = wire.maxRangeMeter;
    value.minAngleRad = wire.minAngleRad;
    value.maxAngleRad = wire.maxAngleRad;
    if (!read(wire.lidarId, value.lidarId, true) || !read(wire.frameId, value.frameId, false) ||
        !read(wire.vendor, value.vendor) || !read(wire.model, value.model))
        return ::tl::nullopt;
    if (wire.capabilitiesMask & kCapIntensity)
        value.supportedCapabilities.insert(Lidar2DCapability::kIntensity);
    if (wire.capabilitiesMask & kCapFrequencyConfig)
        value.supportedCapabilities.insert(Lidar2DCapability::kFrequencyConfig);
    if (!validDescriptor(value))
        return ::tl::nullopt;
    return value;
}

::tl::optional<Lidar2DStatus> fromWire(const Lidar2DStatusWire& wire) {
    Lidar2DStatus value;
    value.sampledAt = wire.sampledAt;
    value.state = wire.state;
    if (!validUptime(wire.sampledAt) || !knownEnumerator(wire.state) || !read(wire.lidarId, value.lidarId, true) ||
        !read(wire.currentFrequencyHz, value.currentFrequencyHz))
        return ::tl::nullopt;
    if (value.currentFrequencyHz && (!std::isfinite(*value.currentFrequencyHz) || *value.currentFrequencyHz < 0.0))
        return ::tl::nullopt;
    return value;
}

bool validDescriptor(const Lidar2DDescriptor& descriptor) noexcept {
    if (descriptor.lidarId.empty() || descriptor.lidarId.size() > kMaxSensorIdLength ||
        descriptor.frameId.size() > kMaxTextLength)
        return false;
    if (descriptor.vendor && descriptor.vendor->size() > kMaxTextLength)
        return false;
    if (descriptor.model && descriptor.model->size() > kMaxTextLength)
        return false;
    if (!std::isfinite(descriptor.minFrequencyHz) || !std::isfinite(descriptor.maxFrequencyHz) ||
        descriptor.minFrequencyHz <= 0.0 || descriptor.minFrequencyHz > descriptor.maxFrequencyHz)
        return false;
    if (!std::isfinite(descriptor.minRangeMeter) || !std::isfinite(descriptor.maxRangeMeter) ||
        descriptor.minRangeMeter < 0.0 || descriptor.minRangeMeter > descriptor.maxRangeMeter)
        return false;
    if (!std::isfinite(descriptor.minAngleRad) || !std::isfinite(descriptor.maxAngleRad) ||
        descriptor.minAngleRad > descriptor.maxAngleRad)
        return false;
    for (Lidar2DCapability cap : descriptor.supportedCapabilities)
        if (!knownEnumerator(cap))
            return false;
    return true;
}

} // namespace rosa::hardware::direct::detail
