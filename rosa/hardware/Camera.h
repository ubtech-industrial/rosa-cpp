// ts2x-generated: DO NOT EDIT.
#pragma once

#include <async++.h>
#include <rosa/ErrorHandling.h>
#include <rosa/EventStream.h>
#include <rosa/StateView.h>
#include <stdint.h>

#include <chrono>
#include <string>
#include <string_view>
#include <tl/expected.hpp>
#include <tl/optional.hpp>
#include <vector>

namespace rosa::hardware {

struct CameraDeviceInfo;
struct StreamDescriptor;
enum class CameraControlError;
struct CameraStatus;
enum class StreamControlError;
struct CameraFrame;
enum class CaptureError;
struct StreamProfile;
enum class StreamProfileError;
struct StreamSettings;
enum class StreamSettingsError;
struct CameraCalibration;
enum class CalibrationError;
/**
 * One physical camera device and the image streams it produces.
 *
 * @par Remarks
 * A camera is opened exclusively by one client at a time. Streams can only be started,
 * captured, configured or calibrated while the camera is open. Frames and calibrations follow
 * the ROS `sensor_msgs/Image` and `sensor_msgs/CameraInfo` conventions.
 */
class Camera {
   protected:
    Camera() = default;

   public:
    Camera(const Camera&) = delete;
    Camera& operator=(const Camera&) = delete;
    Camera(Camera&&) = delete;
    Camera& operator=(Camera&&) = delete;
    virtual ~Camera() = default;

    /**
     * Stable logical identifier configured by the product, such as `head_front`.
     */
    virtual const ::std::string& cameraId() const = 0;

    /**
     * Gets the static description of the camera.
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @return The device information, including the streams the camera supports.
     */
    virtual ::async::task<::tl::expected<CameraDeviceInfo, ::rosa::Failure<::rosa::TransportError>>>
    getDeviceInfo() = 0;
    /**
     * Opens the camera for exclusive use by the caller.
     *
     * @par Remarks
     * Opening a camera already held by the caller succeeds without effect. A faulted camera
     * must be closed and opened again to recover.
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @throws @ref CameraControlError::DeviceNotFound The camera is not present.
     * @throws @ref CameraControlError::DeviceDisconnected The camera was disconnected.
     * @throws @ref CameraControlError::PermissionDenied The caller is not allowed to access the
     * device.
     * @throws @ref CameraControlError::DeviceBusy The camera is held by another client or process.
     * @throws @ref CameraControlError::HardwareFault The device reported a hardware fault.
     * @throws @ref CameraControlError::Timeout The device did not respond in time.
     */
    virtual ::async::task<::tl::expected<void, ::rosa::Failure<CameraControlError, ::rosa::TransportError>>> open() = 0;
    /**
     * Closes the camera immediately and stops all its streams.
     *
     * @par Remarks
     * Idempotent. A call from a client that does not hold the camera has no effect.
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     */
    virtual ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>> close() = 0;
    /**
     * Observes the current status of the camera.
     */
    virtual ::rosa::StateView<CameraStatus, ::rosa::Issue<::rosa::TransportError>> observeStatus() = 0;
    /**
     * Starts streams atomically; when any stream cannot be started, none is started.
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param streamIds Identifiers of the streams to start.
     * @throws @ref StreamControlError::CameraNotOpen The camera is not open.
     * @throws @ref StreamControlError::StreamNotFound A stream is not supported by the camera.
     * @throws @ref StreamControlError::StreamAlreadyActive A stream is already running.
     * @throws @ref StreamControlError::DeviceBusy The device cannot start the streams now.
     * @throws @ref StreamControlError::HardwareFault The device reported a hardware fault.
     */
    virtual ::async::task<::tl::expected<void, ::rosa::Failure<StreamControlError, ::rosa::TransportError>>>
    startStreams(::std::vector<::std::string> streamIds) = 0;
    /**
     * Stops streams.
     *
     * @par Remarks
     * Idempotent; unknown or inactive streams are ignored.
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param streamIds Identifiers of the streams to stop.
     */
    virtual ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>> stopStreams(
        ::std::vector<::std::string> streamIds) = 0;
    /**
     * Stops every active stream; idempotent.
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     */
    virtual ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>> stopAllStreams() = 0;
    /**
     * Captures the next frame of an active stream.
     *
     * @par Remarks
     * Returns the first frame arriving after the call, never a previously buffered one.
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param streamId Identifier of the stream.
     * @return The captured frame.
     * @throws @ref CaptureError::CameraNotOpen The camera is not open.
     * @throws @ref CaptureError::StreamNotFound The stream is not supported by the camera.
     * @throws @ref CaptureError::StreamNotActive The stream is not running.
     * @throws @ref CaptureError::Timeout No frame arrived in time.
     * @throws @ref CaptureError::HardwareFault The device reported a hardware fault.
     */
    virtual ::async::task<::tl::expected<CameraFrame, ::rosa::Failure<CaptureError, ::rosa::TransportError>>>
    captureFrame(::std::string streamId) = 0;
    /**
     * Captures the next frame of each of several active streams.
     *
     * @par Remarks
     * The frames are taken at the same moment when the device supports hardware
     * synchronization.
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param streamIds Identifiers of the streams.
     * @return One frame per stream, in the order of `streamIds`.
     * @throws @ref CaptureError::CameraNotOpen The camera is not open.
     * @throws @ref CaptureError::StreamNotFound A stream is not supported by the camera.
     * @throws @ref CaptureError::StreamNotActive A stream is not running.
     * @throws @ref CaptureError::Timeout A frame did not arrive in time.
     * @throws @ref CaptureError::HardwareFault The device reported a hardware fault.
     */
    virtual ::async::task<
        ::tl::expected<::std::vector<CameraFrame>, ::rosa::Failure<CaptureError, ::rosa::TransportError>>>
    captureFrames(::std::vector<::std::string> streamIds) = 0;
    /**
     * Streams the frames of an active stream.
     *
     * @par Remarks
     * Subscribing does not start the stream. The event stream completes when the stream
     * stops or the camera closes.
     * @param streamId Identifier of the stream.
     * @return The frames produced after subscription.
     */
    virtual ::rosa::EventStream<CameraFrame, ::rosa::Issue<::rosa::TransportError>> streamFrames(
        ::std::string streamId) = 0;
    /**
     * Lists the profiles supported by every stream of the camera.
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @return All supported combinations of stream, resolution, frame rate and encoding.
     */
    virtual ::async::task<::tl::expected<::std::vector<StreamProfile>, ::rosa::Failure<::rosa::TransportError>>>
    listSupportedStreamProfiles() = 0;
    /**
     * Gets the profile in effect for a stream.
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param streamId Identifier of the stream.
     * @return The current profile, or `none` when the stream has not been configured.
     */
    virtual ::async::task<::tl::expected<::tl::optional<StreamProfile>, ::rosa::Failure<::rosa::TransportError>>>
    getStreamProfile(::std::string streamId) = 0;
    /**
     * Sets the profile of a stopped stream.
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param profile The profile to apply; its type and viewpoint must match the stream.
     * @throws @ref StreamProfileError::CameraNotOpen The camera is not open.
     * @throws @ref StreamProfileError::StreamNotFound The stream is not supported by the camera.
     * @throws @ref StreamProfileError::StreamAlreadyActive The stream is running.
     * @throws @ref StreamProfileError::UnsupportedProfile The profile is not supported by the
     * stream.
     * @throws @ref StreamProfileError::DeviceBusy The device cannot apply the profile now.
     * @throws @ref StreamProfileError::HardwareFault The device reported a hardware fault.
     */
    virtual ::async::task<::tl::expected<void, ::rosa::Failure<StreamProfileError, ::rosa::TransportError>>>
    setStreamProfile(StreamProfile profile) = 0;
    /**
     * Observes the settings in effect for a stream.
     *
     * @par Remarks
     * Under automatic control the values reflect what the device currently applies.
     * @param streamId Identifier of the stream.
     * @return The settings view of the stream.
     */
    virtual ::rosa::StateView<StreamSettings, ::rosa::Issue<::rosa::TransportError>> observeStreamSettings(
        ::std::string streamId) = 0;
    /**
     * Changes the settings of a stream.
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param settings The settings to change; `none` fields keep their current value.
     * @throws @ref StreamSettingsError::CameraNotOpen The camera is not open.
     * @throws @ref StreamSettingsError::StreamNotFound The stream is not supported by the camera.
     * @throws @ref StreamSettingsError::UnsupportedParameter A given parameter is not supported by
     * the stream.
     * @throws @ref StreamSettingsError::ParameterOutOfRange A value is outside the supported range.
     * @throws @ref StreamSettingsError::ParameterConflict The given parameters conflict with each
     * other or with the current settings.
     * @throws @ref StreamSettingsError::HardwareFault The device reported a hardware fault.
     */
    virtual ::async::task<::tl::expected<void, ::rosa::Failure<StreamSettingsError, ::rosa::TransportError>>>
    setStreamSettings(StreamSettings settings) = 0;
    /**
     * Lists the calibrations of all streams.
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @return One calibration per calibrated stream.
     */
    virtual ::async::task<::tl::expected<::std::vector<CameraCalibration>, ::rosa::Failure<::rosa::TransportError>>>
    listCalibrations() = 0;
    /**
     * Observes the calibration of a stream.
     * @param streamId Identifier of the stream.
     * @return The calibration view of the stream.
     */
    virtual ::rosa::StateView<CameraCalibration, ::rosa::Issue<::rosa::TransportError>> observeCalibration(
        ::std::string streamId) = 0;
    /**
     * Replaces and persists the calibration of a stream.
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param calibration The calibration to apply to the stream it identifies.
     * @throws @ref CalibrationError::CameraNotOpen The camera is not open.
     * @throws @ref CalibrationError::StreamNotFound The stream is not supported by the camera.
     * @throws @ref CalibrationError::InvalidCalibrationData The matrices have wrong lengths or the
     * image size does not match the stream.
     * @throws @ref CalibrationError::PersistenceFailed The calibration could not be persisted.
     */
    virtual ::async::task<::tl::expected<void, ::rosa::Failure<CalibrationError, ::rosa::TransportError>>>
    setCalibration(CameraCalibration calibration) = 0;
};

/**
 * Sensor arrangements of a camera.
 */
enum class CameraType {
    kMonocular = 0,
    kStereo = 1,
    kRgbd = 2,
    kStereoRgbd = 3,
    kTof = 4,
};

inline constexpr ::std::string_view toString(CameraType value) noexcept {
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

/**
 * Static description of a camera device.
 */
struct CameraDeviceInfo {
    /**
     * Stable logical identifier configured by the product.
     */
    ::std::string cameraId{};
    /**
     * Sensor arrangement of the camera.
     */
    CameraType type{};
    /**
     * Device vendor, when known.
     */
    ::tl::optional<::std::string> vendor{};
    /**
     * Device model, when known.
     */
    ::tl::optional<::std::string> model{};
    /**
     * Streams the camera can produce.
     */
    ::std::vector<StreamDescriptor> supportedStreams{};
};

/**
 * Kinds of images carried by a stream.
 */
enum class StreamType {
    kMonochrome = 0,
    kColor = 1,
    kDepth = 2,
    kInfrared = 3,
    kConfidence = 4,
};

inline constexpr ::std::string_view toString(StreamType value) noexcept {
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

/**
 * Position on the camera of the sensor producing a stream.
 */
enum class Viewpoint {
    kCenter = 0,
    kLeft = 1,
    kRight = 2,
};

inline constexpr ::std::string_view toString(Viewpoint value) noexcept {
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

/**
 * Description of one stream a camera can produce.
 */
struct StreamDescriptor {
    /**
     * Identifier of the stream, unique within the camera.
     */
    ::std::string streamId{};
    /**
     * Kind of image the stream carries.
     */
    StreamType type{};
    /**
     * Position on the camera of the sensor producing the stream.
     */
    Viewpoint viewpoint{};
};

/**
 * Errors of opening a camera.
 */
enum class CameraControlError {
    kDeviceNotFound = 0,
    kDeviceDisconnected = 1,
    kPermissionDenied = 2,
    kDeviceBusy = 3,
    kHardwareFault = 4,
    kTimeout = 5,
};

inline constexpr ::std::string_view toString(CameraControlError value) noexcept {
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

/**
 * Lifecycle states of a camera.
 */
enum class CameraState {
    kClosed = 0,
    kOpen = 1,
    kStreaming = 2,
    kFaulted = 3,
};

inline constexpr ::std::string_view toString(CameraState value) noexcept {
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

/**
 * Status of a camera at one moment.
 */
struct CameraStatus {
    /**
     * Identifier of the camera.
     */
    ::std::string cameraId{};
    /**
     * Time at which the status was produced.
     */
    ::std::chrono::time_point<::std::chrono::system_clock, ::std::chrono::nanoseconds> timestamp{};
    /**
     * Lifecycle state of the camera.
     */
    CameraState state{};
    /**
     * Identifiers of the running streams.
     */
    ::std::vector<::std::string> activeStreams{};
};

/**
 * Errors of starting streams.
 */
enum class StreamControlError {
    kCameraNotOpen = 0,
    kStreamNotFound = 1,
    kStreamAlreadyActive = 2,
    kDeviceBusy = 3,
    kHardwareFault = 4,
};

inline constexpr ::std::string_view toString(StreamControlError value) noexcept {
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

/**
 * One image of a stream, following ROS `sensor_msgs/Image`.
 *
 * @par Remarks
 * Depth images follow ROS REP 118, in millimeters for `16UC1` and meters for `32FC1`.
 */
struct CameraFrame {
    /**
     * Identifier of the stream that produced the frame.
     */
    ::std::string streamId{};
    /**
     * Name of the coordinate frame of the sensor, as used by TF.
     */
    ::std::string frameId{};
    /**
     * Time at which the image was captured.
     */
    ::std::chrono::time_point<::std::chrono::system_clock, ::std::chrono::nanoseconds> timestamp{};
    /**
     * Image height in pixels.
     */
    uint32_t height{};
    /**
     * Image width in pixels.
     */
    uint32_t width{};
    /**
     * Pixel encoding as a ROS encoding name, such as `rgb8`, `mono8`, `16UC1` or `32FC1`.
     */
    ::std::string encoding{};
    /**
     * Whether multi-byte pixel values are big-endian.
     */
    bool isBigEndian{};
    /**
     * Length of one image row in bytes.
     */
    uint32_t step{};
    /**
     * Pixel data of `step` times `height` bytes.
     */
    ::std::vector<uint8_t> data{};
};

/**
 * Errors of capturing frames.
 */
enum class CaptureError {
    kCameraNotOpen = 0,
    kStreamNotFound = 1,
    kStreamNotActive = 2,
    kTimeout = 3,
    kHardwareFault = 4,
};

inline constexpr ::std::string_view toString(CaptureError value) noexcept {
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

/**
 * Output format of a stream.
 */
struct StreamProfile {
    /**
     * Identifier of the stream.
     */
    ::std::string streamId{};
    /**
     * Kind of image; must match the stream descriptor.
     */
    StreamType type{};
    /**
     * Sensor position; must match the stream descriptor.
     */
    Viewpoint viewpoint{};
    /**
     * Image width in pixels.
     */
    uint32_t width{};
    /**
     * Image height in pixels.
     */
    uint32_t height{};
    /**
     * Frame rate in frames per second.
     */
    uint32_t frameRate{};
    /**
     * Pixel encoding as a ROS encoding name.
     */
    ::std::string encoding{};
};

/**
 * Errors of setting a stream profile.
 */
enum class StreamProfileError {
    kCameraNotOpen = 0,
    kStreamNotFound = 1,
    kStreamAlreadyActive = 2,
    kUnsupportedProfile = 3,
    kDeviceBusy = 4,
    kHardwareFault = 5,
};

inline constexpr ::std::string_view toString(StreamProfileError value) noexcept {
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

/**
 * Image acquisition settings of a stream.
 *
 * @par Remarks
 * When read, a `none` field is not supported by the stream. When written, a `none` field
 * keeps its current value.
 */
struct StreamSettings {
    /**
     * Identifier of the stream.
     */
    ::std::string streamId{};
    /**
     * Whether the device controls exposure automatically.
     */
    ::tl::optional<bool> autoExposure{};
    /**
     * Exposure time in microseconds; conflicts with enabling automatic exposure.
     */
    ::tl::optional<uint32_t> exposureTimeUs{};
    /**
     * Sensor gain as a device-specific dimensionless factor.
     */
    ::tl::optional<double> gain{};
    /**
     * Whether the device controls white balance automatically.
     */
    ::tl::optional<bool> autoWhiteBalance{};
    /**
     * White balance temperature in kelvins; conflicts with enabling automatic white balance.
     */
    ::tl::optional<uint32_t> whiteBalanceTemperature{};
};

/**
 * Errors of changing stream settings.
 */
enum class StreamSettingsError {
    kCameraNotOpen = 0,
    kStreamNotFound = 1,
    kUnsupportedParameter = 2,
    kParameterOutOfRange = 3,
    kParameterConflict = 4,
    kHardwareFault = 5,
};

inline constexpr ::std::string_view toString(StreamSettingsError value) noexcept {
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

/**
 * A rectangular subwindow of the full image.
 *
 * @par Remarks
 * All-zero offsets and sizes denote the full image.
 */
struct RegionOfInterest {
    /**
     * Leftmost pixel of the region.
     */
    uint32_t xOffset{};
    /**
     * Topmost pixel of the region.
     */
    uint32_t yOffset{};
    /**
     * Height of the region in pixels.
     */
    uint32_t height{};
    /**
     * Width of the region in pixels.
     */
    uint32_t width{};
    /**
     * Whether the region applies to the rectified image instead of the raw image.
     */
    bool doRectify{};
};

/**
 * Intrinsic calibration of a stream, following ROS `sensor_msgs/CameraInfo`.
 *
 * @par Remarks
 * Matrices are stored in row-major order. For the right sensor of a stereo pair, the
 * projection matrix carries the baseline translation `Tx`.
 */
struct CameraCalibration {
    /**
     * Identifier of the calibrated stream.
     */
    ::std::string streamId{};
    /**
     * Name of the coordinate frame of the sensor, as used by TF.
     */
    ::std::string frameId{};
    /**
     * Time at which the calibration was produced.
     */
    ::std::chrono::time_point<::std::chrono::system_clock, ::std::chrono::nanoseconds> timestamp{};
    /**
     * Calibrated image height in pixels.
     */
    uint32_t height{};
    /**
     * Calibrated image width in pixels.
     */
    uint32_t width{};
    /**
     * Distortion model, such as `plumb_bob`, `rational_polynomial` or `equidistant`.
     */
    ::std::string distortionModel{};
    /**
     * Distortion coefficients of the distortion model.
     */
    ::std::vector<double> d{};
    /**
     * 3x3 intrinsic camera matrix.
     */
    ::std::vector<double> k{};
    /**
     * 3x3 rectification matrix.
     */
    ::std::vector<double> r{};
    /**
     * 3x4 projection matrix.
     */
    ::std::vector<double> p{};
    /**
     * Horizontal binning factor; `0` and `1` both mean no binning.
     */
    uint32_t binningX{};
    /**
     * Vertical binning factor; `0` and `1` both mean no binning.
     */
    uint32_t binningY{};
    /**
     * Region of the full image that is captured.
     */
    RegionOfInterest roi{};
};

/**
 * Errors of setting a calibration.
 */
enum class CalibrationError {
    kCameraNotOpen = 0,
    kStreamNotFound = 1,
    kInvalidCalibrationData = 2,
    kPersistenceFailed = 3,
};

inline constexpr ::std::string_view toString(CalibrationError value) noexcept {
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

/**
 * Remote access to all cameras of the robot.
 *
 * @par Remarks
 * Each camera operation behaves as the @ref Camera method of the same name for the camera
 * identified by `cameraId`. For an unknown camera, stream, capture, profile, settings and
 * calibration operations fail with `CameraNotOpen`, `close` and stop operations have no effect,
 * and observations are unavailable.
 */
class CameraService {
   protected:
    CameraService() = default;

   public:
    CameraService(const CameraService&) = delete;
    CameraService& operator=(const CameraService&) = delete;
    CameraService(CameraService&&) = delete;
    CameraService& operator=(CameraService&&) = delete;
    virtual ~CameraService() = default;

    /**
     * Lists all cameras of the robot.
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @return The device information of every camera.
     */
    virtual ::async::task<::tl::expected<::std::vector<CameraDeviceInfo>, ::rosa::Failure<::rosa::TransportError>>>
    listCameras() = 0;
    /**
     * Lists the identifiers of all cameras of the robot.
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @return The identifiers of every camera.
     */
    virtual ::async::task<::tl::expected<::std::vector<::std::string>, ::rosa::Failure<::rosa::TransportError>>>
    listCameraIds() = 0;
    /**
     * Gets the device information of a camera; see @ref Camera::getDeviceInfo.
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param cameraId Identifier of the camera.
     * @return The device information, or `none` when the camera is unknown.
     */
    virtual ::async::task<::tl::expected<::tl::optional<CameraDeviceInfo>, ::rosa::Failure<::rosa::TransportError>>>
    getDeviceInfo(::std::string cameraId) = 0;
    /**
     * Opens a camera for exclusive use; see @ref Camera::open.
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param cameraId Identifier of the camera.
     * @throws @ref CameraControlError::DeviceNotFound The camera is unknown or not present.
     * @throws @ref CameraControlError::DeviceDisconnected The camera was disconnected.
     * @throws @ref CameraControlError::PermissionDenied The caller is not allowed to access the
     * device.
     * @throws @ref CameraControlError::DeviceBusy The camera is held by another client or process.
     * @throws @ref CameraControlError::HardwareFault The device reported a hardware fault.
     * @throws @ref CameraControlError::Timeout The device did not respond in time.
     */
    virtual ::async::task<::tl::expected<void, ::rosa::Failure<CameraControlError, ::rosa::TransportError>>> open(
        ::std::string cameraId) = 0;
    /**
     * Closes a camera; see @ref Camera::close.
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param cameraId Identifier of the camera.
     */
    virtual ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>> close(
        ::std::string cameraId) = 0;
    /**
     * Observes the status of a camera; see @ref Camera::observeStatus.
     * @param cameraId Identifier of the camera.
     * @return The status view of the camera.
     */
    virtual ::rosa::StateView<CameraStatus, ::rosa::Issue<::rosa::TransportError>> observeStatus(
        ::std::string cameraId) = 0;
    /**
     * Starts streams of a camera atomically; see @ref Camera::startStreams.
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param cameraId Identifier of the camera.
     * @param streamIds Identifiers of the streams to start.
     * @throws @ref StreamControlError::CameraNotOpen The camera is unknown or not open.
     * @throws @ref StreamControlError::StreamNotFound A stream is not supported by the camera.
     * @throws @ref StreamControlError::StreamAlreadyActive A stream is already running.
     * @throws @ref StreamControlError::DeviceBusy The device cannot start the streams now.
     * @throws @ref StreamControlError::HardwareFault The device reported a hardware fault.
     */
    virtual ::async::task<::tl::expected<void, ::rosa::Failure<StreamControlError, ::rosa::TransportError>>>
    startStreams(::std::string cameraId, ::std::vector<::std::string> streamIds) = 0;
    /**
     * Stops streams of a camera; see @ref Camera::stopStreams.
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param cameraId Identifier of the camera.
     * @param streamIds Identifiers of the streams to stop.
     */
    virtual ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>> stopStreams(
        ::std::string cameraId, ::std::vector<::std::string> streamIds) = 0;
    /**
     * Stops every active stream of a camera; see @ref Camera::stopAllStreams.
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param cameraId Identifier of the camera.
     */
    virtual ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>> stopAllStreams(
        ::std::string cameraId) = 0;
    /**
     * Captures the next frame of an active stream; see @ref Camera::captureFrame.
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param cameraId Identifier of the camera.
     * @param streamId Identifier of the stream.
     * @return The captured frame.
     * @throws @ref CaptureError::CameraNotOpen The camera is unknown or not open.
     * @throws @ref CaptureError::StreamNotFound The stream is not supported by the camera.
     * @throws @ref CaptureError::StreamNotActive The stream is not running.
     * @throws @ref CaptureError::Timeout No frame arrived in time.
     * @throws @ref CaptureError::HardwareFault The device reported a hardware fault.
     */
    virtual ::async::task<::tl::expected<CameraFrame, ::rosa::Failure<CaptureError, ::rosa::TransportError>>>
    captureFrame(::std::string cameraId, ::std::string streamId) = 0;
    /**
     * Captures the next frame of each of several active streams; see @ref Camera::captureFrames.
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param cameraId Identifier of the camera.
     * @param streamIds Identifiers of the streams.
     * @return One frame per stream, in the order of `streamIds`.
     * @throws @ref CaptureError::CameraNotOpen The camera is unknown or not open.
     * @throws @ref CaptureError::StreamNotFound A stream is not supported by the camera.
     * @throws @ref CaptureError::StreamNotActive A stream is not running.
     * @throws @ref CaptureError::Timeout A frame did not arrive in time.
     * @throws @ref CaptureError::HardwareFault The device reported a hardware fault.
     */
    virtual ::async::task<
        ::tl::expected<::std::vector<CameraFrame>, ::rosa::Failure<CaptureError, ::rosa::TransportError>>>
    captureFrames(::std::string cameraId, ::std::vector<::std::string> streamIds) = 0;
    /**
     * Streams the frames of an active stream; see @ref Camera::streamFrames.
     * @param cameraId Identifier of the camera.
     * @param streamId Identifier of the stream.
     * @return The frames produced after subscription.
     */
    virtual ::rosa::EventStream<CameraFrame, ::rosa::Issue<::rosa::TransportError>> streamFrames(
        ::std::string cameraId, ::std::string streamId) = 0;
    /**
     * Lists the profiles supported by a camera; see @ref Camera::listSupportedStreamProfiles.
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param cameraId Identifier of the camera.
     * @return All supported combinations of stream, resolution, frame rate and encoding.
     */
    virtual ::async::task<::tl::expected<::std::vector<StreamProfile>, ::rosa::Failure<::rosa::TransportError>>>
    listSupportedStreamProfiles(::std::string cameraId) = 0;
    /**
     * Gets the profile in effect for a stream; see @ref Camera::getStreamProfile.
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param cameraId Identifier of the camera.
     * @param streamId Identifier of the stream.
     * @return The current profile, or `none` when the stream has not been configured.
     */
    virtual ::async::task<::tl::expected<::tl::optional<StreamProfile>, ::rosa::Failure<::rosa::TransportError>>>
    getStreamProfile(::std::string cameraId, ::std::string streamId) = 0;
    /**
     * Sets the profile of a stopped stream; see @ref Camera::setStreamProfile.
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param cameraId Identifier of the camera.
     * @param profile The profile to apply; its type and viewpoint must match the stream.
     * @throws @ref StreamProfileError::CameraNotOpen The camera is unknown or not open.
     * @throws @ref StreamProfileError::StreamNotFound The stream is not supported by the camera.
     * @throws @ref StreamProfileError::StreamAlreadyActive The stream is running.
     * @throws @ref StreamProfileError::UnsupportedProfile The profile is not supported by the
     * stream.
     * @throws @ref StreamProfileError::DeviceBusy The device cannot apply the profile now.
     * @throws @ref StreamProfileError::HardwareFault The device reported a hardware fault.
     */
    virtual ::async::task<::tl::expected<void, ::rosa::Failure<StreamProfileError, ::rosa::TransportError>>>
    setStreamProfile(::std::string cameraId, StreamProfile profile) = 0;
    /**
     * Observes the settings in effect for a stream; see @ref Camera::observeStreamSettings.
     * @param cameraId Identifier of the camera.
     * @param streamId Identifier of the stream.
     * @return The settings view of the stream.
     */
    virtual ::rosa::StateView<StreamSettings, ::rosa::Issue<::rosa::TransportError>> observeStreamSettings(
        ::std::string cameraId, ::std::string streamId) = 0;
    /**
     * Changes the settings of a stream; see @ref Camera::setStreamSettings.
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param cameraId Identifier of the camera.
     * @param settings The settings to change; `none` fields keep their current value.
     * @throws @ref StreamSettingsError::CameraNotOpen The camera is unknown or not open.
     * @throws @ref StreamSettingsError::StreamNotFound The stream is not supported by the camera.
     * @throws @ref StreamSettingsError::UnsupportedParameter A given parameter is not supported by
     * the stream.
     * @throws @ref StreamSettingsError::ParameterOutOfRange A value is outside the supported range.
     * @throws @ref StreamSettingsError::ParameterConflict The given parameters conflict with each
     * other or with the current settings.
     * @throws @ref StreamSettingsError::HardwareFault The device reported a hardware fault.
     */
    virtual ::async::task<::tl::expected<void, ::rosa::Failure<StreamSettingsError, ::rosa::TransportError>>>
    setStreamSettings(::std::string cameraId, StreamSettings settings) = 0;
    /**
     * Lists the calibrations of all streams of a camera; see @ref Camera::listCalibrations.
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param cameraId Identifier of the camera.
     * @return One calibration per calibrated stream.
     */
    virtual ::async::task<::tl::expected<::std::vector<CameraCalibration>, ::rosa::Failure<::rosa::TransportError>>>
    listCalibrations(::std::string cameraId) = 0;
    /**
     * Observes the calibration of a stream; see @ref Camera::observeCalibration.
     * @param cameraId Identifier of the camera.
     * @param streamId Identifier of the stream.
     * @return The calibration view of the stream.
     */
    virtual ::rosa::StateView<CameraCalibration, ::rosa::Issue<::rosa::TransportError>> observeCalibration(
        ::std::string cameraId, ::std::string streamId) = 0;
    /**
     * Replaces and persists the calibration of a stream; see @ref Camera::setCalibration.
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param cameraId Identifier of the camera.
     * @param calibration The calibration to apply to the stream it identifies.
     * @throws @ref CalibrationError::CameraNotOpen The camera is unknown or not open.
     * @throws @ref CalibrationError::StreamNotFound The stream is not supported by the camera.
     * @throws @ref CalibrationError::InvalidCalibrationData The matrices have wrong lengths or the
     * image size does not match the stream.
     * @throws @ref CalibrationError::PersistenceFailed The calibration could not be persisted.
     */
    virtual ::async::task<::tl::expected<void, ::rosa::Failure<CalibrationError, ::rosa::TransportError>>>
    setCalibration(::std::string cameraId, CameraCalibration calibration) = 0;
};

} // namespace rosa::hardware
