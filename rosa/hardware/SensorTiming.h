#pragma once

#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <ctime>

namespace rosa::hardware {

// Same-host CLOCK_MONOTONIC nanoseconds. Zero means unavailable; never encode
// this value in the public wall-clock timestamp. Not comparable across hosts.
inline std::uint64_t monotonicNowNs() noexcept {
    return static_cast<std::uint64_t>(
        std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch())
            .count());
}

// Convert a legacy CLOCK_BOOTTIME timestamp while preserving its age.
inline std::uint64_t bootToMonotonicNs(std::uint64_t source, std::uint64_t bootNow, std::uint64_t monoNow) noexcept {
    if (source == 0 || source > bootNow || bootNow - source >= monoNow)
        return 0;
    return monoNow - (bootNow - source);
}
inline std::uint64_t bootToMonotonicNs(std::uint64_t source) noexcept {
    timespec boot{};
    if (clock_gettime(CLOCK_BOOTTIME, &boot) != 0)
        return 0;
    return bootToMonotonicNs(source, static_cast<std::uint64_t>(boot.tv_sec) * 1000000000ULL + boot.tv_nsec,
                             monotonicNowNs());
}

// Compatibility only: wall timestamps cannot recover their original monotonic
// time across a clock step. Direct sensors must supply source timing instead.
inline std::uint64_t wallToMonotonicNs(std::chrono::system_clock::time_point source) noexcept {
    const auto wallNow = std::chrono::system_clock::now();
    const auto monoNow = monotonicNowNs();
    const auto age = std::chrono::duration_cast<std::chrono::nanoseconds>(wallNow - source).count();
    if (source == std::chrono::system_clock::time_point{} || age < 0 || static_cast<std::uint64_t>(age) >= monoNow)
        return 0;
    return monoNow - static_cast<std::uint64_t>(age);
}

template <class T>
struct TimedSensorSample {
    T value;
    std::uint64_t monotonicTimeNs{0};
};

// Explicit source timing takes precedence. The fallback preserves the legacy
// full-scan convention for providers without per-ray timing; BlueSea supplies
// an angular-span-derived increment and does not use that fallback.
inline double resolveRayTimeIncrement(double increment, double scanTime, std::size_t count) noexcept {
    if (count < 2)
        return 0.0;
    double dt = std::isfinite(increment) ? increment : 0.0;
    if (dt <= 0.0 && std::isfinite(scanTime) && scanTime > 0.0)
        dt = scanTime / static_cast<double>(count - 1);
    const double span = static_cast<double>(count - 1) * dt;
    if (!std::isfinite(dt) || dt <= 0.0 || dt > 0.01 || !std::isfinite(span) || span > 0.5)
        return 0.0;
    return dt;
}

} // namespace rosa::hardware
