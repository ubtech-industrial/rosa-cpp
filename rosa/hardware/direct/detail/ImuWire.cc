#include "rosa/hardware/direct/detail/ImuWire.h"

#include <cmath>
#include <utility>

#include "rosa/hardware/direct/detail/WireValues.h"

namespace rosa::hardware::direct::detail {
namespace {
using wire::assign;
using wire::read;

constexpr uint8_t kCapOrientation = 1u << 0;
constexpr uint8_t kCapMagnetometer = 1u << 1;
constexpr uint8_t kAllImuCaps = kCapOrientation | kCapMagnetometer;
} // namespace

bool toWire(const ImuDescriptor& value, ImuDescriptorWire& wire) {
    wire = ImuDescriptorWire{};
    wire.nominalRateHz = value.nominalRateHz;
    uint8_t mask = 0;
    for (ImuCapability cap : value.supportedCapabilities) {
        switch (cap) {
        case ImuCapability::kOrientation:
            mask |= kCapOrientation;
            break;
        case ImuCapability::kMagnetometer:
            mask |= kCapMagnetometer;
            break;
        default:
            return false;
        }
    }
    wire.capabilitiesMask = mask;
    return assign(wire.imuId, value.imuId) && assign(wire.frameId, value.frameId) &&
           assign(wire.vendor, value.vendor) && assign(wire.model, value.model);
}

bool toWire(const ImuStatus& value, ImuStatusWire& wire) {
    wire = ImuStatusWire{};
    wire.sampledAt = value.sampledAt;
    wire.state = value.state;
    return assign(wire.imuId, value.imuId);
}

::tl::optional<ImuDescriptor> fromWire(const ImuDescriptorWire& wire) {
    if ((wire.capabilitiesMask & ~kAllImuCaps) != 0)
        return ::tl::nullopt;
    ImuDescriptor value;
    value.nominalRateHz = wire.nominalRateHz;
    if (!read(wire.imuId, value.imuId, true) || !read(wire.frameId, value.frameId, false) ||
        !read(wire.vendor, value.vendor) || !read(wire.model, value.model))
        return ::tl::nullopt;
    if (wire.capabilitiesMask & kCapOrientation)
        value.supportedCapabilities.insert(ImuCapability::kOrientation);
    if (wire.capabilitiesMask & kCapMagnetometer)
        value.supportedCapabilities.insert(ImuCapability::kMagnetometer);
    if (!validDescriptor(value))
        return ::tl::nullopt;
    return value;
}

::tl::optional<ImuStatus> fromWire(const ImuStatusWire& wire) {
    ImuStatus value;
    value.sampledAt = wire.sampledAt;
    value.state = wire.state;
    if (!validUptime(wire.sampledAt) || !knownEnumerator(wire.state) || !read(wire.imuId, value.imuId, true))
        return ::tl::nullopt;
    return value;
}

bool validDescriptor(const ImuDescriptor& descriptor) noexcept {
    if (descriptor.imuId.empty() || descriptor.imuId.size() > kMaxSensorIdLength ||
        descriptor.frameId.size() > kMaxTextLength)
        return false;
    if (descriptor.vendor && descriptor.vendor->size() > kMaxTextLength)
        return false;
    if (descriptor.model && descriptor.model->size() > kMaxTextLength)
        return false;
    if (!std::isfinite(descriptor.nominalRateHz) || descriptor.nominalRateHz <= 0.0)
        return false;
    for (ImuCapability cap : descriptor.supportedCapabilities)
        if (!knownEnumerator(cap))
            return false;
    return true;
}

bool supportedBy(const ImuMeasurement& measurement, const ImuDescriptor& descriptor) noexcept {
    if (!measurement.valid())
        return false;
    if (measurement.orientation.hasValue() && descriptor.supportedCapabilities.count(ImuCapability::kOrientation) == 0)
        return false;
    if (measurement.magneticFieldTesla.hasValue() &&
        descriptor.supportedCapabilities.count(ImuCapability::kMagnetometer) == 0)
        return false;
    return true;
}

} // namespace rosa::hardware::direct::detail
