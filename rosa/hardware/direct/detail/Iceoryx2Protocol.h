#pragma once

#include <stdint.h>

#include <chrono>
#include <string>
#include <string_view>
#include <tl/expected.hpp>
#include <tl/optional.hpp>
#include <type_traits>

#include "rosa/direct/Layout.h"
#include "rosa/direct/Payload.h"
#include "rosa/hardware/direct/Joint.h"
#include "rosa/hardware/direct/detail/JointSelection.h"

// Wire schema of the native rosa::direct hardware v2 binding. Both ends must be
// built from the same revision. All prefixes are upgraded from v1 -> v2 to
// prevent silent SHM collisions with legacy endpoints.
namespace rosa::hardware::direct::detail {

struct RpcMethodDescriptor {
    std::string_view wireName;
    std::string_view name;
    constexpr operator std::string_view() const noexcept {
        return wireName;
    }
};

// Joint v2 protocol
inline constexpr std::string_view kJointPrefix = "rosa/direct/v2/joint/";
inline constexpr RpcMethodDescriptor kJointSetTargets{"set-targets", "SetTargets"};
inline constexpr RpcMethodDescriptor kJointEnable{"enable", "Enable"};
inline constexpr RpcMethodDescriptor kJointDisable{"disable", "Disable"};
inline constexpr RpcMethodDescriptor kJointStopControlled{"stop-controlled", "StopControlled"};

inline std::string jointName(const std::string& deviceId, std::string_view leaf) {
    return std::string(kJointPrefix) + deviceId + "/" + std::string(leaf);
}
inline std::string jointInfoName(const std::string& deviceId) {
    return jointName(deviceId, "info");
}
inline std::string jointStatesName(const std::string& deviceId) {
    return jointName(deviceId, "states");
}
inline std::string jointSetTargetsName(const std::string& deviceId) {
    return jointName(deviceId, kJointSetTargets.wireName);
}
inline std::string jointEnableName(const std::string& deviceId) {
    return jointName(deviceId, kJointEnable.wireName);
}
inline std::string jointDisableName(const std::string& deviceId) {
    return jointName(deviceId, kJointDisable.wireName);
}
inline std::string jointStopControlledName(const std::string& deviceId) {
    return jointName(deviceId, kJointStopControlled.wireName);
}

// Camera v2 protocol
inline constexpr std::string_view kCameraPrefix = "rosa/direct/v2/camera/";
inline std::string cameraName(std::string_view cameraId, std::string_view leaf) {
    return std::string(kCameraPrefix) + std::string(cameraId) + "/" + std::string(leaf);
}
inline std::string cameraStreamName(std::string_view cameraId, std::string_view streamId, std::string_view leaf) {
    return cameraName(cameraId, "streams/" + std::string(streamId) + "/" + std::string(leaf));
}
inline constexpr std::string_view kCameraInfo = "info";
inline std::string cameraInfoName(std::string_view cameraId) {
    return cameraName(cameraId, kCameraInfo);
}
inline std::string cameraStatusName(std::string_view cameraId) {
    return cameraName(cameraId, "status");
}
inline std::string cameraCalibrationName(std::string_view cameraId) {
    return cameraName(cameraId, "calibration");
}
inline std::string cameraFramesName(std::string_view cameraId, std::string_view streamId) {
    return cameraStreamName(cameraId, streamId, "frames");
}
inline constexpr RpcMethodDescriptor kCameraQueryStreamProfile{"query-stream-profile", "QueryStreamProfile"};
inline constexpr RpcMethodDescriptor kCameraSetStreamProfile{"set-stream-profile", "SetStreamProfile"};
inline constexpr RpcMethodDescriptor kCameraUpsertLease{"upsert-lease", "UpsertLease"};

// Chassis v2 protocol
inline constexpr std::string_view kChassisPrefix = "rosa/direct/v2/chassis/";
inline std::string chassisName(std::string_view leaf) {
    return std::string(kChassisPrefix) + std::string(leaf);
}
inline constexpr std::string_view kChassisInfo = "info";
inline constexpr std::string_view kChassisStatus = "status";
inline constexpr std::string_view kChassisOdometry = "odometry";
inline constexpr RpcMethodDescriptor kChassisDrive{"drive", "Drive"};
inline constexpr RpcMethodDescriptor kChassisStopControlled{"stop-controlled", "StopControlled"};
inline constexpr RpcMethodDescriptor kChassisSetDriveMode{"set-drive-mode", "SetDriveMode"};
inline constexpr RpcMethodDescriptor kChassisResetOdometry{"reset-odometry", "ResetOdometry"};

// Lidar2D & Imu v2 protocols
inline constexpr std::string_view kSensorInfo = "info";
inline constexpr std::string_view kSensorStatus = "status";
inline constexpr std::string_view kLidar2DPrefix = "rosa/direct/v2/lidar2d/";
inline constexpr std::string_view kImuPrefix = "rosa/direct/v2/imu/";
inline std::string sensorName(std::string_view prefix, std::string_view sensorId, std::string_view leaf) {
    return std::string(prefix) + std::string(sensorId) + "/" + std::string(leaf);
}
inline std::string lidar2dName(std::string_view sensorId, std::string_view leaf) {
    return sensorName(kLidar2DPrefix, sensorId, leaf);
}
inline std::string imuName(std::string_view sensorId, std::string_view leaf) {
    return sensorName(kImuPrefix, sensorId, leaf);
}
inline constexpr std::string_view kLidar2DScans = "scans";
inline constexpr RpcMethodDescriptor kLidar2DSetScanFrequency{"set-scan-frequency", "SetScanFrequency"};
inline constexpr std::string_view kImuMeasurements = "measurements";

// Shared RPC wire payloads
struct NoArguments {
    uint8_t unused{};
};
using JointIds = ::rosa::direct::InlineVector<JointId, kMaxJoints>;

// Framed header for zero-copy setTargets RPC carrying optional watchdog timeout.
struct JointTargetsHeader {
    ::rosa::direct::InlineOptional<int64_t> watchdogTimeoutNs{};
};

struct JointDescriptorWire {
    JointId jointId{};
    JointType jointType{};
    uint8_t supportedModesMask{};
    ::rosa::direct::InlineOptional<JointPositionLimits> positionLimits{};
    double maxVelocity{};
    double maxEffort{};
};
struct JointGroupDescriptorWire {
    JointGroupId groupId{};
    int64_t defaultWatchdogTimeoutNs{};
    ::rosa::direct::InlineVector<uint8_t, kMaxJoints> memberIndices{};
};
struct JointServiceInfoWire {
    JointServiceInfoWire() noexcept {
    }
    ::rosa::direct::InlineVector<JointDescriptorWire, kMaxJoints> joints{};
    ::rosa::direct::InlineVector<JointGroupDescriptorWire, kMaxJointGroups> groups{};
};

inline constexpr size_t kMaxReplyMessageLength = 512;
struct Reply {
    uint8_t accepted{};
    uint8_t hasDomainError{};
    int32_t domainError{};
    int32_t transportError{};
    int32_t code{};
    ::rosa::direct::InlineString<kMaxReplyMessageLength> message{};
};

static_assert(std::is_trivially_copyable<JointStateGroup>::value, "wire type");
static_assert(std::is_trivially_copyable<JointTarget>::value, "wire type");
static_assert(std::is_trivially_copyable<JointTargetsHeader>::value, "wire type");
static_assert(std::is_trivially_copyable<JointDescriptorWire>::value, "wire type");
static_assert(std::is_trivially_copyable<JointGroupDescriptorWire>::value, "wire type");
static_assert(std::is_trivially_copyable<JointServiceInfoWire>::value, "wire type");
static_assert(std::is_trivially_copyable<NoArguments>::value, "wire type");
static_assert(std::is_trivially_copyable<JointIds>::value, "wire type");
static_assert(std::is_trivially_copyable<Reply>::value, "wire type");

inline ::rosa::remote::TransportError transportReason(
    const ::rosa::ErrorInfo<::rosa::remote::TransportError>& failure) noexcept {
    auto reason = failure.getIf<::rosa::remote::TransportError>();
    return reason ? *reason : ::rosa::remote::TransportError::kUnknown;
}

inline void setReplyMessage(Reply& reply, std::string_view message) {
    constexpr std::string_view suffix = " [truncated]";
    if (message.size() <= kMaxReplyMessageLength) {
        (void)reply.message.tryAssign(message);
        return;
    }
    size_t count = kMaxReplyMessageLength - suffix.size();
    while (count > 0 && (static_cast<unsigned char>(message[count]) & 0xC0) == 0x80)
        --count;
    (void)reply.message.tryAssign(std::string(message.substr(0, count)) + std::string(suffix));
}

template <class Domain>
void fail(Reply& reply, const ::rosa::ErrorInfo<::rosa::ErrorSet<Domain, ::rosa::remote::TransportError>>& reason) {
    reply = Reply{};
    reply.code = reason.code();
    setReplyMessage(reply, reason.message());
    if (auto domain = reason.template getIf<Domain>()) {
        reply.hasDomainError = 1;
        reply.domainError = static_cast<int32_t>(*domain);
    } else if (auto transport = reason.template getIf<::rosa::remote::TransportError>()) {
        reply.transportError = static_cast<int32_t>(*transport);
    } else {
        reply.transportError = static_cast<int32_t>(::rosa::remote::TransportError::kUnknown);
    }
}
inline void fail(Reply& reply, const ::rosa::ErrorInfo<::rosa::remote::TransportError>& reason) {
    reply = Reply{};
    reply.code = reason.code();
    setReplyMessage(reply, reason.message());
    reply.transportError = static_cast<int32_t>(transportReason(reason));
}

template <class Domain>
bool knownDomain(int32_t value) noexcept {
    return value >= 0 && !toString(static_cast<Domain>(value)).empty();
}
inline bool knownTransportFailure(int32_t value) noexcept {
    return value >= static_cast<int32_t>(::rosa::remote::TransportError::kTimeout) &&
           value <= static_cast<int32_t>(::rosa::remote::TransportError::kDispatchFailure);
}
inline ::rosa::remote::TransportError replyTransportError(int32_t value) noexcept {
    return knownTransportFailure(value) ? static_cast<::rosa::remote::TransportError>(value)
                                        : ::rosa::remote::TransportError::kProtocol;
}

template <class Domain>
::rosa::ErrorInfo<::rosa::ErrorSet<Domain, ::rosa::remote::TransportError>> fromReply(const Reply& reply) {
    using Mapped = ::rosa::ErrorInfo<::rosa::ErrorSet<Domain, ::rosa::remote::TransportError>>;
    if (reply.hasDomainError) {
        if (!knownDomain<Domain>(reply.domainError))
            return Mapped(::rosa::remote::TransportError::kProtocol);
        return Mapped(static_cast<Domain>(reply.domainError), reply.code, std::string(reply.message.view()));
    }
    return Mapped(replyTransportError(reply.transportError), reply.code, std::string(reply.message.view()));
}
template <class Domain>
::tl::expected<void, ::rosa::ErrorInfo<::rosa::ErrorSet<Domain, ::rosa::remote::TransportError>>> resultOf(
    const Reply& reply) {
    if (reply.accepted)
        return {};
    return ::tl::make_unexpected(fromReply<Domain>(reply));
}
inline ::tl::expected<void, ::rosa::ErrorInfo<::rosa::remote::TransportError>> resultOf(const Reply& reply) {
    using FailureType = ::rosa::ErrorInfo<::rosa::remote::TransportError>;
    if (reply.accepted)
        return {};
    if (reply.hasDomainError)
        return ::tl::make_unexpected(FailureType(::rosa::remote::TransportError::kProtocol));
    return ::tl::make_unexpected(
        FailureType(replyTransportError(reply.transportError), reply.code, std::string(reply.message.view())));
}

inline bool wellFormed(const Reply& reply) noexcept {
    return reply.accepted <= 1 && reply.hasDomainError <= 1 && reply.message.isValid();
}

} // namespace rosa::hardware::direct::detail

namespace rosa::direct {
template <>
struct LayoutTraits<::rosa::hardware::direct::detail::NoArguments> {
    static constexpr uint64_t id = 0x524f534100170001ULL;
};
template <>
struct LayoutTraits<::rosa::hardware::direct::detail::Reply> {
    static constexpr uint64_t id = 0x524f534100170002ULL;
};
template <>
struct LayoutTraits<::rosa::hardware::direct::detail::JointTargetsHeader> {
    static constexpr uint64_t id = 0x524f534100170003ULL;
};
template <>
struct LayoutTraits<::rosa::hardware::direct::detail::JointDescriptorWire> {
    static constexpr uint64_t id = 0x524f534100170004ULL;
};
template <>
struct LayoutTraits<::rosa::hardware::direct::detail::JointGroupDescriptorWire> {
    static constexpr uint64_t id = 0x524f534100170005ULL;
};
template <>
struct LayoutTraits<::rosa::hardware::direct::detail::JointServiceInfoWire> {
    static constexpr uint64_t id = 0x524f534100170006ULL;
};
} // namespace rosa::direct
