#pragma once

#include <stddef.h>
#include <stdint.h>

#include <chrono>
#include <functional>
#include <gsl/span>
#include <initializer_list>
#include <memory>
#include <string>
#include <string_view>
#include <tl/expected.hpp>
#include <tl/optional.hpp>
#include <type_traits>
#include <unordered_set>
#include <vector>

#include "rosa/ErrorHandling.h"
#include "rosa/StateView.h"
#include "rosa/direct/Layout.h"
#include "rosa/direct/Lease.h"
#include "rosa/direct/Payload.h"
#include "rosa/hardware/direct/Common.h"
#include "rosa/hardware/direct/DirectChannel.h"
#include "rosa/remote/TransportError.h"
#include "rosa/spatial/direct/Geometry.h"

// On-board cameras with zero-copy frames in transport-owned memory and
// demand-driven streaming. Same vocabulary as rosa/hardware/Camera.h (the
// cross-board RPC contract), without depending on it.
namespace rosa::hardware::direct {

namespace detail {
class CameraFrameBinder;
class CameraFrameStreamAccess;
} // namespace detail

// Same names and values as in rosa/hardware/Camera.h; checked by the contract tests.
enum class CameraState {
    kStandby = 0,
    kActive = 1,
    kFaulted = 2,
};
inline constexpr std::string_view toString(CameraState value) noexcept {
    switch (value) {
    case CameraState::kStandby:
        return "Standby";
    case CameraState::kActive:
        return "Active";
    case CameraState::kFaulted:
        return "Faulted";
    }
    return {};
}

enum class CameraError {
    kCameraNotFound = 0,
    kInvalidParameters = 1,
    kStreamNotFound = 2,
    kStreamInUse = 3,
    kUnsupportedProfile = 4,
    kTimeout = 5,
    kHardwareFault = 6,
    kUnknown = 7,
};
inline constexpr std::string_view toString(CameraError value) noexcept {
    switch (value) {
    case CameraError::kCameraNotFound:
        return "CameraNotFound";
    case CameraError::kInvalidParameters:
        return "InvalidParameters";
    case CameraError::kStreamNotFound:
        return "StreamNotFound";
    case CameraError::kStreamInUse:
        return "StreamInUse";
    case CameraError::kUnsupportedProfile:
        return "UnsupportedProfile";
    case CameraError::kTimeout:
        return "Timeout";
    case CameraError::kHardwareFault:
        return "HardwareFault";
    case CameraError::kUnknown:
        return "Unknown";
    }
    return {};
}

enum class StreamModality {
    kMonochrome = 0,
    kColor = 1,
    kDepth = 2,
    kInfrared = 3,
    kConfidence = 4,
};
inline constexpr std::string_view toString(StreamModality value) noexcept {
    switch (value) {
    case StreamModality::kMonochrome:
        return "Monochrome";
    case StreamModality::kColor:
        return "Color";
    case StreamModality::kDepth:
        return "Depth";
    case StreamModality::kInfrared:
        return "Infrared";
    case StreamModality::kConfidence:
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

enum class DepthRangeMode {
    kNear = 0,
    kFar = 1,
};
inline constexpr std::string_view toString(DepthRangeMode value) noexcept {
    switch (value) {
    case DepthRangeMode::kNear:
        return "Near";
    case DepthRangeMode::kFar:
        return "Far";
    }
    return {};
}

// Standard stream identifiers matching rosa/hardware/Camera.h.
inline constexpr std::string_view kStreamColor = "color";
inline constexpr std::string_view kStreamDepth = "depth";
inline constexpr std::string_view kStreamInfrared = "infrared";
inline constexpr std::string_view kStreamStereoLeft = "stereo-left";
inline constexpr std::string_view kStreamStereoRight = "stereo-right";
inline constexpr std::string_view kStreamConfidence = "confidence";

// Transport limits.
inline constexpr size_t kMaxCameraIdLength = 48;
inline constexpr size_t kMaxStreamIdLength = 48;
inline constexpr size_t kMaxStreams = 8;
inline constexpr size_t kMaxStreamProfilesPerStream = 16;
inline constexpr size_t kMaxDepthRangesPerStream = 4;
inline constexpr size_t kMaxEncodingLength = 32;
inline constexpr size_t kMaxDistortionCoefficients = 16;
inline constexpr size_t kMaxInterStreamExtrinsics = 16;

using CameraId = ::rosa::direct::InlineString<kMaxCameraIdLength>;
using StreamId = ::rosa::direct::InlineString<kMaxStreamIdLength>;
using FrameEncoding = ::rosa::direct::InlineString<kMaxEncodingLength>;

struct DepthRange {
    ::tl::optional<DepthRangeMode> mode{};
    double minDepthMeter{};
    double maxDepthMeter{};
};

struct StreamProfile {
    uint32_t widthPx{};
    uint32_t heightPx{};
    double frameRateHz{};
    std::string encoding{};
    ::tl::optional<DepthRangeMode> depthRangeMode{};
};

struct StreamDescriptor {
    std::string streamId{};
    StreamModality modality{};
    Viewpoint viewpoint{};
    std::string opticalFrameId{};
    std::vector<StreamProfile> supportedProfiles{};
    std::vector<DepthRange> depthRanges{};
};

struct CameraDescriptor {
    std::string cameraId{};
    std::string mountingFrameId{};
    ::tl::optional<std::string> vendor{};
    ::tl::optional<std::string> model{};
    bool supportsHardwareSync{};
    std::vector<StreamDescriptor> supportedStreams{};
};

struct CameraStatus {
    std::string cameraId{};
    Uptime sampledAt{};
    CameraState state{};
    std::unordered_set<std::string> activeStreams{};
};

struct OpticalIntrinsics {
    uint32_t widthPx{};
    uint32_t heightPx{};
    std::string distortionModel{};
    std::vector<double> distortionCoeffs{};
    std::vector<double> intrinsicMatrixK{};
};

struct StreamIntrinsics {
    std::string streamId{};
    std::string opticalFrameId{};
    OpticalIntrinsics intrinsics{};
};

struct FramedTransform3 {
    std::string parentFrameId{};
    std::string childFrameId{};
    ::rosa::spatial::direct::Transform3 transform{};
};

struct CameraCalibration {
    uint64_t revision{};
    WallTimestamp calibratedAt{};
    std::vector<StreamIntrinsics> streamIntrinsics{};
    std::vector<FramedTransform3> interStreamExtrinsics{};
};

// One zero-copy image frame in transport-owned shared memory.
struct CameraFrame {
    CameraId cameraId{};
    StreamId streamId{};
    FrameId frameId{};
    uint64_t sequence{};
    Uptime sampledAt{};
    ::rosa::direct::InlineOptional<uint64_t> calibrationRevision{};
    uint32_t widthPx{};
    uint32_t heightPx{};
    FrameEncoding encoding{};
    uint32_t rowStrideBytes{};

    CameraFrame() = default;
    CameraFrame(const CameraFrame&) = default;
    CameraFrame& operator=(const CameraFrame&) = default;
    CameraFrame(CameraFrame&&) noexcept = default;
    CameraFrame& operator=(CameraFrame&&) noexcept = default;

    gsl::span<const uint8_t> data() const noexcept {
        return data_;
    }
    gsl::span<uint8_t> data() noexcept {
        return data_;
    }

    bool valid() const noexcept;

   private:
    friend class detail::CameraFrameBinder;
    gsl::span<uint8_t> data_{};
    uint64_t syncGroupId_{0};
};

// Zero-copy synchronized (or software-paired) frame set ordered to match
// requested streamIds. Move-only because Lease<CameraFrame> is move-only.
struct CameraFrameSet {
    std::vector<::rosa::direct::Lease<CameraFrame>> frames{};
    // Always true for single-stream sets; true for multi-stream sets only when
    // the driver produced hardware-synchronized frames with a matching sync group.
    bool hardwareSynced{false};
};

using CameraFailure = ::rosa::ErrorInfo<::rosa::remote::TransportError>;
using CameraOpFailure = ::rosa::ErrorInfo<::rosa::ErrorSet<CameraError, ::rosa::remote::TransportError>>;
using CameraResult = ::tl::expected<void, CameraOpFailure>;
using CameraStatusView = ::rosa::StateView<CameraStatus, ::rosa::remote::TransportError>;
using CameraCalibrationView = ::rosa::StateView<::tl::optional<CameraCalibration>, ::rosa::remote::TransportError>;

// Default capture deadline when timeout is omitted (allows cold-start activation).
inline constexpr std::chrono::nanoseconds kDefaultCaptureTimeout = std::chrono::seconds(5);

// Move-only zero-copy stream of CameraFrameSet with RAII demand-driven stream
// activation. Destroying or closing the stream releases its stream demand
// without blocking on an IPC RPC.
class CameraFrameStream final {
   public:
    using FailureType = CameraFailure;

    CameraFrameStream() = default;
    CameraFrameStream(const CameraFrameStream&) = delete;
    CameraFrameStream& operator=(const CameraFrameStream&) = delete;
    CameraFrameStream(CameraFrameStream&&) noexcept;
    CameraFrameStream& operator=(CameraFrameStream&&) noexcept;
    ~CameraFrameStream();

    explicit operator bool() const noexcept;

    ::tl::expected<CameraFrameSet, FailureType> read(std::chrono::nanoseconds timeout);
    ::tl::expected<::tl::optional<CameraFrameSet>, FailureType> tryRead();
    ::tl::expected<::rosa::hardware::direct::Listener, FailureType> listen(
        std::function<void(CameraFrameSet)> onFrames, std::function<void(const FailureType&)> onError = {});
    void close() noexcept;

   private:
    friend class detail::CameraFrameStreamAccess;
    struct Impl;
    explicit CameraFrameStream(std::shared_ptr<Impl> impl) noexcept;
    std::shared_ptr<Impl> impl_;
};

// The on-board cameras. Thread-safe. Readers, leases and views stay valid after
// the service is destroyed.
class CameraService {
   protected:
    CameraService() = default;

   public:
    using FailureType = CameraFailure;
    using OpFailureType = CameraOpFailure;
    CameraService(const CameraService&) = delete;
    CameraService& operator=(const CameraService&) = delete;
    CameraService(CameraService&&) = delete;
    CameraService& operator=(CameraService&&) = delete;
    virtual ~CameraService() = default;

    virtual ::tl::expected<std::vector<CameraDescriptor>, FailureType> listDescriptors() const = 0;
    virtual ::tl::expected<::tl::optional<CameraDescriptor>, FailureType> queryDescriptor(
        std::string_view cameraId) const = 0;

    virtual ::tl::expected<CameraStatusView, OpFailureType> observeStatus(std::string_view cameraId) const = 0;
    virtual ::tl::expected<CameraCalibrationView, OpFailureType> observeCalibration(
        std::string_view cameraId) const = 0;

    // Continuously streams zero-copy frame sets ordered to match streamIds.
    // Activates requested streams on demand for the lifetime of the returned stream.
    virtual ::tl::expected<CameraFrameStream, OpFailureType> observeFrames(
        std::string_view cameraId, gsl::span<const std::string_view> streamIds) const = 0;
    ::tl::expected<CameraFrameStream, OpFailureType> observeFrames(
        std::string_view cameraId, std::initializer_list<std::string_view> streamIds) const {
        return observeFrames(cameraId, gsl::span<const std::string_view>(streamIds.begin(), streamIds.size()));
    }

    // Captures the next zero-copy frame set ordered to match streamIds.
    virtual ::tl::expected<CameraFrameSet, OpFailureType> captureFrames(
        std::string_view cameraId, gsl::span<const std::string_view> streamIds,
        ::tl::optional<std::chrono::nanoseconds> timeout = ::tl::nullopt) const = 0;
    ::tl::expected<CameraFrameSet, OpFailureType> captureFrames(
        std::string_view cameraId, std::initializer_list<std::string_view> streamIds,
        ::tl::optional<std::chrono::nanoseconds> timeout = ::tl::nullopt) const {
        return captureFrames(cameraId, gsl::span<const std::string_view>(streamIds.begin(), streamIds.size()), timeout);
    }

    virtual ::tl::expected<StreamProfile, OpFailureType> queryStreamProfile(std::string_view cameraId,
                                                                            std::string_view streamId) const = 0;
    virtual CameraResult setStreamProfile(std::string_view cameraId, std::string_view streamId,
                                          const StreamProfile& profile) = 0;
};

// One camera; the on-board counterpart of ::rosa::hardware::Camera.
class Camera final {
   public:
    using FailureType = CameraFailure;
    using OpFailureType = CameraOpFailure;

    Camera(std::shared_ptr<CameraService> service, std::string cameraId);
    Camera(const Camera&) = delete;
    Camera& operator=(const Camera&) = delete;
    Camera(Camera&&) = delete;
    Camera& operator=(Camera&&) = delete;
    ~Camera();

    const std::string& cameraId() const noexcept;

    ::tl::expected<CameraDescriptor, OpFailureType> queryDescriptor() const;
    ::tl::expected<CameraStatusView, OpFailureType> status() const;
    ::tl::expected<CameraCalibrationView, OpFailureType> calibration() const;

    ::tl::expected<CameraFrameStream, OpFailureType> observeFrames(gsl::span<const std::string_view> streamIds) const;
    ::tl::expected<CameraFrameStream, OpFailureType> observeFrames(
        std::initializer_list<std::string_view> streamIds) const {
        return observeFrames(gsl::span<const std::string_view>(streamIds.begin(), streamIds.size()));
    }

    ::tl::expected<CameraFrameSet, OpFailureType> captureFrames(
        gsl::span<const std::string_view> streamIds,
        ::tl::optional<std::chrono::nanoseconds> timeout = ::tl::nullopt) const;
    ::tl::expected<CameraFrameSet, OpFailureType> captureFrames(
        std::initializer_list<std::string_view> streamIds,
        ::tl::optional<std::chrono::nanoseconds> timeout = ::tl::nullopt) const {
        return captureFrames(gsl::span<const std::string_view>(streamIds.begin(), streamIds.size()), timeout);
    }

    ::tl::expected<StreamProfile, OpFailureType> queryStreamProfile(std::string_view streamId) const;
    CameraResult setStreamProfile(std::string_view streamId, const StreamProfile& profile);

   private:
    const std::shared_ptr<CameraService> service_;
    const std::string cameraId_;
};

} // namespace rosa::hardware::direct

namespace rosa::direct {
template <>
struct IsReadView<::rosa::hardware::direct::CameraFrame> : std::true_type {};
} // namespace rosa::direct
static_assert(std::is_trivially_copyable_v<::rosa::hardware::direct::CameraFrame>);
