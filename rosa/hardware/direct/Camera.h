#pragma once

#include <stddef.h>
#include <stdint.h>

#include <chrono>
#include <gsl/span>
#include <initializer_list>
#include <memory>
#include <string>
#include <string_view>
#include <tl/expected.hpp>
#include <tl/optional.hpp>
#include <vector>

#include "rosa/ErrorHandling.h"
#include "rosa/StateView.h"
#include "rosa/direct/Lease.h"
#include "rosa/direct/Reader.h"
#include "rosa/direct/Values.h"
#include "rosa/hardware/direct/Common.h"

// On-board cameras with frames kept in transport-owned memory end to end.
// Same vocabulary as rosa/hardware/Camera.h (the cross-board RPC contract),
// without depending on it: every call is synchronous, frames arrive as leases
// the camera wrote in place, the low-rate values are copied and the low-rate
// states are StateViews.
namespace rosa::hardware::direct {

namespace detail {
class CameraFrameBinder;
} // namespace detail

// Same names and values as in rosa/hardware/Camera.h; checked by the contract tests.
enum class CameraType {
    kMonocular = 0,
    kStereo = 1,
    kRgbd = 2,
    kStereoRgbd = 3,
    kTof = 4,
};
// Empty for a value that is not an enumerator.
inline constexpr std::string_view toString(CameraType value) noexcept {
    switch (value) {
    case CameraType::kMonocular:
        return "Monocular";
    case CameraType::kStereo:
        return "Stereo";
    case CameraType::kRgbd:
        return "Rgbd";
    case CameraType::kStereoRgbd:
        return "StereoRgbd";
    case CameraType::kTof:
        return "Tof";
    }
    return {};
}

enum class StreamType {
    kMonochrome = 0,
    kColor = 1,
    kDepth = 2,
    kInfrared = 3,
    kConfidence = 4,
};
inline constexpr std::string_view toString(StreamType value) noexcept {
    switch (value) {
    case StreamType::kMonochrome:
        return "Monochrome";
    case StreamType::kColor:
        return "Color";
    case StreamType::kDepth:
        return "Depth";
    case StreamType::kInfrared:
        return "Infrared";
    case StreamType::kConfidence:
        return "Confidence";
    }
    return {};
}

enum class Viewpoint {
    kCenter = 0,
    kLeft = 1,
    kRight = 2,
};
inline constexpr std::string_view toString(Viewpoint value) noexcept {
    switch (value) {
    case Viewpoint::kCenter:
        return "Center";
    case Viewpoint::kLeft:
        return "Left";
    case Viewpoint::kRight:
        return "Right";
    }
    return {};
}

enum class CameraControlError {
    kDeviceNotFound = 0,
    kDeviceDisconnected = 1,
    kPermissionDenied = 2,
    kDeviceBusy = 3,
    kHardwareFault = 4,
    kTimeout = 5,
};
inline constexpr std::string_view toString(CameraControlError value) noexcept {
    switch (value) {
    case CameraControlError::kDeviceNotFound:
        return "DeviceNotFound";
    case CameraControlError::kDeviceDisconnected:
        return "DeviceDisconnected";
    case CameraControlError::kPermissionDenied:
        return "PermissionDenied";
    case CameraControlError::kDeviceBusy:
        return "DeviceBusy";
    case CameraControlError::kHardwareFault:
        return "HardwareFault";
    case CameraControlError::kTimeout:
        return "Timeout";
    }
    return {};
}

enum class CameraState {
    kClosed = 0,
    kOpen = 1,
    kStreaming = 2,
    kFaulted = 3,
};
inline constexpr std::string_view toString(CameraState value) noexcept {
    switch (value) {
    case CameraState::kClosed:
        return "Closed";
    case CameraState::kOpen:
        return "Open";
    case CameraState::kStreaming:
        return "Streaming";
    case CameraState::kFaulted:
        return "Faulted";
    }
    return {};
}

enum class StreamControlError {
    kCameraNotOpen = 0,
    kStreamNotFound = 1,
    kStreamAlreadyActive = 2,
    kDeviceBusy = 3,
    kHardwareFault = 4,
};
inline constexpr std::string_view toString(StreamControlError value) noexcept {
    switch (value) {
    case StreamControlError::kCameraNotOpen:
        return "CameraNotOpen";
    case StreamControlError::kStreamNotFound:
        return "StreamNotFound";
    case StreamControlError::kStreamAlreadyActive:
        return "StreamAlreadyActive";
    case StreamControlError::kDeviceBusy:
        return "DeviceBusy";
    case StreamControlError::kHardwareFault:
        return "HardwareFault";
    }
    return {};
}

enum class CaptureError {
    kCameraNotOpen = 0,
    kStreamNotFound = 1,
    kStreamNotActive = 2,
    kTimeout = 3,
    kHardwareFault = 4,
};
inline constexpr std::string_view toString(CaptureError value) noexcept {
    switch (value) {
    case CaptureError::kCameraNotOpen:
        return "CameraNotOpen";
    case CaptureError::kStreamNotFound:
        return "StreamNotFound";
    case CaptureError::kStreamNotActive:
        return "StreamNotActive";
    case CaptureError::kTimeout:
        return "Timeout";
    case CaptureError::kHardwareFault:
        return "HardwareFault";
    }
    return {};
}

enum class StreamProfileError {
    kCameraNotOpen = 0,
    kStreamNotFound = 1,
    kStreamAlreadyActive = 2,
    kUnsupportedProfile = 3,
    kDeviceBusy = 4,
    kHardwareFault = 5,
};
inline constexpr std::string_view toString(StreamProfileError value) noexcept {
    switch (value) {
    case StreamProfileError::kCameraNotOpen:
        return "CameraNotOpen";
    case StreamProfileError::kStreamNotFound:
        return "StreamNotFound";
    case StreamProfileError::kStreamAlreadyActive:
        return "StreamAlreadyActive";
    case StreamProfileError::kUnsupportedProfile:
        return "UnsupportedProfile";
    case StreamProfileError::kDeviceBusy:
        return "DeviceBusy";
    case StreamProfileError::kHardwareFault:
        return "HardwareFault";
    }
    return {};
}

enum class StreamSettingsError {
    kCameraNotOpen = 0,
    kStreamNotFound = 1,
    kUnsupportedParameter = 2,
    kParameterOutOfRange = 3,
    kParameterConflict = 4,
    kHardwareFault = 5,
};
inline constexpr std::string_view toString(StreamSettingsError value) noexcept {
    switch (value) {
    case StreamSettingsError::kCameraNotOpen:
        return "CameraNotOpen";
    case StreamSettingsError::kStreamNotFound:
        return "StreamNotFound";
    case StreamSettingsError::kUnsupportedParameter:
        return "UnsupportedParameter";
    case StreamSettingsError::kParameterOutOfRange:
        return "ParameterOutOfRange";
    case StreamSettingsError::kParameterConflict:
        return "ParameterConflict";
    case StreamSettingsError::kHardwareFault:
        return "HardwareFault";
    }
    return {};
}

enum class CalibrationError {
    kCameraNotOpen = 0,
    kStreamNotFound = 1,
    kInvalidCalibrationData = 2,
    kPersistenceFailed = 3,
};
inline constexpr std::string_view toString(CalibrationError value) noexcept {
    switch (value) {
    case CalibrationError::kCameraNotOpen:
        return "CameraNotOpen";
    case CalibrationError::kStreamNotFound:
        return "StreamNotFound";
    case CalibrationError::kInvalidCalibrationData:
        return "InvalidCalibrationData";
    case CalibrationError::kPersistenceFailed:
        return "PersistenceFailed";
    }
    return {};
}

// Wall-clock time, as in the contract.
using CameraTimestamp = WallTimestamp;

// Transport limits. Camera and stream ids, frame ids and encodings longer than
// these (or kMaxTextLength), or more streams or profiles, are rejected when a
// camera is served.
inline constexpr size_t kMaxCameraIdLength = 48;
inline constexpr size_t kMaxStreamIdLength = 48;
inline constexpr size_t kMaxStreams = 8;
inline constexpr size_t kMaxStreamProfiles = 64;
inline constexpr size_t kMaxEncodingLength = 32;
inline constexpr size_t kMaxDistortionCoefficients = 16;
using StreamId = ::rosa::direct::InplaceString<kMaxStreamIdLength>;
using FrameEncoding = ::rosa::direct::InplaceString<kMaxEncodingLength>;

struct StreamDescriptor {
    std::string streamId{};
    StreamType type{};
    Viewpoint viewpoint{};
};

struct CameraDeviceInfo {
    std::string cameraId{};
    CameraType type{};
    ::tl::optional<std::string> vendor{};
    ::tl::optional<std::string> model{};
    std::vector<StreamDescriptor> supportedStreams{};
};

struct CameraStatus {
    std::string cameraId{};
    CameraTimestamp timestamp{};
    CameraState state{};
    // In the camera's stream order.
    std::vector<std::string> activeStreams{};
};

// One frame in transport memory. Readers get it as `const CameraFrame` through
// a Lease, so its pixels are read-only; the camera gets a mutable frame
// through a Loan and fills pixels and metadata in place. data() is bound by
// the transport to the payload and cannot be re-pointed. Not copyable: a copy
// would still point into shared memory. Keep or share a frame by moving its
// Lease (or a shared_ptr to it); copy the metadata and data() out to own it.
struct CameraFrame {
    StreamId streamId{};
    FrameId frameId{};
    CameraTimestamp timestamp{};
    uint32_t height{};
    uint32_t width{};
    FrameEncoding encoding{};
    bool isBigEndian{};
    uint32_t step{};

    CameraFrame() = default;
    CameraFrame(const CameraFrame&) = delete;
    CameraFrame& operator=(const CameraFrame&) = delete;

    gsl::span<const uint8_t> data() const noexcept {
        return data_;
    }
    gsl::span<uint8_t> data() noexcept {
        return data_;
    }
    // Stream id, height and width set, step >= width, encoding set, a flag
    // byte of 0 or 1, and height * step == data().size().
    bool valid() const noexcept;

   private:
    friend class detail::CameraFrameBinder;
    gsl::span<uint8_t> data_{};
};

struct StreamProfile {
    std::string streamId{};
    StreamType type{};
    Viewpoint viewpoint{};
    uint32_t width{};
    uint32_t height{};
    uint32_t frameRate{};
    std::string encoding{};
};

// A parameter without a value is one the stream does not support. Setting
// applies only the parameters given and keeps the others.
struct StreamSettings {
    std::string streamId{};
    ::tl::optional<bool> autoExposure{};
    ::tl::optional<uint32_t> exposureTimeUs{};
    ::tl::optional<double> gain{};
    ::tl::optional<bool> autoWhiteBalance{};
    ::tl::optional<uint32_t> whiteBalanceTemperature{};
};

struct RegionOfInterest {
    uint32_t xOffset{};
    uint32_t yOffset{};
    uint32_t height{};
    uint32_t width{};
    bool doRectify{};
};

// d holds up to kMaxDistortionCoefficients values; k and r hold 9 and p 12,
// row-major, as in sensor_msgs/CameraInfo.
struct CameraCalibration {
    std::string streamId{};
    std::string frameId{};
    CameraTimestamp timestamp{};
    uint32_t height{};
    uint32_t width{};
    std::string distortionModel{};
    std::vector<double> d{};
    std::vector<double> k{};
    std::vector<double> r{};
    std::vector<double> p{};
    uint32_t binningX{};
    uint32_t binningY{};
    RegionOfInterest roi{};
};

using CameraFailure = Failure<TransportError>;
using CameraControlResult = ::tl::expected<void, Failure<CameraControlError, TransportError>>;
using StreamControlResult = ::tl::expected<void, Failure<StreamControlError, TransportError>>;
using CaptureResult = ::tl::expected<::rosa::direct::Lease<CameraFrame>, Failure<CaptureError, TransportError>>;
using CapturesResult =
    ::tl::expected<std::vector<::rosa::direct::Lease<CameraFrame>>, Failure<CaptureError, TransportError>>;
using StreamProfileResult = ::tl::expected<void, Failure<StreamProfileError, TransportError>>;
using StreamSettingsResult = ::tl::expected<void, Failure<StreamSettingsError, TransportError>>;
using CalibrationResult = ::tl::expected<void, Failure<CalibrationError, TransportError>>;
// Low-rate states are copied: snapshot() is the latest value (stale with the
// reason while the camera is unreachable), observe() follows changes.
using CameraStatusView = ::rosa::StateView<CameraStatus, ::rosa::Issue<TransportError>>;
using StreamSettingsView = ::rosa::StateView<StreamSettings, ::rosa::Issue<TransportError>>;
using CameraCalibrationView = ::rosa::StateView<CameraCalibration, ::rosa::Issue<TransportError>>;

// How long captureFrame waits for the stream's next frame by default.
inline constexpr std::chrono::nanoseconds kDefaultCaptureTimeout = std::chrono::seconds(1);

// The on-board cameras. Thread-safe; the calls that change a camera are
// serialized per camera. Readers, leases and views stay valid after the
// service is destroyed.
//
// An empty or overlong camera id fails with kInvalidArgument. A camera that is
// not there makes getDeviceInfo return nullopt, open fail with kDeviceNotFound
// and every other call fail with a transport error. An unknown stream fails
// with the method's kStreamNotFound when it has one, else kNotFound;
// getStreamProfile returns nullopt for it.
class CameraService {
   protected:
    CameraService() = default;

   public:
    using FailureType = CameraFailure;
    CameraService(const CameraService&) = delete;
    CameraService& operator=(const CameraService&) = delete;
    CameraService(CameraService&&) = delete;
    CameraService& operator=(CameraService&&) = delete;
    virtual ~CameraService() = default;

    virtual ::tl::expected<std::vector<CameraDeviceInfo>, FailureType> listCameras() = 0;
    virtual ::tl::expected<std::vector<std::string>, FailureType> listCameraIds() = 0;
    virtual ::tl::expected<::tl::optional<CameraDeviceInfo>, FailureType> getDeviceInfo(std::string_view cameraId) = 0;

    // Opening an open camera, closing a closed one and stopping a stream that
    // is not running succeed without reaching the camera. After a fault only
    // close is accepted; it clears the fault.
    virtual CameraControlResult open(std::string_view cameraId) = 0;
    virtual ::tl::expected<void, FailureType> close(std::string_view cameraId) = 0;
    // The snapshot is current from the first value the camera publishes.
    virtual ::tl::expected<CameraStatusView, FailureType> observeStatus(std::string_view cameraId) = 0;
    // An empty list fails with kInvalidArgument; an unknown or duplicate id
    // with kStreamNotFound (kInvalidArgument for stopStreams).
    virtual StreamControlResult startStreams(std::string_view cameraId,
                                             gsl::span<const std::string_view> streamIds) = 0;
    StreamControlResult startStreams(std::string_view cameraId, std::initializer_list<std::string_view> streamIds) {
        return startStreams(cameraId, gsl::span<const std::string_view>(streamIds.begin(), streamIds.size()));
    }
    virtual ::tl::expected<void, FailureType> stopStreams(std::string_view cameraId,
                                                          gsl::span<const std::string_view> streamIds) = 0;
    ::tl::expected<void, FailureType> stopStreams(std::string_view cameraId,
                                                  std::initializer_list<std::string_view> streamIds) {
        return stopStreams(cameraId, gsl::span<const std::string_view>(streamIds.begin(), streamIds.size()));
    }
    virtual ::tl::expected<void, FailureType> stopAllStreams(std::string_view cameraId) = 0;

    // The next frame the running stream delivers after the call, read in
    // place; kTimeout when none arrives within timeout. Each call reads
    // through a reader of its own, so it takes one of the stream's reader
    // slots while it waits.
    virtual CaptureResult captureFrame(std::string_view cameraId, std::string_view streamId,
                                       std::chrono::nanoseconds timeout = kDefaultCaptureTimeout) = 0;
    // The next frame of each stream, in request order, within one shared
    // timeout. Frames are not matched by timestamp.
    virtual CapturesResult captureFrames(std::string_view cameraId, gsl::span<const std::string_view> streamIds,
                                         std::chrono::nanoseconds timeout = kDefaultCaptureTimeout) = 0;
    CapturesResult captureFrames(std::string_view cameraId, std::initializer_list<std::string_view> streamIds,
                                 std::chrono::nanoseconds timeout = kDefaultCaptureTimeout) {
        return captureFrames(cameraId, gsl::span<const std::string_view>(streamIds.begin(), streamIds.size()), timeout);
    }
    // Every frame of the stream from now on, in order, read in place.
    virtual ::tl::expected<::rosa::direct::Reader<CameraFrame>, FailureType> streamFrames(
        std::string_view cameraId, std::string_view streamId) = 0;

    // Every stream's profiles, in stream order.
    virtual ::tl::expected<std::vector<StreamProfile>, FailureType> listSupportedStreamProfiles(
        std::string_view cameraId) = 0;
    virtual ::tl::expected<::tl::optional<StreamProfile>, FailureType> getStreamProfile(std::string_view cameraId,
                                                                                        std::string_view streamId) = 0;
    // profile.streamId names the stream, which must not be running.
    virtual StreamProfileResult setStreamProfile(std::string_view cameraId, const StreamProfile& profile) = 0;

    virtual ::tl::expected<StreamSettingsView, FailureType> observeStreamSettings(std::string_view cameraId,
                                                                                  std::string_view streamId) = 0;
    // settings.streamId names the stream. Applies the parameters given and
    // keeps the others; kInvalidArgument when none is given,
    // kUnsupportedParameter for one the stream does not have.
    virtual StreamSettingsResult setStreamSettings(std::string_view cameraId, const StreamSettings& settings) = 0;

    // The calibrated streams, in stream order.
    virtual ::tl::expected<std::vector<CameraCalibration>, FailureType> listCalibrations(std::string_view cameraId) = 0;
    // The snapshot has no value until the stream is calibrated.
    virtual ::tl::expected<CameraCalibrationView, FailureType> observeCalibration(std::string_view cameraId,
                                                                                  std::string_view streamId) = 0;
    // calibration.streamId names the stream. kInvalidCalibrationData unless k
    // and r hold 9 values, p 12, d at most kMaxDistortionCoefficients, all
    // finite, and height and width are set.
    virtual CalibrationResult setCalibration(std::string_view cameraId, const CameraCalibration& calibration) = 0;
};

// One camera; the on-board counterpart of ::rosa::hardware::Camera. It holds a
// CameraService (a proxy, or a servant in the driver's process) and narrows it
// to one camera: no transport of its own. Thread-safe as far as the service is.
class Camera final {
   public:
    using FailureType = CameraFailure;
    // service must not be null.
    Camera(std::shared_ptr<CameraService> service, std::string cameraId);
    Camera(const Camera&) = delete;
    Camera& operator=(const Camera&) = delete;
    Camera(Camera&&) = delete;
    Camera& operator=(Camera&&) = delete;
    ~Camera();

    const std::string& cameraId() const noexcept;

    // kNotFound when the camera is not there.
    ::tl::expected<CameraDeviceInfo, FailureType> getDeviceInfo();
    CameraControlResult open();
    ::tl::expected<void, FailureType> close();
    ::tl::expected<CameraStatusView, FailureType> observeStatus();
    StreamControlResult startStreams(gsl::span<const std::string_view> streamIds);
    StreamControlResult startStreams(std::initializer_list<std::string_view> streamIds) {
        return startStreams(gsl::span<const std::string_view>(streamIds.begin(), streamIds.size()));
    }
    ::tl::expected<void, FailureType> stopStreams(gsl::span<const std::string_view> streamIds);
    ::tl::expected<void, FailureType> stopStreams(std::initializer_list<std::string_view> streamIds) {
        return stopStreams(gsl::span<const std::string_view>(streamIds.begin(), streamIds.size()));
    }
    ::tl::expected<void, FailureType> stopAllStreams();
    CaptureResult captureFrame(std::string_view streamId, std::chrono::nanoseconds timeout = kDefaultCaptureTimeout);
    CapturesResult captureFrames(gsl::span<const std::string_view> streamIds,
                                 std::chrono::nanoseconds timeout = kDefaultCaptureTimeout);
    CapturesResult captureFrames(std::initializer_list<std::string_view> streamIds,
                                 std::chrono::nanoseconds timeout = kDefaultCaptureTimeout) {
        return captureFrames(gsl::span<const std::string_view>(streamIds.begin(), streamIds.size()), timeout);
    }
    ::tl::expected<::rosa::direct::Reader<CameraFrame>, FailureType> streamFrames(std::string_view streamId);
    ::tl::expected<std::vector<StreamProfile>, FailureType> listSupportedStreamProfiles();
    ::tl::expected<::tl::optional<StreamProfile>, FailureType> getStreamProfile(std::string_view streamId);
    StreamProfileResult setStreamProfile(const StreamProfile& profile);
    ::tl::expected<StreamSettingsView, FailureType> observeStreamSettings(std::string_view streamId);
    StreamSettingsResult setStreamSettings(const StreamSettings& settings);
    ::tl::expected<std::vector<CameraCalibration>, FailureType> listCalibrations();
    ::tl::expected<CameraCalibrationView, FailureType> observeCalibration(std::string_view streamId);
    CalibrationResult setCalibration(const CameraCalibration& calibration);

   private:
    const std::shared_ptr<CameraService> service_;
    const std::string cameraId_;
};

} // namespace rosa::hardware::direct
