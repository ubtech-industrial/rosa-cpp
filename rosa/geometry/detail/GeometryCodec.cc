// ts2x-generated: DO NOT EDIT.
#include "rosa/geometry/detail/GeometryCodec.h"

namespace rosa::geometry {
namespace detail {

::tl::expected<::rosa::geometry::Point, TransportFailure> decodePoint(const ::rosa::geometry::grpc::Point& wire) {
    ::rosa::geometry::Point decoded;
    decoded.x = wire.x();
    decoded.y = wire.y();
    decoded.z = wire.z();
    return decoded;
}

::rosa::geometry::grpc::Point encodePoint(const ::rosa::geometry::Point& domain) {
    ::rosa::geometry::grpc::Point wire;
    wire.set_x(domain.x);
    wire.set_y(domain.y);
    wire.set_z(domain.z);
    return wire;
}

::tl::expected<::rosa::geometry::Pose, TransportFailure> decodePose(const ::rosa::geometry::grpc::Pose& wire) {
    ::rosa::geometry::Pose decoded;
    if (!wire.has_orientation()) {
        return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field orientation"));
    }
    auto orientation_value = decodeQuaternion(wire.orientation());
    if (!orientation_value) {
        return ::tl::unexpected(decodeAt(orientation_value.error(), "orientation"));
    }
    decoded.orientation = ::std::move(*orientation_value);
    if (!wire.has_position()) {
        return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field position"));
    }
    auto position_value = decodePoint(wire.position());
    if (!position_value) {
        return ::tl::unexpected(decodeAt(position_value.error(), "position"));
    }
    decoded.position = ::std::move(*position_value);
    return decoded;
}

::rosa::geometry::grpc::Pose encodePose(const ::rosa::geometry::Pose& domain) {
    ::rosa::geometry::grpc::Pose wire;
    *wire.mutable_orientation() = encodeQuaternion(domain.orientation);
    *wire.mutable_position() = encodePoint(domain.position);
    return wire;
}

::tl::expected<::rosa::geometry::PoseWithCovariance, TransportFailure> decodePoseWithCovariance(
    const ::rosa::geometry::grpc::PoseWithCovariance& wire) {
    ::rosa::geometry::PoseWithCovariance decoded;
    if (wire.has_covariance()) {
        {
            ::std::vector<double> collected;
            for (const auto& element : wire.covariance().value()) {
                collected.push_back(element);
            }
            decoded.covariance = ::std::move(collected);
        }
    }
    if (!wire.has_pose()) {
        return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field pose"));
    }
    auto pose_value = decodePose(wire.pose());
    if (!pose_value) {
        return ::tl::unexpected(decodeAt(pose_value.error(), "pose"));
    }
    decoded.pose = ::std::move(*pose_value);
    return decoded;
}

::rosa::geometry::grpc::PoseWithCovariance encodePoseWithCovariance(
    const ::rosa::geometry::PoseWithCovariance& domain) {
    ::rosa::geometry::grpc::PoseWithCovariance wire;
    if (domain.covariance) {
        wire.mutable_covariance();
        for (const auto& item : *domain.covariance) {
            (*wire.mutable_covariance()).add_value(item);
        }
    }
    *wire.mutable_pose() = encodePose(domain.pose);
    return wire;
}

::tl::expected<::rosa::geometry::Quaternion, TransportFailure> decodeQuaternion(
    const ::rosa::geometry::grpc::Quaternion& wire) {
    ::rosa::geometry::Quaternion decoded;
    decoded.w = wire.w();
    decoded.x = wire.x();
    decoded.y = wire.y();
    decoded.z = wire.z();
    return decoded;
}

::rosa::geometry::grpc::Quaternion encodeQuaternion(const ::rosa::geometry::Quaternion& domain) {
    ::rosa::geometry::grpc::Quaternion wire;
    wire.set_w(domain.w);
    wire.set_x(domain.x);
    wire.set_y(domain.y);
    wire.set_z(domain.z);
    return wire;
}

::tl::expected<::rosa::geometry::Twist, TransportFailure> decodeTwist(const ::rosa::geometry::grpc::Twist& wire) {
    ::rosa::geometry::Twist decoded;
    if (!wire.has_angular()) {
        return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field angular"));
    }
    auto angular_value = decodeVector3(wire.angular());
    if (!angular_value) {
        return ::tl::unexpected(decodeAt(angular_value.error(), "angular"));
    }
    decoded.angular = ::std::move(*angular_value);
    if (!wire.has_linear()) {
        return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field linear"));
    }
    auto linear_value = decodeVector3(wire.linear());
    if (!linear_value) {
        return ::tl::unexpected(decodeAt(linear_value.error(), "linear"));
    }
    decoded.linear = ::std::move(*linear_value);
    return decoded;
}

::rosa::geometry::grpc::Twist encodeTwist(const ::rosa::geometry::Twist& domain) {
    ::rosa::geometry::grpc::Twist wire;
    *wire.mutable_angular() = encodeVector3(domain.angular);
    *wire.mutable_linear() = encodeVector3(domain.linear);
    return wire;
}

::tl::expected<::rosa::geometry::TwistWithCovariance, TransportFailure> decodeTwistWithCovariance(
    const ::rosa::geometry::grpc::TwistWithCovariance& wire) {
    ::rosa::geometry::TwistWithCovariance decoded;
    if (wire.has_covariance()) {
        {
            ::std::vector<double> collected;
            for (const auto& element : wire.covariance().value()) {
                collected.push_back(element);
            }
            decoded.covariance = ::std::move(collected);
        }
    }
    if (!wire.has_twist()) {
        return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field twist"));
    }
    auto twist_value = decodeTwist(wire.twist());
    if (!twist_value) {
        return ::tl::unexpected(decodeAt(twist_value.error(), "twist"));
    }
    decoded.twist = ::std::move(*twist_value);
    return decoded;
}

::rosa::geometry::grpc::TwistWithCovariance encodeTwistWithCovariance(
    const ::rosa::geometry::TwistWithCovariance& domain) {
    ::rosa::geometry::grpc::TwistWithCovariance wire;
    if (domain.covariance) {
        wire.mutable_covariance();
        for (const auto& item : *domain.covariance) {
            (*wire.mutable_covariance()).add_value(item);
        }
    }
    *wire.mutable_twist() = encodeTwist(domain.twist);
    return wire;
}

::tl::expected<::rosa::geometry::Vector3, TransportFailure> decodeVector3(const ::rosa::geometry::grpc::Vector3& wire) {
    ::rosa::geometry::Vector3 decoded;
    decoded.x = wire.x();
    decoded.y = wire.y();
    decoded.z = wire.z();
    return decoded;
}

::rosa::geometry::grpc::Vector3 encodeVector3(const ::rosa::geometry::Vector3& domain) {
    ::rosa::geometry::grpc::Vector3 wire;
    wire.set_x(domain.x);
    wire.set_y(domain.y);
    wire.set_z(domain.z);
    return wire;
}

} // namespace detail
} // namespace rosa::geometry
