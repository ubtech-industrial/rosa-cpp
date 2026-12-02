#include "rosa/hardware/direct/detail/CameraWire.h"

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

bool toWire(const CameraDeviceInfo& value, CameraDeviceInfoWire& wire) {
    wire = CameraDeviceInfoWire{};
    wire.type = value.type;
    if (!assign(wire.cameraId, value.cameraId) || !assign(wire.vendor, value.vendor) ||
        !assign(wire.model, value.model))
        return false;
    for (const auto& stream : value.supportedStreams) {
        StreamDescriptorWire descriptor;
        if (!descriptor.streamId.assign(stream.streamId))
            return false;
        descriptor.type = stream.type;
        descriptor.viewpoint = stream.viewpoint;
        if (!wire.supportedStreams.push_back(descriptor))
            return false;
    }
    return true;
}

bool toWire(const CameraStatus& value, CameraStatusWire& wire) {
    wire = CameraStatusWire{};
    wire.timestamp = value.timestamp;
    wire.state = value.state;
    if (!assign(wire.cameraId, value.cameraId))
        return false;
    for (const auto& stream : value.activeStreams) {
        StreamId id;
        if (!id.assign(stream) || !wire.activeStreams.push_back(id))
            return false;
    }
    return true;
}

bool toWire(const StreamProfile& value, StreamProfileWire& wire) {
    wire = StreamProfileWire{};
    wire.type = value.type;
    wire.viewpoint = value.viewpoint;
    wire.width = value.width;
    wire.height = value.height;
    wire.frameRate = value.frameRate;
    return assign(wire.streamId, value.streamId) && assign(wire.encoding, value.encoding);
}

bool toWire(const StreamSettings& value, StreamSettingsWire& wire) {
    wire = StreamSettingsWire{};
    wire.autoExposure = flag(value.autoExposure);
    wire.exposureTimeUs = value.exposureTimeUs;
    wire.gain = value.gain;
    wire.autoWhiteBalance = flag(value.autoWhiteBalance);
    wire.whiteBalanceTemperature = value.whiteBalanceTemperature;
    return assign(wire.streamId, value.streamId);
}

bool toWire(const CameraCalibration& value, CameraCalibrationWire& wire) {
    wire = CameraCalibrationWire{};
    wire.timestamp = value.timestamp;
    wire.height = value.height;
    wire.width = value.width;
    wire.binningX = value.binningX;
    wire.binningY = value.binningY;
    wire.roi = RegionOfInterestWire{value.roi.xOffset, value.roi.yOffset, value.roi.width, value.roi.height,
                                    static_cast<uint8_t>(value.roi.doRectify ? 1 : 0)};
    return assign(wire.streamId, value.streamId) && assign(wire.frameId, value.frameId) &&
           assign(wire.distortionModel, value.distortionModel) && assign(wire.d, value.d) && assign(wire.k, value.k) &&
           assign(wire.r, value.r) && assign(wire.p, value.p);
}

::tl::optional<CameraDeviceInfo> fromWire(const CameraDeviceInfoWire& wire) {
    CameraDeviceInfo value;
    value.type = wire.type;
    if (!knownEnumerator(wire.type) || !read(wire.cameraId, value.cameraId, true) || !read(wire.vendor, value.vendor) ||
        !read(wire.model, value.model) || !wire.supportedStreams.valid())
        return ::tl::nullopt;
    for (const auto& stream : wire.supportedStreams) {
        StreamDescriptor descriptor;
        descriptor.type = stream.type;
        descriptor.viewpoint = stream.viewpoint;
        if (!read(stream.streamId, descriptor.streamId, true) || !knownEnumerator(stream.type) ||
            !knownEnumerator(stream.viewpoint))
            return ::tl::nullopt;
        value.supportedStreams.push_back(std::move(descriptor));
    }
    return value;
}

::tl::optional<CameraStatus> fromWire(const CameraStatusWire& wire) {
    CameraStatus value;
    value.timestamp = wire.timestamp;
    value.state = wire.state;
    if (!knownEnumerator(wire.state) || !read(wire.cameraId, value.cameraId, true) || !wire.activeStreams.valid())
        return ::tl::nullopt;
    for (const auto& stream : wire.activeStreams) {
        std::string id;
        if (!read(stream, id, true))
            return ::tl::nullopt;
        value.activeStreams.push_back(std::move(id));
    }
    return value;
}

::tl::optional<StreamProfile> fromWire(const StreamProfileWire& wire) {
    StreamProfile value;
    value.type = wire.type;
    value.viewpoint = wire.viewpoint;
    value.width = wire.width;
    value.height = wire.height;
    value.frameRate = wire.frameRate;
    if (!knownEnumerator(wire.type) || !knownEnumerator(wire.viewpoint) ||
        !read(wire.streamId, value.streamId, false) || !read(wire.encoding, value.encoding, false))
        return ::tl::nullopt;
    return value;
}

::tl::optional<StreamSettings> fromWire(const StreamSettingsWire& wire) {
    StreamSettings value;
    if (!read(wire.streamId, value.streamId, false) || !read(wire.autoExposure, value.autoExposure) ||
        !read(wire.exposureTimeUs, value.exposureTimeUs) || !read(wire.gain, value.gain) ||
        !read(wire.autoWhiteBalance, value.autoWhiteBalance) ||
        !read(wire.whiteBalanceTemperature, value.whiteBalanceTemperature))
        return ::tl::nullopt;
    return value;
}

::tl::optional<CameraCalibration> fromWire(const CameraCalibrationWire& wire) {
    CameraCalibration value;
    value.timestamp = wire.timestamp;
    value.height = wire.height;
    value.width = wire.width;
    value.binningX = wire.binningX;
    value.binningY = wire.binningY;
    if (wire.roi.doRectify > 1)
        return ::tl::nullopt;
    value.roi =
        RegionOfInterest{wire.roi.xOffset, wire.roi.yOffset, wire.roi.width, wire.roi.height, wire.roi.doRectify == 1};
    if (!read(wire.streamId, value.streamId, false) || !read(wire.frameId, value.frameId, false) ||
        !read(wire.distortionModel, value.distortionModel, false) || !read(wire.d, value.d) || !read(wire.k, value.k) ||
        !read(wire.r, value.r) || !read(wire.p, value.p))
        return ::tl::nullopt;
    return value;
}

bool validCalibrationData(const CameraCalibration& calibration) noexcept {
    return calibration.height > 0 && calibration.width > 0 && calibration.k.size() == 9 && calibration.r.size() == 9 &&
           calibration.p.size() == 12 && calibration.d.size() <= kMaxDistortionCoefficients &&
           allFinite(calibration.d) && allFinite(calibration.k) && allFinite(calibration.r) &&
           allFinite(calibration.p) && calibration.frameId.size() <= kMaxTextLength &&
           calibration.distortionModel.size() <= kMaxTextLength;
}

bool anyParameter(const StreamSettings& settings) noexcept {
    return settings.autoExposure || settings.exposureTimeUs || settings.gain || settings.autoWhiteBalance ||
           settings.whiteBalanceTemperature;
}

bool sameProfile(const StreamProfile& left, const StreamProfile& right) noexcept {
    return left.streamId == right.streamId && left.type == right.type && left.viewpoint == right.viewpoint &&
           left.width == right.width && left.height == right.height && left.frameRate == right.frameRate &&
           left.encoding == right.encoding;
}

} // namespace rosa::hardware::direct::detail
