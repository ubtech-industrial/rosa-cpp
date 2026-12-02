#pragma once

#include <stddef.h>

#include <chrono>

#include "rosa/direct/Values.h"

// Vocabulary shared by the on-board devices.
namespace rosa::hardware::direct {

// Wall-clock time, as in the RPC contracts of cameras, the chassis and sensors.
using WallTimestamp = ::std::chrono::time_point<::std::chrono::system_clock, ::std::chrono::nanoseconds>;

// Transport limits shared by several devices: texts such as frame ids, and the
// ids of sensors.
inline constexpr size_t kMaxTextLength = 64;
inline constexpr size_t kMaxSensorIdLength = 48;
using FrameId = ::rosa::direct::InplaceString<kMaxTextLength>;
using SensorId = ::rosa::direct::InplaceString<kMaxSensorIdLength>;

} // namespace rosa::hardware::direct
