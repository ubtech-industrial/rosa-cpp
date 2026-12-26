#pragma once

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>

#include "rosa/direct/Layout.h"
#include "rosa/direct/Payload.h"

// On-board spatial value types matching rosa/spatial/Geometry.h without
// depending on the generated RPC headers. Every type is standard-layout and
// trivially copyable so it can live directly in shared transport memory:
// covariances are fixed row-major arrays instead of heap vectors.
namespace rosa::spatial::direct {

// 2D position in meters.
struct Point2 {
    double x{};
    double y{};
};

// 2D planar pose with position in meters and counter-clockwise yaw in radians.
struct Pose2 {
    Point2 position{};
    double yawRad{};
};

// 2D planar velocity in base frame (REP-103: X forward, Y left, Z CCW yaw).
struct Twist2 {
    double linearXMeterPerSec{};
    double linearYMeterPerSec{};
    double angularZRadPerSec{};
};

// 3D position in meters (REP-103: X forward, Y left, Z up).
struct Point3 {
    double x{};
    double y{};
    double z{};
};

// 3D Euclidean vector whose physical unit is defined by the enclosing field.
struct Vector3 {
    double x{};
    double y{};
    double z{};
};

// Unit orientation quaternion (x, y, z, w).
struct Quaternion {
    double x{};
    double y{};
    double z{};
    double w{};
};

// 3D rigid pose.
struct Pose3 {
    Point3 position{};
    Quaternion orientation{};
};

// 3D spatial velocity (linear m/s, angular rad/s).
struct Twist3 {
    Vector3 linear{};
    Vector3 angular{};
};

// Rigid 3D transform: p_target = rotation * p_source + translation.
struct Transform3 {
    Vector3 translation{};
    Quaternion rotation{};
};

// Row-major 3x3 and 6x6 covariance matrices.
using Covariance3 = std::array<double, 9>;
using Covariance6 = std::array<double, 36>;

// Covariance rows and columns: x, y, z, roll, pitch, yaw.
struct Pose3WithCovariance {
    Pose3 pose{};
    ::rosa::direct::InlineOptional<Covariance6> covariance{};
};

// Covariance rows and columns: vx, vy, vz, wx, wy, wz.
struct Twist3WithCovariance {
    Twist3 twist{};
    ::rosa::direct::InlineOptional<Covariance6> covariance{};
};

inline bool finite(const Point2& value) noexcept {
    return std::isfinite(value.x) && std::isfinite(value.y);
}
inline bool finite(const Pose2& value) noexcept {
    return finite(value.position) && std::isfinite(value.yawRad);
}
inline bool finite(const Twist2& value) noexcept {
    return std::isfinite(value.linearXMeterPerSec) && std::isfinite(value.linearYMeterPerSec) &&
           std::isfinite(value.angularZRadPerSec);
}
inline bool finite(const Point3& value) noexcept {
    return std::isfinite(value.x) && std::isfinite(value.y) && std::isfinite(value.z);
}
inline bool finite(const Vector3& value) noexcept {
    return std::isfinite(value.x) && std::isfinite(value.y) && std::isfinite(value.z);
}
inline bool finite(const Quaternion& value) noexcept {
    return std::isfinite(value.x) && std::isfinite(value.y) && std::isfinite(value.z) && std::isfinite(value.w);
}
inline bool unitQuaternion(const Quaternion& q, double tolerance = 1e-2) noexcept {
    if (!finite(q))
        return false;
    const double normSq = q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w;
    return std::isfinite(normSq) && normSq > 0.0 && std::abs(std::sqrt(normSq) - 1.0) <= tolerance;
}
inline bool finite(const Pose3& value) noexcept {
    return finite(value.position) && finite(value.orientation);
}
inline bool finite(const Twist3& value) noexcept {
    return finite(value.linear) && finite(value.angular);
}
inline bool finite(const Transform3& value) noexcept {
    return finite(value.translation) && finite(value.rotation);
}
template <size_t N>
bool finite(const std::array<double, N>& values) noexcept {
    for (double value : values)
        if (!std::isfinite(value))
            return false;
    return true;
}
template <size_t N>
bool finite(const ::rosa::direct::InlineOptional<std::array<double, N>>& values) noexcept {
    return values.isValid() && (!values.hasValue() || finite(values.value()));
}
inline bool finite(const Pose3WithCovariance& value) noexcept {
    return finite(value.pose) && finite(value.covariance);
}
inline bool finite(const Twist3WithCovariance& value) noexcept {
    return finite(value.twist) && finite(value.covariance);
}

} // namespace rosa::spatial::direct

namespace rosa::direct {
template <>
struct LayoutTraits<::rosa::spatial::direct::Point2> {
    static constexpr uint64_t id = 0x524f534100110001ULL;
};
template <>
struct LayoutTraits<::rosa::spatial::direct::Pose2> {
    static constexpr uint64_t id = 0x524f534100110002ULL;
};
template <>
struct LayoutTraits<::rosa::spatial::direct::Twist2> {
    static constexpr uint64_t id = 0x524f534100110003ULL;
};
template <>
struct LayoutTraits<::rosa::spatial::direct::Point3> {
    static constexpr uint64_t id = 0x524f534100110004ULL;
};
template <>
struct LayoutTraits<::rosa::spatial::direct::Vector3> {
    static constexpr uint64_t id = 0x524f534100110005ULL;
};
template <>
struct LayoutTraits<::rosa::spatial::direct::Quaternion> {
    static constexpr uint64_t id = 0x524f534100110006ULL;
};
template <>
struct LayoutTraits<::rosa::spatial::direct::Pose3> {
    static constexpr uint64_t id = 0x524f534100110007ULL;
};
template <>
struct LayoutTraits<::rosa::spatial::direct::Twist3> {
    static constexpr uint64_t id = 0x524f534100110008ULL;
};
template <>
struct LayoutTraits<::rosa::spatial::direct::Transform3> {
    static constexpr uint64_t id = 0x524f534100110009ULL;
};
template <>
struct LayoutTraits<::rosa::spatial::direct::Pose3WithCovariance> {
    static constexpr uint64_t id = 0x524f53410011000aULL;
};
template <>
struct LayoutTraits<::rosa::spatial::direct::Twist3WithCovariance> {
    static constexpr uint64_t id = 0x524f53410011000bULL;
};
} // namespace rosa::direct
