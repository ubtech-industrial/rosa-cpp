#pragma once

#include <stdint.h>

#include <tl/optional.hpp>
#include <type_traits>

#include "rosa/direct/Layout.h"
#include "rosa/direct/Payload.h"
#include "rosa/hardware/direct/Imu.h"
#include "rosa/hardware/direct/detail/WireValues.h"

namespace rosa::hardware::direct::detail {

using ImuText = ::rosa::direct::InlineString<kMaxTextLength>;

struct ImuDescriptorWire {
    SensorId imuId{};
    FrameId frameId{};
    ::rosa::direct::InlineOptional<ImuText> vendor{};
    ::rosa::direct::InlineOptional<ImuText> model{};
    double nominalRateHz{};
    uint8_t capabilitiesMask{};
};

struct ImuStatusWire {
    ImuStatusWire() noexcept {
    }
    SensorId imuId{};
    Uptime sampledAt{};
    ImuState state{};
};

static_assert(std::is_trivially_copyable<ImuDescriptorWire>::value, "wire type");
static_assert(std::is_trivially_copyable<ImuStatusWire>::value, "wire type");
static_assert(std::is_trivially_copyable<ImuMeasurement>::value, "wire type");

bool toWire(const ImuDescriptor& value, ImuDescriptorWire& wire);
bool toWire(const ImuStatus& value, ImuStatusWire& wire);
::tl::optional<ImuDescriptor> fromWire(const ImuDescriptorWire& wire);
::tl::optional<ImuStatus> fromWire(const ImuStatusWire& wire);

bool validDescriptor(const ImuDescriptor& descriptor) noexcept;
bool supportedBy(const ImuMeasurement& measurement, const ImuDescriptor& descriptor) noexcept;

} // namespace rosa::hardware::direct::detail

namespace rosa::direct {
template <>
struct LayoutTraits<::rosa::hardware::direct::detail::ImuDescriptorWire> {
    static constexpr uint64_t id = 0x524f534100150001ULL;
};
template <>
struct LayoutTraits<::rosa::hardware::direct::detail::ImuStatusWire> {
    static constexpr uint64_t id = 0x524f534100150002ULL;
};
} // namespace rosa::direct
