#pragma once

#include <stdint.h>

#include <string>
#include <string_view>
#include <tl/optional.hpp>
#include <type_traits>

#include "rosa/direct/Values.h"
#include "rosa/hardware/direct/Camera.h"
#include "rosa/hardware/direct/detail/WireValues.h"

// Wire schema of the iceoryx2 direct camera binding: fixed-size, pointer-free
// mirrors of the public camera values. Both ends must be built from the same
// revision; layouts change together with the v1 prefix. Received bytes are
// untrusted: read them once into private memory, then convert with fromWire,
// which checks every length, enumerator, flag byte and number.
namespace rosa::hardware::direct::detail {

using CameraId = ::rosa::direct::InplaceString<kMaxCameraIdLength>;
using CameraText = ::rosa::direct::InplaceString<kMaxTextLength>;
using StreamIds = ::rosa::direct::InplaceVector<StreamId, kMaxStreams>;

struct StreamDescriptorWire {
    StreamId streamId{};
    StreamType type{};
    Viewpoint viewpoint{};
};
struct CameraDeviceInfoWire {
    CameraId cameraId{};
    CameraType type{};
    ::rosa::direct::InplaceOptional<CameraText> vendor{};
    ::rosa::direct::InplaceOptional<CameraText> model{};
    ::rosa::direct::InplaceVector<StreamDescriptorWire, kMaxStreams> supportedStreams{};
};
struct CameraStatusWire {
    CameraId cameraId{};
    CameraTimestamp timestamp{};
    CameraState state{};
    StreamIds activeStreams{};
};
struct StreamProfileWire {
    StreamId streamId{};
    StreamType type{};
    Viewpoint viewpoint{};
    uint32_t width{};
    uint32_t height{};
    uint32_t frameRate{};
    FrameEncoding encoding{};
};
// Flags travel as bytes, so a peer's 2 is rejected instead of being undefined.
struct StreamSettingsWire {
    StreamId streamId{};
    ::rosa::direct::InplaceOptional<uint8_t> autoExposure{};
    ::rosa::direct::InplaceOptional<uint32_t> exposureTimeUs{};
    ::rosa::direct::InplaceOptional<double> gain{};
    ::rosa::direct::InplaceOptional<uint8_t> autoWhiteBalance{};
    ::rosa::direct::InplaceOptional<uint32_t> whiteBalanceTemperature{};
};
struct RegionOfInterestWire {
    uint32_t xOffset{};
    uint32_t yOffset{};
    uint32_t height{};
    uint32_t width{};
    uint8_t doRectify{};
};
struct CameraCalibrationWire {
    StreamId streamId{};
    CameraText frameId{};
    CameraTimestamp timestamp{};
    uint32_t height{};
    uint32_t width{};
    CameraText distortionModel{};
    ::rosa::direct::InplaceVector<double, kMaxDistortionCoefficients> d{};
    ::rosa::direct::InplaceVector<double, 9> k{};
    ::rosa::direct::InplaceVector<double, 9> r{};
    ::rosa::direct::InplaceVector<double, 12> p{};
    uint32_t binningX{};
    uint32_t binningY{};
    RegionOfInterestWire roi{};
};
// The user header of every frame sample; the payload is the pixels.
struct FrameHeader {
    StreamId streamId{};
    FrameId frameId{};
    CameraTimestamp timestamp{};
    uint32_t height{};
    uint32_t width{};
    FrameEncoding encoding{};
    uint8_t isBigEndian{};
    uint32_t step{};
};

// Replies that carry values; the others answer with the shared Reply.
struct StreamProfilesReply {
    int32_t transportError{};
    ::rosa::direct::InplaceVector<StreamProfileWire, kMaxStreamProfiles> profiles{};
};
struct StreamProfileReply {
    int32_t transportError{};
    ::rosa::direct::InplaceOptional<StreamProfileWire> profile{};
};
struct CameraCalibrationsReply {
    int32_t transportError{};
    ::rosa::direct::InplaceVector<CameraCalibrationWire, kMaxStreams> calibrations{};
};

static_assert(std::is_trivially_copyable<CameraDeviceInfoWire>::value, "wire type");
static_assert(std::is_trivially_copyable<CameraStatusWire>::value, "wire type");
static_assert(std::is_trivially_copyable<StreamProfileWire>::value, "wire type");
static_assert(std::is_trivially_copyable<StreamSettingsWire>::value, "wire type");
static_assert(std::is_trivially_copyable<CameraCalibrationWire>::value, "wire type");
static_assert(std::is_trivially_copyable<FrameHeader>::value, "wire type");
static_assert(std::is_trivially_copyable<StreamIds>::value, "wire type");
static_assert(std::is_trivially_copyable<StreamProfilesReply>::value, "wire type");
static_assert(std::is_trivially_copyable<StreamProfileReply>::value, "wire type");
static_assert(std::is_trivially_copyable<CameraCalibrationsReply>::value, "wire type");

// Public value to wire: false when a string or list exceeds the transport limits.
bool toWire(const CameraDeviceInfo& value, CameraDeviceInfoWire& wire);
bool toWire(const CameraStatus& value, CameraStatusWire& wire);
bool toWire(const StreamProfile& value, StreamProfileWire& wire);
bool toWire(const StreamSettings& value, StreamSettingsWire& wire);
bool toWire(const CameraCalibration& value, CameraCalibrationWire& wire);

// Wire to public value: nullopt unless every length, enumerator and flag
// byte is well formed. Numbers and the stream id of a profile, settings or
// calibration are passed as they are: whether they make sense is the
// servant's to decide (an unknown stream, validCalibrationData, a finite gain),
// and readers of states compare the stream id with the one they asked for.
::tl::optional<CameraDeviceInfo> fromWire(const CameraDeviceInfoWire& wire);
::tl::optional<CameraStatus> fromWire(const CameraStatusWire& wire);
::tl::optional<StreamProfile> fromWire(const StreamProfileWire& wire);
::tl::optional<StreamSettings> fromWire(const StreamSettingsWire& wire);
::tl::optional<CameraCalibration> fromWire(const CameraCalibrationWire& wire);

// Calibration data a camera accepts: k and r hold 9 values, p 12, d at most
// kMaxDistortionCoefficients, every value finite, height and width set, and
// the texts within the transport limits.
bool validCalibrationData(const CameraCalibration& calibration) noexcept;
// Whether settings name any parameter to set.
bool anyParameter(const StreamSettings& settings) noexcept;
// Every field of the profile and of its stream id, encoding included.
bool sameProfile(const StreamProfile& left, const StreamProfile& right) noexcept;

// Gives adapters write access to CameraFrame's private payload binding. A
// reader binds read-only memory; that is safe because readers only ever hand
// out const CameraFrame, whose data() is read-only.
class CameraFrameBinder {
   public:
    static void bind(CameraFrame& frame, gsl::span<uint8_t> data) noexcept {
        frame.data_ = data;
    }
    static void bind(CameraFrame& frame, gsl::span<const uint8_t> data) noexcept {
        frame.data_ = gsl::span<uint8_t>(const_cast<uint8_t*>(data.data()), data.size());
    }
};

} // namespace rosa::hardware::direct::detail
