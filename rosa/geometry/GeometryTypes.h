// ts2x-generated: DO NOT EDIT.
#pragma once

#include <tl/optional.hpp>
#include <vector>

namespace rosa::geometry {

/**
 * 3D spatial position point in meters (following ROS convention REP 103: X forward, Y left, Z up).
 */
struct Point {
    double x{};
    double y{};
    double z{};
};

/**
 * 3D directional vector in Euclidean space.
 */
struct Vector3 {
    double x{};
    double y{};
    double z{};
};

/**
 * Orientation quaternion following ROS convention (x, y, z, w).
 */
struct Quaternion {
    double x{};
    double y{};
    double z{};
    double w{};
};

/**
 * 3D rigid body pose composed of position and orientation.
 */
struct Pose {
    Point position{};
    Quaternion orientation{};
};

/**
 * 3D spatial twist composed of linear and angular velocities.
 */
struct Twist {
    Vector3 linear{};
    Vector3 angular{};
};

/**
 * Pose estimate paired with a 6x6 covariance matrix (36 elements in row-major order: x, y, z, roll, pitch, yaw).
 */
struct PoseWithCovariance {
    Pose pose{};
    ::tl::optional<::std::vector<double>> covariance{};
};

/**
 * Twist estimate paired with a 6x6 covariance matrix (36 elements in row-major order: vx, vy, vz, wx, wy, wz).
 */
struct TwistWithCovariance {
    Twist twist{};
    ::tl::optional<::std::vector<double>> covariance{};
};

} // namespace rosa::geometry
