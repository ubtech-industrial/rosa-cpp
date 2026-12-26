#pragma once

#include <stdint.h>

#include <string>
#include <string_view>
#include <tl/optional.hpp>
#include <type_traits>

#include "rosa/direct/Layout.h"
#include "rosa/direct/Payload.h"
#include "rosa/hardware/direct/Camera.h"
#include "rosa/hardware/direct/detail/WireValues.h"

namespace rosa::hardware::direct::detail {

using CameraText = ::rosa::direct::InlineString<kMaxTextLength>;
using StreamIds = ::rosa::direct::InlineVector<StreamId, kMaxStreams>;

struct DepthRangeWire {
    ::rosa::direct::InlineOptional<DepthRangeMode> mode{};
    double minDepthMeter{};
    double maxDepthMeter{};
};

struct StreamProfileWire {
    uint32_t widthPx{};
    uint32_t heightPx{};
    double frameRateHz{};
    FrameEncoding encoding{};
    ::rosa::direct::InlineOptional<DepthRangeMode> depthRangeMode{};
};

struct StreamDescriptorWire {
    StreamId streamId{};
    StreamModality modality{};
    Viewpoint viewpoint{};
    FrameId opticalFrameId{};
    ::rosa::direct::InlineVector<StreamProfileWire, kMaxStreamProfilesPerStream> supportedProfiles{};
    ::rosa::direct::InlineVector<DepthRangeWire, kMaxDepthRangesPerStream> depthRanges{};
};

struct CameraDescriptorWire {
    CameraDescriptorWire() noexcept {
    }
    CameraId cameraId{};
    FrameId mountingFrameId{};
    ::rosa::direct::InlineOptional<CameraText> vendor{};
    ::rosa::direct::InlineOptional<CameraText> model{};
    uint8_t supportsHardwareSync{};
    ::rosa::direct::InlineVector<StreamDescriptorWire, kMaxStreams> supportedStreams{};
};

struct CameraStatusWire {
    CameraStatusWire() noexcept {
    }
    CameraId cameraId{};
    Uptime sampledAt{};
    CameraState state{};
    StreamIds activeStreams{};
};

struct OpticalIntrinsicsWire {
    uint32_t widthPx{};
    uint32_t heightPx{};
    CameraText distortionModel{};
    ::rosa::direct::InlineVector<double, kMaxDistortionCoefficients> distortionCoeffs{};
    ::rosa::direct::InlineVector<double, 9> intrinsicMatrixK{};
};

struct StreamIntrinsicsWire {
    StreamId streamId{};
    FrameId opticalFrameId{};
    OpticalIntrinsicsWire intrinsics{};
};

struct FramedTransform3Wire {
    FrameId parentFrameId{};
    FrameId childFrameId{};
    ::rosa::spatial::direct::Transform3 transform{};
};

struct CameraCalibrationWire {
    CameraCalibrationWire() noexcept {
    }
    uint8_t hasValue{};
    uint64_t revision{};
    WallTimestamp calibratedAt{};
    ::rosa::direct::InlineVector<StreamIntrinsicsWire, kMaxStreams> streamIntrinsics{};
    ::rosa::direct::InlineVector<FramedTransform3Wire, kMaxInterStreamExtrinsics> interStreamExtrinsics{};
};

// User header of every frame sample; payload is the raw pixels.
struct FrameHeader {
    FrameHeader() noexcept {
    }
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
    uint64_t syncGroupId{};
};

struct SetStreamProfileRequest {
    StreamId streamId{};
    StreamProfileWire profile{};
};

struct StreamProfileReply {
    uint8_t accepted{};
    uint8_t hasDomainError{};
    int32_t domainError{};
    int32_t transportError{};
    StreamProfileWire profile{};
};

struct CameraLeaseRequest {
    uint64_t clientSessionId{};
    uint64_t requestId{};
    int64_t ttlNs{};
    StreamIds streamIds{};
};

struct CameraLeaseReply {
    uint8_t accepted{};
    uint8_t hasDomainError{};
    int32_t domainError{};
    int32_t transportError{};
    uint64_t hostGeneration{};
};

static_assert(std::is_trivially_copyable<DepthRangeWire>::value, "wire type");
static_assert(std::is_trivially_copyable<StreamProfileWire>::value, "wire type");
static_assert(std::is_trivially_copyable<StreamDescriptorWire>::value, "wire type");
static_assert(std::is_trivially_copyable<CameraDescriptorWire>::value, "wire type");
static_assert(std::is_trivially_copyable<CameraStatusWire>::value, "wire type");
static_assert(std::is_trivially_copyable<CameraCalibrationWire>::value, "wire type");
static_assert(std::is_trivially_copyable<FrameHeader>::value, "wire type");
static_assert(std::is_trivially_copyable<SetStreamProfileRequest>::value, "wire type");
static_assert(std::is_trivially_copyable<StreamProfileReply>::value, "wire type");
static_assert(std::is_trivially_copyable<CameraLeaseRequest>::value, "wire type");
static_assert(std::is_trivially_copyable<CameraLeaseReply>::value, "wire type");

bool toWire(const CameraDescriptor& value, CameraDescriptorWire& wire);
bool toWire(const CameraStatus& value, CameraStatusWire& wire);
bool toWire(const StreamProfile& value, StreamProfileWire& wire);
bool toWire(const ::tl::optional<CameraCalibration>& value, CameraCalibrationWire& wire);

::tl::optional<CameraDescriptor> fromWire(const CameraDescriptorWire& wire);
::tl::optional<CameraStatus> fromWire(const CameraStatusWire& wire);
::tl::optional<StreamProfile> fromWire(const StreamProfileWire& wire);
::tl::optional<::tl::optional<CameraCalibration>> fromWire(const CameraCalibrationWire& wire);

bool validCalibrationData(const CameraCalibration& calibration) noexcept;
bool sameProfile(const StreamProfile& left, const StreamProfile& right) noexcept;

class CameraFrameBinder {
   public:
    static void bind(CameraFrame& frame, gsl::span<uint8_t> data) noexcept {
        frame.data_ = data;
    }
    static void bind(CameraFrame& frame, gsl::span<const uint8_t> data) noexcept {
        frame.data_ = gsl::span<uint8_t>(const_cast<uint8_t*>(data.data()), data.size());
    }
    static void setSyncGroupId(CameraFrame& frame, uint64_t groupId) noexcept {
        frame.syncGroupId_ = groupId;
    }
    static uint64_t syncGroupId(const CameraFrame& frame) noexcept {
        return frame.syncGroupId_;
    }
};

} // namespace rosa::hardware::direct::detail

namespace rosa::direct {
template <>
struct LayoutTraits<::rosa::hardware::direct::detail::DepthRangeWire> {
    static constexpr uint64_t id = 0x524f534100130001ULL;
};
template <>
struct LayoutTraits<::rosa::hardware::direct::detail::StreamProfileWire> {
    static constexpr uint64_t id = 0x524f534100130002ULL;
};
template <>
struct LayoutTraits<::rosa::hardware::direct::detail::StreamDescriptorWire> {
    static constexpr uint64_t id = 0x524f534100130003ULL;
};
template <>
struct LayoutTraits<::rosa::hardware::direct::detail::CameraDescriptorWire> {
    static constexpr uint64_t id = 0x524f534100130004ULL;
};
template <>
struct LayoutTraits<::rosa::hardware::direct::detail::CameraStatusWire> {
    static constexpr uint64_t id = 0x524f534100130005ULL;
};
template <>
struct LayoutTraits<::rosa::hardware::direct::detail::CameraCalibrationWire> {
    static constexpr uint64_t id = 0x524f534100130006ULL;
};
template <>
struct LayoutTraits<::rosa::hardware::direct::detail::FrameHeader> {
    static constexpr uint64_t id = 0x524f534100130007ULL;
};
template <>
struct LayoutTraits<::rosa::hardware::direct::detail::SetStreamProfileRequest> {
    static constexpr uint64_t id = 0x524f534100130008ULL;
};
template <>
struct LayoutTraits<::rosa::hardware::direct::detail::StreamProfileReply> {
    static constexpr uint64_t id = 0x524f534100130009ULL;
};
template <>
struct LayoutTraits<::rosa::hardware::direct::detail::CameraLeaseRequest> {
    static constexpr uint64_t id = 0x524f53410013000aULL;
};
template <>
struct LayoutTraits<::rosa::hardware::direct::detail::CameraLeaseReply> {
    static constexpr uint64_t id = 0x524f53410013000bULL;
};
} // namespace rosa::direct
