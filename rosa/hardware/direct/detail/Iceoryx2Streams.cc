#include "rosa/hardware/direct/detail/Iceoryx2Streams.h"

#include <utility>

#include "rosa/direct/Domain.h"
#include "rosa/direct/Payload.h"
#include "rosa/direct/Topic.h"
#include "rosa/hardware/direct/DirectChannel.h"
#include "rosa/hardware/direct/detail/DirectRuntime.h"
#include "rosa/hardware/direct/detail/Iceoryx2Protocol.h"

namespace rosa::hardware::direct::detail {
namespace {

using FramePayload = ::rosa::direct::Framed<FrameHeader, uint8_t>;
using ScanPayload = ::rosa::direct::Framed<ScanHeader, float>;

template <class Payload, class T = typename ::rosa::direct::Subscriber<Payload>::ConstView,
          class Projector = std::nullptr_t>
tl::expected<::rosa::hardware::direct::Reader<T>, StreamFailure> openDirectStream(
    const std::string& name, ::rosa::direct::HistoryReplay replay,
    ::rosa::direct::PayloadValidator<Payload> validator = {}, Projector projector = nullptr) {
    auto domain = sharedDirectDomain();
    if (!domain)
        return tl::make_unexpected(domain.error());
    auto channel = parseDirectChannel(name);
    if (!channel)
        return tl::make_unexpected(channel.error());
    ::rosa::direct::SubscriberOptions opts;
    opts.historyReplay = replay;
    auto sub = (*domain)->template openSubscriber<Payload>(*channel, opts, std::move(validator));
    if (!sub)
        return tl::make_unexpected(mapDirectError(sub.error()));
    auto stats = sub->stats();
    if (!stats || !stats->publisherOpen)
        return tl::make_unexpected(StreamFailure(::rosa::remote::TransportError::kDisconnected));
    return makeDirectReader<Payload, T, Projector>(std::move(*sub), std::move(projector));
}

tl::expected<CameraFrame, ::rosa::direct::Error> projectFrame(
    const ::rosa::direct::ConstFramedView<FrameHeader, uint8_t>& sample) {
    const FrameHeader header = sample.header();
    const auto payload = sample.elements();
    CameraFrame view;
    view.cameraId = header.cameraId;
    view.streamId = header.streamId;
    view.frameId = header.frameId;
    view.sequence = header.sequence;
    view.sampledAt = header.sampledAt;
    view.calibrationRevision = header.calibrationRevision;
    view.widthPx = header.widthPx;
    view.heightPx = header.heightPx;
    view.encoding = header.encoding;
    view.rowStrideBytes = header.rowStrideBytes;
    CameraFrameBinder::bind(view, payload);
    CameraFrameBinder::setSyncGroupId(view, header.syncGroupId);
    if (!view.valid())
        return tl::make_unexpected(::rosa::direct::Error(::rosa::direct::ErrorReason::kValidationRejected));
    return view;
}

tl::expected<LaserScan, ::rosa::direct::Error> projectScan(
    const ::rosa::direct::ConstFramedView<ScanHeader, float>& sample) {
    const ScanHeader header = sample.header();
    const auto payload = sample.elements();
    const uint64_t ranges = header.rangeCount;
    const uint64_t intensities = header.intensityCount;
    if (ranges + intensities != payload.size() || (intensities != 0 && intensities != ranges))
        return tl::make_unexpected(::rosa::direct::Error(::rosa::direct::ErrorReason::kValidationRejected));
    LaserScan view;
    view.lidarId = header.lidarId;
    view.frameId = header.frameId;
    view.sequence = header.sequence;
    view.sampledAt = header.sampledAt;
    view.startAngleRad = header.startAngleRad;
    view.endAngleRad = header.endAngleRad;
    view.angleIncrementRad = header.angleIncrementRad;
    view.rayTimeIncrement = std::chrono::nanoseconds(header.rayTimeIncrementNs);
    view.scanDuration = std::chrono::nanoseconds(header.scanDurationNs);
    view.minRangeMeter = header.minRangeMeter;
    view.maxRangeMeter = header.maxRangeMeter;
    LaserScanBinder::bind(view, gsl::span<const float>(payload.data(), ranges),
                          gsl::span<const float>(payload.data() + ranges, intensities));
    if (!view.valid())
        return tl::make_unexpected(::rosa::direct::Error(::rosa::direct::ErrorReason::kValidationRejected));
    return view;
}

template <class Value>
tl::expected<::rosa::hardware::direct::Reader<Value>, StreamFailure> openChecked(const std::string& name,
                                                                                 ::rosa::direct::HistoryReplay replay) {
    return openDirectStream<::rosa::direct::Fixed<Value>, Value>(name, replay,
                                                                 [](const Value& value) { return value.valid(); });
}

template <class Wire>
tl::expected<::rosa::hardware::direct::Reader<Wire>, StreamFailure> openRawState(const std::string& name) {
    return openDirectStream<::rosa::direct::Fixed<Wire>, Wire>(name, ::rosa::direct::HistoryReplay::kRetained);
}

} // namespace

tl::expected<::rosa::hardware::direct::Reader<JointServiceInfoWire>, StreamFailure> openIceoryx2JointInfo(
    const std::string& deviceId) {
    return openRawState<JointServiceInfoWire>(jointInfoName(deviceId));
}

tl::expected<::rosa::hardware::direct::Reader<JointStates>, StreamFailure> openIceoryx2JointStates(
    const std::string& deviceId, std::shared_ptr<const JointSelection> selection) {
    return openDirectStream<::rosa::direct::Fixed<JointStateGroup>, JointStates>(
        jointStatesName(deviceId), ::rosa::direct::HistoryReplay::kRetained, {},
        [selection =
             std::move(selection)](const JointStateGroup& group) -> tl::expected<JointStates, ::rosa::direct::Error> {
            JointStates view;
            if (!mapStates(*selection, group, view))
                return tl::make_unexpected(::rosa::direct::Error(::rosa::direct::ErrorReason::kValidationRejected));
            return view;
        });
}

tl::expected<::rosa::hardware::direct::Reader<CameraFrame>, StreamFailure> openIceoryx2CameraFrames(
    std::string_view cameraId, std::string_view streamId) {
    return openDirectStream<FramePayload, CameraFrame>(cameraFramesName(cameraId, streamId),
                                                       ::rosa::direct::HistoryReplay::kNone, {}, &projectFrame);
}

tl::expected<::rosa::hardware::direct::Reader<CameraDescriptorWire>, StreamFailure> openIceoryx2CameraInfo(
    std::string_view cameraId) {
    return openRawState<CameraDescriptorWire>(cameraInfoName(cameraId));
}

tl::expected<::rosa::hardware::direct::Reader<CameraStatusWire>, StreamFailure> openIceoryx2CameraStatus(
    std::string_view cameraId) {
    return openRawState<CameraStatusWire>(cameraStatusName(cameraId));
}

tl::expected<::rosa::hardware::direct::Reader<CameraCalibrationWire>, StreamFailure> openIceoryx2CameraCalibration(
    std::string_view cameraId) {
    return openRawState<CameraCalibrationWire>(cameraCalibrationName(cameraId));
}

tl::expected<::rosa::hardware::direct::Reader<Odometry>, StreamFailure> openIceoryx2Odometry() {
    return openChecked<Odometry>(chassisName(kChassisOdometry), ::rosa::direct::HistoryReplay::kRetained);
}

tl::expected<::rosa::hardware::direct::Reader<LaserScan>, StreamFailure> openIceoryx2LaserScans(
    std::string_view lidarId) {
    return openDirectStream<ScanPayload, LaserScan>(lidar2dName(lidarId, kLidar2DScans),
                                                    ::rosa::direct::HistoryReplay::kNone, {}, &projectScan);
}

tl::expected<::rosa::hardware::direct::Reader<ImuMeasurement>, StreamFailure> openIceoryx2ImuMeasurements(
    std::string_view imuId) {
    return openChecked<ImuMeasurement>(imuName(imuId, kImuMeasurements), ::rosa::direct::HistoryReplay::kNone);
}

tl::expected<::rosa::hardware::direct::Reader<ChassisDescriptorWire>, StreamFailure> openIceoryx2ChassisInfo() {
    return openRawState<ChassisDescriptorWire>(chassisName(kChassisInfo));
}

tl::expected<::rosa::hardware::direct::Reader<ChassisStatusWire>, StreamFailure> openIceoryx2ChassisStatus() {
    return openRawState<ChassisStatusWire>(chassisName(kChassisStatus));
}

tl::expected<::rosa::hardware::direct::Reader<Lidar2DDescriptorWire>, StreamFailure> openIceoryx2Lidar2DInfo(
    std::string_view lidarId) {
    return openRawState<Lidar2DDescriptorWire>(lidar2dName(lidarId, kSensorInfo));
}

tl::expected<::rosa::hardware::direct::Reader<Lidar2DStatusWire>, StreamFailure> openIceoryx2Lidar2DStatus(
    std::string_view lidarId) {
    return openRawState<Lidar2DStatusWire>(lidar2dName(lidarId, kSensorStatus));
}

tl::expected<::rosa::hardware::direct::Reader<ImuDescriptorWire>, StreamFailure> openIceoryx2ImuInfo(
    std::string_view imuId) {
    return openRawState<ImuDescriptorWire>(imuName(imuId, kSensorInfo));
}

tl::expected<::rosa::hardware::direct::Reader<ImuStatusWire>, StreamFailure> openIceoryx2ImuStatus(
    std::string_view imuId) {
    return openRawState<ImuStatusWire>(imuName(imuId, kSensorStatus));
}

} // namespace rosa::hardware::direct::detail
