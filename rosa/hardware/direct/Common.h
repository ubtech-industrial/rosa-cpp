#pragma once

#include <stddef.h>

#include <chrono>
#include <string_view>
#include <type_traits>

#include "rosa/direct/Layout.h"

// Vocabulary shared by the on-board devices.
namespace rosa::hardware::direct {

// Wall-clock time (e.g. calibration persistence timestamps).
using WallTimestamp = ::std::chrono::time_point<::std::chrono::system_clock, ::std::chrono::nanoseconds>;

// Monotonic time since boot (CLOCK_MONOTONIC nanoseconds; non-negative, 0 is valid).
using Uptime = ::std::chrono::time_point<::std::chrono::steady_clock, ::std::chrono::nanoseconds>;

static_assert(std::is_trivially_copyable_v<WallTimestamp>);
static_assert(std::is_trivially_copyable_v<Uptime>);

inline WallTimestamp wallClockNow() noexcept {
    return std::chrono::time_point_cast<WallTimestamp::duration>(std::chrono::system_clock::now());
}

inline Uptime uptimeNow() noexcept {
    return std::chrono::time_point_cast<Uptime::duration>(std::chrono::steady_clock::now());
}

inline constexpr bool validUptime(Uptime value) noexcept {
    return value.time_since_epoch().count() >= 0;
}

// Transport limits shared by several devices: texts such as frame ids, and the
// ids of sensors.
inline constexpr size_t kMaxTextLength = 64;
inline constexpr size_t kMaxSensorIdLength = 48;
using FrameId = ::rosa::direct::InlineString<kMaxTextLength>;
using SensorId = ::rosa::direct::InlineString<kMaxSensorIdLength>;

template <size_t N>
inline ::rosa::direct::InlineString<N> makeInlineString(std::string_view text) noexcept {
    ::rosa::direct::InlineString<N> out;
    (void)out.tryAssign(text);
    return out;
}

} // namespace rosa::hardware::direct
