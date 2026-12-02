// ts2x-generated: DO NOT EDIT.
#pragma once

#include <rosa/ErrorHandling.h>
#include <rosa/Types.h>
#include <stddef.h>
#include <stdint.h>

#include <stdexcept>
#include <string>
#include <tl/expected.hpp>
#include <tl/optional.hpp>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

#include "rosa/geometry/GeometryTypes.h"
#include "rosa/geometry/grpc/geometry.pb.h"
namespace rosa::geometry {
namespace detail {

// The error a frame the Domain cannot represent reports.  It is a
// transport fault rather than a caller-visible reason.
using TransportFailure = ::rosa::Failure<::rosa::TransportError>;

::tl::expected<::rosa::geometry::Point, TransportFailure> decodePoint(const ::rosa::geometry::grpc::Point& wire);
::rosa::geometry::grpc::Point encodePoint(const ::rosa::geometry::Point& domain);

::tl::expected<::rosa::geometry::Pose, TransportFailure> decodePose(const ::rosa::geometry::grpc::Pose& wire);
::rosa::geometry::grpc::Pose encodePose(const ::rosa::geometry::Pose& domain);

::tl::expected<::rosa::geometry::PoseWithCovariance, TransportFailure> decodePoseWithCovariance(
    const ::rosa::geometry::grpc::PoseWithCovariance& wire);
::rosa::geometry::grpc::PoseWithCovariance encodePoseWithCovariance(const ::rosa::geometry::PoseWithCovariance& domain);

::tl::expected<::rosa::geometry::Quaternion, TransportFailure> decodeQuaternion(
    const ::rosa::geometry::grpc::Quaternion& wire);
::rosa::geometry::grpc::Quaternion encodeQuaternion(const ::rosa::geometry::Quaternion& domain);

::tl::expected<::rosa::geometry::Twist, TransportFailure> decodeTwist(const ::rosa::geometry::grpc::Twist& wire);
::rosa::geometry::grpc::Twist encodeTwist(const ::rosa::geometry::Twist& domain);

::tl::expected<::rosa::geometry::TwistWithCovariance, TransportFailure> decodeTwistWithCovariance(
    const ::rosa::geometry::grpc::TwistWithCovariance& wire);
::rosa::geometry::grpc::TwistWithCovariance encodeTwistWithCovariance(
    const ::rosa::geometry::TwistWithCovariance& domain);

::tl::expected<::rosa::geometry::Vector3, TransportFailure> decodeVector3(const ::rosa::geometry::grpc::Vector3& wire);
::rosa::geometry::grpc::Vector3 encodeVector3(const ::rosa::geometry::Vector3& domain);

inline TransportFailure decodeAt(const TransportFailure& failure, const ::std::string& path) {
    return failure.visit(
        [&](const auto& reason) { return TransportFailure(reason, failure.code(), path + ": " + failure.message()); });
}

// Maps one wire enum onto its Domain enum.
//
// A transport numeric value is *not* a ts2x ordinal, so the mapping
// names each member; the guard only decides whether the wire enum
// declares the value at all.
template <typename WireEnum, typename IsKnown, typename Convert>
auto decodeEnumChecked(WireEnum value, IsKnown is_known, Convert convert)
    -> ::tl::expected<decltype(convert(value)), TransportFailure> {
    if (!is_known(value)) {
        return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "unknown enum value"));
    }
    return convert(value);
}

// Collects one decoded map entry per wire entry.
//
// A repeated wire entry encodes a Domain map, which cannot hold one key
// twice, so a repeated key is a malformed frame rather than a
// last-writer-wins overwrite.
template <typename Key, typename Value, typename Range, typename DecodeKey, typename DecodeValue>
::tl::expected<::std::unordered_map<Key, Value>, TransportFailure> decodeMapChecked(const Range& entries,
                                                                                    DecodeKey decodeKey,
                                                                                    DecodeValue decodeValue) {
    ::std::unordered_map<Key, Value> decoded;
    size_t index = 0;
    for (const auto& entry : entries) {
        index = decoded.size();
        auto key = decodeKey(entry.key());
        if (!key)
            return ::tl::unexpected(decodeAt(key.error(), "[" + ::std::to_string(index) + "].key"));
        auto value = decodeValue(entry.value());
        if (!value)
            return ::tl::unexpected(decodeAt(value.error(), "[" + ::std::to_string(index) + "].value"));
        if (!decoded.emplace(::std::move(*key), ::std::move(*value)).second) {
            return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "duplicate map key"));
        }
    }
    return decoded;
}

// Collects one decoded set element per wire element.
//
// A repeated wire field encodes a Domain set, so a repeated element
// is rejected rather than silently discarded.
template <typename Value, typename Range, typename Decode>
::tl::expected<::std::unordered_set<Value>, TransportFailure> decodeSetChecked(const Range& values, Decode decode) {
    ::std::unordered_set<Value> decoded;
    for (const auto& encoded : values) {
        auto value = decode(encoded);
        if (!value) {
            return ::tl::unexpected(value.error());
        }
        if (!decoded.insert(::std::move(*value)).second) {
            return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "duplicate set value"));
        }
    }
    return decoded;
}

// Re-raises a transport-level decode failure on a method's own channel.
//
// The guard reports the fixed transport category while a method declares
// the error enums it can carry, so the category is carried across rather
// than cast onto a Domain ordinal.
template <typename Failure>
Failure as_failure(const TransportFailure& failure) {
    return failure.visit([&](const auto& reason) { return Failure(reason, failure.code(), failure.message()); });
}

// Maps one transport status onto its stable Domain category.
//
// The switch is deliberate: a transport numeric status is *not* a ts2x
// ordinal, so the categories are named one by one instead of being
// derived from the number.  The raw status and message ride along in
// `code` and `message` so nothing the transport said is lost.
inline TransportFailure map_transport_status(int raw_status, ::std::string raw_message) {
    ::rosa::TransportError reason = ::rosa::TransportError::kUnknown;
    switch (raw_status) {
    case 1:
        reason = ::rosa::TransportError::kCancelled;
        break;
    case 2:
        reason = ::rosa::TransportError::kUnknown;
        break;
    case 3:
        reason = ::rosa::TransportError::kInvalidArgument;
        break;
    case 4:
        reason = ::rosa::TransportError::kDeadlineExceeded;
        break;
    case 5:
        reason = ::rosa::TransportError::kNotFound;
        break;
    case 6:
        reason = ::rosa::TransportError::kAlreadyExists;
        break;
    case 7:
        reason = ::rosa::TransportError::kPermissionDenied;
        break;
    case 8:
        reason = ::rosa::TransportError::kResourceExhausted;
        break;
    case 9:
        reason = ::rosa::TransportError::kFailedPrecondition;
        break;
    case 10:
        reason = ::rosa::TransportError::kAborted;
        break;
    case 11:
        reason = ::rosa::TransportError::kOutOfRange;
        break;
    case 12:
        reason = ::rosa::TransportError::kUnimplemented;
        break;
    case 13:
        reason = ::rosa::TransportError::kInternal;
        break;
    case 14:
        reason = ::rosa::TransportError::kUnavailable;
        break;
    case 16:
        reason = ::rosa::TransportError::kUnauthenticated;
        break;
    default:
        reason = ::rosa::TransportError::kUnknown;
        break;
    }
    return TransportFailure(reason, raw_status, ::std::move(raw_message));
}

// A wire `bytes` is a byte string and a Domain `Bytes` is a vector, so
// the two directions are named rather than reinterpreted.
inline ::std::vector<uint8_t> codec_bytes_from_wire(const ::std::string& wire) {
    return ::std::vector<uint8_t>(wire.begin(), wire.end());
}
inline ::std::string codec_bytes_to_wire(const ::std::vector<uint8_t>& domain) {
    return ::std::string(domain.begin(), domain.end());
}

} // namespace detail
} // namespace rosa::geometry
