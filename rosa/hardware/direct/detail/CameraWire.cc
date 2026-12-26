#include "rosa/hardware/direct/detail/CameraWire.h"

#include <algorithm>
#include <cmath>
#include <utility>

#include "rosa/hardware/direct/detail/WireValues.h"

namespace rosa::hardware::direct::detail {
namespace {
using wire::assign;
using wire::flag;
using wire::read;

bool allFinite(const std::vector<double>& values) noexcept {
    for (double value : values)
        if (!std::isfinite(value))
            return false;
    return true;
}
} // namespace

bool toWire(const StreamProfile& value, StreamProfileWire& wire) {
    wire = StreamProfileWire{};
    wire.widthPx = value.widthPx;
    wire.heightPx = value.heightPx;
    wire.frameRateHz = value.frameRateHz;
    wire.depthRangeMode = value.depthRangeMode;
    return assign(wire.encoding, value.encoding);
}

bool toWire(const CameraDescriptor& value, CameraDescriptorWire& wire) {
    wire = CameraDescriptorWire{};
    wire.supportsHardwareSync = flag(value.supportsHardwareSync);
    if (!assign(wire.cameraId, value.cameraId) || !assign(wire.mountingFrameId, value.mountingFrameId) ||
        !assign(wire.vendor, value.vendor) || !assign(wire.model, value.model))
        return false;
    for (const auto& stream : value.supportedStreams) {
        StreamDescriptorWire sw;
        sw.modality = stream.modality;
        sw.viewpoint = stream.viewpoint;
        if (!assign(sw.streamId, stream.streamId) || !assign(sw.opticalFrameId, stream.opticalFrameId))
            return false;
        for (const auto& profile : stream.supportedProfiles) {
            StreamProfileWire pw;
            if (!toWire(profile, pw) || !sw.supportedProfiles.tryPushBack(pw))
                return false;
        }
        for (const auto& range : stream.depthRanges) {
            DepthRangeWire rw;
            rw.mode = range.mode;
            rw.minDepthMeter = range.minDepthMeter;
            rw.maxDepthMeter = range.maxDepthMeter;
            if (!sw.depthRanges.tryPushBack(rw))
                return false;
        }
        if (!wire.supportedStreams.tryPushBack(sw))
            return false;
    }
    return true;
}

bool toWire(const CameraStatus& value, CameraStatusWire& wire) {
    wire = CameraStatusWire{};
    wire.sampledAt = value.sampledAt;
    wire.state = value.state;
    if (!assign(wire.cameraId, value.cameraId))
        return false;
    std::vector<std::string> sorted(value.activeStreams.begin(), value.activeStreams.end());
    std::sort(sorted.begin(), sorted.end());
    for (const auto& stream : sorted) {
        StreamId id;
        if (!id.tryAssign(stream) || !wire.activeStreams.tryPushBack(id))
            return false;
    }
    return true;
}

bool toWire(const ::tl::optional<CameraCalibration>& value, CameraCalibrationWire& wire) {
    wire = CameraCalibrationWire{};
    if (!value) {
        wire.hasValue = 0;
        return true;
    }
    wire.hasValue = 1;
    wire.revision = value->revision;
    wire.calibratedAt = value->calibratedAt;
    for (const auto& si : value->streamIntrinsics) {
        StreamIntrinsicsWire siw;
        siw.intrinsics.widthPx = si.intrinsics.widthPx;
        siw.intrinsics.heightPx = si.intrinsics.heightPx;
        if (!assign(siw.streamId, si.streamId) || !assign(siw.opticalFrameId, si.opticalFrameId) ||
            !assign(siw.intrinsics.distortionModel, si.intrinsics.distortionModel) ||
            !assign(siw.intrinsics.distortionCoeffs, si.intrinsics.distortionCoeffs) ||
            !assign(siw.intrinsics.intrinsicMatrixK, si.intrinsics.intrinsicMatrixK))
            return false;
        if (!wire.streamIntrinsics.tryPushBack(siw))
            return false;
    }
    for (const auto& ex : value->interStreamExtrinsics) {
        FramedTransform3Wire exw;
        exw.transform = ex.transform;
        if (!assign(exw.parentFrameId, ex.parentFrameId) || !assign(exw.childFrameId, ex.childFrameId))
            return false;
        if (!wire.interStreamExtrinsics.tryPushBack(exw))
            return false;
    }
    return true;
}

::tl::optional<StreamProfile> fromWire(const StreamProfileWire& wire) {
    StreamProfile value;
    value.widthPx = wire.widthPx;
    value.heightPx = wire.heightPx;
    value.frameRateHz = wire.frameRateHz;
    if (!read(wire.encoding, value.encoding, false) || !read(wire.depthRangeMode, value.depthRangeMode))
        return ::tl::nullopt;
    if (value.depthRangeMode && !knownEnumerator(*value.depthRangeMode))
        return ::tl::nullopt;
    return value;
}

::tl::optional<CameraDescriptor> fromWire(const CameraDescriptorWire& wire) {
    CameraDescriptor value;
    if (!read(wire.cameraId, value.cameraId, true) || !read(wire.mountingFrameId, value.mountingFrameId, false) ||
        !read(wire.vendor, value.vendor) || !read(wire.model, value.model) ||
        !read(wire.supportsHardwareSync, value.supportsHardwareSync) || !wire.supportedStreams.isValid())
        return ::tl::nullopt;
    for (const auto& sw : wire.supportedStreams.view()) {
        StreamDescriptor sd;
        sd.modality = sw.modality;
        sd.viewpoint = sw.viewpoint;
        if (!read(sw.streamId, sd.streamId, true) || !read(sw.opticalFrameId, sd.opticalFrameId, false) ||
            !knownEnumerator(sw.modality) || !knownEnumerator(sw.viewpoint) || !sw.supportedProfiles.isValid() ||
            !sw.depthRanges.isValid())
            return ::tl::nullopt;
        for (const auto& pw : sw.supportedProfiles.view()) {
            auto profile = fromWire(pw);
            if (!profile)
                return ::tl::nullopt;
            sd.supportedProfiles.push_back(std::move(*profile));
        }
        for (const auto& rw : sw.depthRanges.view()) {
            DepthRange dr;
            if (!read(rw.mode, dr.mode))
                return ::tl::nullopt;
            if (dr.mode && !knownEnumerator(*dr.mode))
                return ::tl::nullopt;
            if (!std::isfinite(rw.minDepthMeter) || !std::isfinite(rw.maxDepthMeter) || rw.minDepthMeter <= 0.0 ||
                rw.minDepthMeter > rw.maxDepthMeter)
                return ::tl::nullopt;
            dr.minDepthMeter = rw.minDepthMeter;
            dr.maxDepthMeter = rw.maxDepthMeter;
            sd.depthRanges.push_back(dr);
        }
        value.supportedStreams.push_back(std::move(sd));
    }
    return value;
}

::tl::optional<CameraStatus> fromWire(const CameraStatusWire& wire) {
    CameraStatus value;
    value.sampledAt = wire.sampledAt;
    value.state = wire.state;
    if (!validUptime(wire.sampledAt) || !knownEnumerator(wire.state) || !read(wire.cameraId, value.cameraId, true) ||
        !wire.activeStreams.isValid())
        return ::tl::nullopt;
    for (const auto& stream : wire.activeStreams.view()) {
        std::string id;
        if (!read(stream, id, true))
            return ::tl::nullopt;
        value.activeStreams.insert(std::move(id));
    }
    return value;
}

::tl::optional<::tl::optional<CameraCalibration>> fromWire(const CameraCalibrationWire& wire) {
    if (wire.hasValue > 1)
        return ::tl::nullopt;
    if (wire.hasValue == 0)
        return ::tl::optional<::tl::optional<CameraCalibration>>(::tl::optional<CameraCalibration>{});
    CameraCalibration value;
    value.revision = wire.revision;
    value.calibratedAt = wire.calibratedAt;
    if (!wire.streamIntrinsics.isValid() || !wire.interStreamExtrinsics.isValid())
        return ::tl::nullopt;
    for (const auto& siw : wire.streamIntrinsics.view()) {
        StreamIntrinsics si;
        si.intrinsics.widthPx = siw.intrinsics.widthPx;
        si.intrinsics.heightPx = siw.intrinsics.heightPx;
        if (!read(siw.streamId, si.streamId, true) || !read(siw.opticalFrameId, si.opticalFrameId, false) ||
            !read(siw.intrinsics.distortionModel, si.intrinsics.distortionModel, false) ||
            !read(siw.intrinsics.distortionCoeffs, si.intrinsics.distortionCoeffs) ||
            !read(siw.intrinsics.intrinsicMatrixK, si.intrinsics.intrinsicMatrixK))
            return ::tl::nullopt;
        value.streamIntrinsics.push_back(std::move(si));
    }
    for (const auto& exw : wire.interStreamExtrinsics.view()) {
        FramedTransform3 ex;
        ex.transform = exw.transform;
        if (!read(exw.parentFrameId, ex.parentFrameId, true) || !read(exw.childFrameId, ex.childFrameId, true) ||
            !::rosa::spatial::direct::finite(ex.transform))
            return ::tl::nullopt;
        value.interStreamExtrinsics.push_back(std::move(ex));
    }
    if (!validCalibrationData(value))
        return ::tl::nullopt;
    return ::tl::optional<::tl::optional<CameraCalibration>>(::tl::optional<CameraCalibration>(std::move(value)));
}

bool validCalibrationData(const CameraCalibration& calibration) noexcept {
    if (calibration.streamIntrinsics.size() > kMaxStreams ||
        calibration.interStreamExtrinsics.size() > kMaxInterStreamExtrinsics)
        return false;
    for (size_t i = 0; i < calibration.streamIntrinsics.size(); ++i) {
        const auto& si = calibration.streamIntrinsics[i];
        if (si.streamId.empty() || si.streamId.size() > kMaxStreamIdLength ||
            si.opticalFrameId.size() > kMaxTextLength || si.intrinsics.widthPx == 0 || si.intrinsics.heightPx == 0 ||
            si.intrinsics.distortionModel.size() > kMaxTextLength ||
            si.intrinsics.distortionCoeffs.size() > kMaxDistortionCoefficients ||
            si.intrinsics.intrinsicMatrixK.size() != 9 || !allFinite(si.intrinsics.distortionCoeffs) ||
            !allFinite(si.intrinsics.intrinsicMatrixK))
            return false;
        for (size_t j = 0; j < i; ++j)
            if (calibration.streamIntrinsics[j].streamId == si.streamId)
                return false;
    }
    for (const auto& ex : calibration.interStreamExtrinsics) {
        if (ex.parentFrameId.empty() || ex.parentFrameId.size() > kMaxTextLength || ex.childFrameId.empty() ||
            ex.childFrameId.size() > kMaxTextLength || !::rosa::spatial::direct::finite(ex.transform))
            return false;
    }
    return true;
}

bool sameProfile(const StreamProfile& left, const StreamProfile& right) noexcept {
    return left.widthPx == right.widthPx && left.heightPx == right.heightPx && left.frameRateHz == right.frameRateHz &&
           left.encoding == right.encoding && left.depthRangeMode == right.depthRangeMode;
}

} // namespace rosa::hardware::direct::detail
