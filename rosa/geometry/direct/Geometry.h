#pragma once

#include <array>
#include <cmath>

#include "rosa/direct/Values.h"

// On-board spatial types with the names and fields of rosa/geometry/GeometryTypes.h
// (the cross-board RPC contract), without depending on it. Every type is
// trivially copyable, so it can live in transport-owned memory: a covariance
// is a fixed row-major array instead of a vector.
namespace rosa::geometry::direct {

// Meters, REP 103: X forward, Y left, Z up.
struct Point {
    double x{};
    double y{};
    double z{};
};

struct Vector3 {
    double x{};
    double y{};
    double z{};
};

// (x, y, z, w), as in ROS.
struct Quaternion {
    double x{};
    double y{};
    double z{};
    double w{};
};

struct Pose {
    Point position{};
    Quaternion orientation{};
};

struct Twist {
    Vector3 linear{};
    Vector3 angular{};
};

// Row-major 3x3 and 6x6 covariance matrices.
using Covariance3 = std::array<double, 9>;
using Covariance6 = std::array<double, 36>;

// Covariance rows and columns: x, y, z, roll, pitch, yaw.
struct PoseWithCovariance {
    Pose pose{};
    ::rosa::direct::InplaceOptional<Covariance6> covariance{};
};

// Covariance rows and columns: vx, vy, vz, wx, wy, wz.
struct TwistWithCovariance {
    Twist twist{};
    ::rosa::direct::InplaceOptional<Covariance6> covariance{};
};

// Whether every number is finite; an optional covariance also needs a valid flag.
inline bool finite(const Point& value) noexcept {
    return std::isfinite(value.x) && std::isfinite(value.y) && std::isfinite(value.z);
}
inline bool finite(const Vector3& value) noexcept {
    return std::isfinite(value.x) && std::isfinite(value.y) && std::isfinite(value.z);
}
inline bool finite(const Quaternion& value) noexcept {
    return std::isfinite(value.x) && std::isfinite(value.y) && std::isfinite(value.z) && std::isfinite(value.w);
}
inline bool finite(const Pose& value) noexcept {
    return finite(value.position) && finite(value.orientation);
}
inline bool finite(const Twist& value) noexcept {
    return finite(value.linear) && finite(value.angular);
}
template <size_t N>
bool finite(const std::array<double, N>& values) noexcept {
    for (double value : values)
        if (!std::isfinite(value))
            return false;
    return true;
}
template <size_t N>
bool finite(const ::rosa::direct::InplaceOptional<std::array<double, N>>& values) noexcept {
    return values.valid() && (!values || finite(*values));
}
inline bool finite(const PoseWithCovariance& value) noexcept {
    return finite(value.pose) && finite(value.covariance);
}
inline bool finite(const TwistWithCovariance& value) noexcept {
    return finite(value.twist) && finite(value.covariance);
}

} // namespace rosa::geometry::direct
