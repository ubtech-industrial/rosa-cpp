#pragma once

#include <stdint.h>
#include <unistd.h>

#include <atomic>
#include <chrono>
#include <string>
#include <string_view>
#include <tl/expected.hpp>
#include <type_traits>

#include "rosa/direct/Values.h"
#include "rosa/hardware/direct/Joint.h"
#include "rosa/hardware/direct/detail/JointSelection.h"

// Wire schema of the iceoryx2 direct hardware binding. Both ends must be built
// from the same revision. Optional diagnostics reuse existing transport
// metadata and never add fields to requests, responses or data streams.
namespace rosa::hardware::direct::detail {

// Binding metadata is explicit and independent of the IPC locator spelling.
struct RpcMethodDescriptor {
    std::string_view wireName;
    std::string_view name;
    constexpr operator std::string_view() const noexcept {
        return wireName;
    }
};
inline constexpr RpcMethodDescriptor kJointSetTargets{"set-targets", "SetTargets"};
inline constexpr RpcMethodDescriptor kJointGetJointIds{"get-joint-ids", "GetJointIds"};
inline constexpr RpcMethodDescriptor kJointEnable{"enable", "Enable"};
inline constexpr RpcMethodDescriptor kJointDisable{"disable", "Disable"};

inline constexpr std::string_view kSessionPrefix = "rosa/direct/v1/session/";
inline constexpr std::string_view kJointPrefix = "rosa/direct/v1/joint/";

inline std::string jointName(const std::string& deviceId, std::string_view leaf) {
    return std::string(kJointPrefix) + deviceId + "/" + std::string(leaf);
}
// One publish-subscribe stream per observe method and one request-response
// service per call, named after the method; every request of a device shares
// one readiness event.
inline std::string jointStatesName(const std::string& deviceId) {
    return jointName(deviceId, "states");
}
inline std::string jointStatusesName(const std::string& deviceId) {
    return jointName(deviceId, "statuses");
}
inline std::string jointSetTargetsName(const std::string& deviceId) {
    return jointName(deviceId, kJointSetTargets.wireName);
}
inline std::string jointGetJointIdsName(const std::string& deviceId) {
    return jointName(deviceId, kJointGetJointIds.wireName);
}
inline std::string jointEnableName(const std::string& deviceId) {
    return jointName(deviceId, kJointEnable.wireName);
}
inline std::string jointDisableName(const std::string& deviceId) {
    return jointName(deviceId, kJointDisable.wireName);
}
inline std::string jointRequestsReadyName(const std::string& deviceId) {
    return jointName(deviceId, "requests/ready");
}
inline constexpr std::string_view kCameraPrefix = "rosa/direct/v1/camera/";
inline std::string cameraName(std::string_view cameraId, std::string_view leaf) {
    return std::string(kCameraPrefix) + std::string(cameraId) + "/" + std::string(leaf);
}
inline std::string cameraStreamName(std::string_view cameraId, std::string_view streamId, std::string_view leaf) {
    return cameraName(cameraId, "streams/" + std::string(streamId) + "/" + std::string(leaf));
}
// Per camera: the device description, status, every request-response method
// and the shared request readiness event; per stream: frames, settings and
// calibration.
inline constexpr std::string_view kCameraInfo = "info";
// Only a running host writes it, so it also marks the cameras that are there.
inline std::string cameraInfoName(std::string_view cameraId) {
    return cameraName(cameraId, kCameraInfo);
}
inline std::string cameraStatusName(std::string_view cameraId) {
    return cameraName(cameraId, "status");
}
inline std::string cameraRequestsReadyName(std::string_view cameraId) {
    return cameraName(cameraId, "requests/ready");
}
inline std::string cameraFramesName(std::string_view cameraId, std::string_view streamId) {
    return cameraStreamName(cameraId, streamId, "frames");
}
inline std::string cameraSettingsName(std::string_view cameraId, std::string_view streamId) {
    return cameraStreamName(cameraId, streamId, "settings");
}
inline std::string cameraCalibrationName(std::string_view cameraId, std::string_view streamId) {
    return cameraStreamName(cameraId, streamId, "calibration");
}
inline constexpr RpcMethodDescriptor kCameraOpen{"open", "Open"};
inline constexpr RpcMethodDescriptor kCameraClose{"close", "Close"};
inline constexpr RpcMethodDescriptor kCameraStartStreams{"start-streams", "StartStreams"};
inline constexpr RpcMethodDescriptor kCameraStopStreams{"stop-streams", "StopStreams"};
inline constexpr RpcMethodDescriptor kCameraStopAllStreams{"stop-all-streams", "StopAllStreams"};
inline constexpr RpcMethodDescriptor kCameraListSupportedStreamProfiles{"list-supported-stream-profiles",
                                                                        "ListSupportedStreamProfiles"};
inline constexpr RpcMethodDescriptor kCameraGetStreamProfile{"get-stream-profile", "GetStreamProfile"};
inline constexpr RpcMethodDescriptor kCameraSetStreamProfile{"set-stream-profile", "SetStreamProfile"};
inline constexpr RpcMethodDescriptor kCameraSetStreamSettings{"set-stream-settings", "SetStreamSettings"};
inline constexpr RpcMethodDescriptor kCameraListCalibrations{"list-calibrations", "ListCalibrations"};
inline constexpr RpcMethodDescriptor kCameraSetCalibration{"set-calibration", "SetCalibration"};
// The single chassis: its description, status, odometry, every
// request-response method and the shared request readiness event. Only a
// running host writes the info stream, so it also marks the chassis as there.
inline constexpr std::string_view kChassisPrefix = "rosa/direct/v1/chassis/";
inline std::string chassisName(std::string_view leaf) {
    return std::string(kChassisPrefix) + std::string(leaf);
}
inline constexpr std::string_view kChassisInfo = "info";
inline constexpr std::string_view kChassisStatus = "status";
inline constexpr std::string_view kChassisOdometry = "odometry";
inline constexpr std::string_view kChassisRequestsReady = "requests/ready";
inline constexpr RpcMethodDescriptor kChassisDrive{"drive", "Drive"};
inline constexpr RpcMethodDescriptor kChassisStop{"stop", "Stop"};
inline constexpr RpcMethodDescriptor kChassisEnterFreeDrive{"enter-free-drive", "EnterFreeDrive"};
inline constexpr RpcMethodDescriptor kChassisPark{"park", "Park"};
inline constexpr RpcMethodDescriptor kChassisEstop{"estop", "Estop"};
inline constexpr RpcMethodDescriptor kChassisResetEstop{"reset-estop", "ResetEstop"};
inline constexpr RpcMethodDescriptor kChassisResetOdometry{"reset-odometry", "ResetOdometry"};
// Per 2D lidar and per IMU: the description (whose writer marks the sensor as
// there), status, the sample stream, every request-response method and the
// shared request readiness event.
inline constexpr std::string_view kSensorInfo = "info";
inline constexpr std::string_view kSensorStatus = "status";
inline constexpr std::string_view kSensorRequestsReady = "requests/ready";
inline constexpr std::string_view kLidar2DPrefix = "rosa/direct/v1/lidar2d/";
inline constexpr std::string_view kImuPrefix = "rosa/direct/v1/imu/";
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
inline constexpr RpcMethodDescriptor kLidar2DStartScanning{"start-scanning", "StartScanning"};
inline constexpr RpcMethodDescriptor kLidar2DStopScanning{"stop-scanning", "StopScanning"};
inline constexpr RpcMethodDescriptor kLidar2DSetScanFrequency{"set-scan-frequency", "SetScanFrequency"};
inline constexpr std::string_view kImuMeasurements = "measurements";
inline constexpr RpcMethodDescriptor kImuCalibrateZeroBias{"calibrate-zero-bias", "CalibrateZeroBias"};
inline std::string readyName(const std::string& serviceName) {
    return serviceName + "/ready";
}
// A process-unique name for one proxy's persistent reply event.
inline std::string sessionReplyName() {
    static std::atomic<uint64_t> sequence{0};
    const auto now = std::chrono::steady_clock::now().time_since_epoch().count();
    return std::string(kSessionPrefix) + std::to_string(::getpid()) + "/" + std::to_string(now) + "/" +
           std::to_string(++sequence) + "/reply";
}

// Carried by every request.
struct RequestHeader {
    ::rosa::direct::InplaceString<128> replyReady{};
    // steady_clock nanoseconds (CLOCK_MONOTONIC, shared on the board). The
    // host answers kDeadlineExceeded instead of acting once it has passed.
    int64_t deadlineNs{};
};
inline int64_t steadyNanos(std::chrono::steady_clock::time_point time) noexcept {
    return std::chrono::duration_cast<std::chrono::nanoseconds>(time.time_since_epoch()).count();
}
// Methods without arguments (get-joint-ids, the camera's open and others).
struct NoArguments {
    uint8_t unused{};
};
// enable and disable take joint ids; empty means every joint.
using JointIds = ::rosa::direct::InplaceVector<JointId, kMaxJoints>;
// The answer of every method that returns nothing. This layout includes bounded
// diagnostics; all hosts and proxies using Reply must be rebuilt together.
inline constexpr size_t kMaxReplyMessageLength = 512;
struct Reply {
    uint8_t accepted{};
    uint8_t hasDomainError{};
    int32_t domainError{};
    int32_t transportError{};
    int32_t code{};
    ::rosa::direct::InplaceString<kMaxReplyMessageLength> message{};
};
struct JointIdsReply {
    int32_t transportError{};
    JointIds jointIds{};
};
static_assert(std::is_trivially_copyable<JointStateGroup>::value, "wire type");
static_assert(std::is_trivially_copyable<JointTarget>::value, "wire type");
static_assert(std::is_trivially_copyable<JointStatusGroup>::value, "wire type");
static_assert(std::is_trivially_copyable<RequestHeader>::value, "wire type");
static_assert(std::is_trivially_copyable<NoArguments>::value, "wire type");
static_assert(std::is_trivially_copyable<JointIds>::value, "wire type");
static_assert(std::is_trivially_copyable<Reply>::value, "wire type");
static_assert(std::is_trivially_copyable<JointIdsReply>::value, "wire type");

inline TransportError transportReason(const Failure<TransportError>& failure) noexcept {
    auto reason = failure.getIf<TransportError>();
    return reason ? reason->get() : TransportError::kUnknown;
}

// Bounded diagnostics never abort on long messages. Leave room for an explicit
// marker and avoid cutting a valid UTF-8 character in the middle.
inline void setReplyMessage(Reply& reply, std::string_view message) {
    constexpr std::string_view suffix = " [truncated]";
    if (message.size() <= kMaxReplyMessageLength) {
        (void)reply.message.assign(message);
        return;
    }
    size_t count = kMaxReplyMessageLength - suffix.size();
    while (count > 0 && (static_cast<unsigned char>(message[count]) & 0xC0) == 0x80)
        --count;
    (void)reply.message.assign(std::string(message.substr(0, count)) + std::string(suffix));
}

// Writes a domain or transport failure into a reply.
template <class Domain>
void fail(Reply& reply, const Failure<Domain, TransportError>& reason) {
    reply = Reply{};
    reply.code = reason.code();
    setReplyMessage(reply, reason.message());
    if (auto domain = reason.template getIf<Domain>()) {
        reply.hasDomainError = 1;
        reply.domainError = static_cast<int32_t>(domain->get());
    } else if (auto transport = reason.template getIf<TransportError>()) {
        reply.transportError = static_cast<int32_t>(transport->get());
    } else {
        reply.transportError = static_cast<int32_t>(TransportError::kUnknown);
    }
}
inline void fail(Reply& reply, const Failure<TransportError>& reason) {
    reply = Reply{};
    reply.code = reason.code();
    setReplyMessage(reply, reason.message());
    reply.transportError = static_cast<int32_t>(transportReason(reason));
}

// The generated toString names every defined enumerator, so a value it does not
// know came from a peer built from another revision or from corruption.
template <class Domain>
bool knownDomain(int32_t value) noexcept {
    return value >= 0 && !toString(static_cast<Domain>(value)).empty();
}
// A failed reply must name its transport reason. Hosts never send kCancelled,
// so a zeroed field means the reply names no failure at all.
inline bool knownTransportFailure(int32_t value) noexcept {
    return value > static_cast<int32_t>(TransportError::kCancelled) &&
           value <= static_cast<int32_t>(TransportError::kUnauthenticated);
}
inline TransportError replyTransportError(int32_t value) noexcept {
    return knownTransportFailure(value) ? static_cast<TransportError>(value) : TransportError::kInvalidArgument;
}

// The failure a rejected Reply names; a malformed one is kInvalidArgument.
template <class Domain>
Failure<Domain, TransportError> fromReply(const Reply& reply) {
    if (reply.hasDomainError) {
        if (!knownDomain<Domain>(reply.domainError))
            return Failure<Domain, TransportError>(TransportError::kInvalidArgument);
        return Failure<Domain, TransportError>(static_cast<Domain>(reply.domainError), reply.code,
                                               std::string(reply.message.view()));
    }
    return Failure<Domain, TransportError>(replyTransportError(reply.transportError), reply.code,
                                           std::string(reply.message.view()));
}
// The outcome of a Reply for a method with domain errors.
template <class Domain>
::tl::expected<void, Failure<Domain, TransportError>> resultOf(const Reply& reply) {
    if (reply.accepted)
        return {};
    return ::tl::make_unexpected(fromReply<Domain>(reply));
}
// The outcome of a Reply for a method without domain errors.
inline ::tl::expected<void, Failure<TransportError>> resultOf(const Reply& reply) {
    if (reply.accepted)
        return {};
    if (reply.hasDomainError)
        return ::tl::make_unexpected(Failure<TransportError>(TransportError::kInvalidArgument));
    return ::tl::make_unexpected(Failure<TransportError>(replyTransportError(reply.transportError), reply.code,
                                                         std::string(reply.message.view())));
}

// Checked by the request call before a reply is used; replies with values
// are checked again when converted.
inline bool wellFormed(const Reply& reply) noexcept {
    return reply.accepted <= 1 && reply.hasDomainError <= 1 && reply.message.valid();
}
inline bool wellFormed(const JointIdsReply& reply) noexcept {
    return reply.jointIds.valid();
}

} // namespace rosa::hardware::direct::detail
