#include "rosa/hardware/direct/detail/Iceoryx2Streams.h"

#include <iox2/iceoryx2.hpp>
#include <utility>

#include "rosa/direct/detail/HandleFactory.h"
#include "rosa/direct/detail/Iceoryx2Reader.h"
#include "rosa/hardware/direct/detail/Iceoryx2Protocol.h"

namespace rosa::hardware::direct::detail {
namespace {
using ::rosa::direct::detail::HandleFactory;
using StatesCore = ::rosa::direct::detail::Iceoryx2ReaderCore<JointStateGroup, void, JointStates>;
using StatusesCore = ::rosa::direct::detail::Iceoryx2ReaderCore<JointStatusGroup, void, JointStatusGroup>;
using FrameCore = ::rosa::direct::detail::Iceoryx2ReaderCore<::iox2::bb::Slice<uint8_t>, FrameHeader, CameraFrame>;
using ScanCore = ::rosa::direct::detail::Iceoryx2ReaderCore<::iox2::bb::Slice<float>, ScanHeader, LaserScan>;

// The header is copied into the lease's private view, then checked there, so a
// peer rewriting shared memory cannot change what was checked.
const CameraFrame* mapFrame(const FrameCore::Sample& sample, CameraFrame& view) {
    const FrameHeader header = sample.user_header();
    const auto payload = sample.payload();
    if (header.isBigEndian > 1)
        return nullptr;
    view.streamId = header.streamId;
    view.frameId = header.frameId;
    view.timestamp = header.timestamp;
    view.height = header.height;
    view.width = header.width;
    view.encoding = header.encoding;
    view.isBigEndian = header.isBigEndian == 1;
    view.step = header.step;
    CameraFrameBinder::bind(view, gsl::span<const uint8_t>(payload.data(), payload.number_of_elements()));
    return view.valid() ? &view : nullptr;
}

// As for frames: the header is checked in the lease's private view.
const LaserScan* mapScan(const ScanCore::Sample& sample, LaserScan& view) {
    const ScanHeader header = sample.user_header();
    const auto payload = sample.payload();
    const uint64_t ranges = header.rangeCount;
    const uint64_t intensities = header.intensityCount;
    if (ranges + intensities != payload.number_of_elements() || (intensities != 0 && intensities != ranges))
        return nullptr;
    view.sensorId = header.sensorId;
    view.frameId = header.frameId;
    view.timestamp = header.timestamp;
    view.angleMin = header.angleMin;
    view.angleMax = header.angleMax;
    view.angleIncrement = header.angleIncrement;
    view.timeIncrement = header.timeIncrement;
    view.scanTime = header.scanTime;
    view.rangeMin = header.rangeMin;
    view.rangeMax = header.rangeMax;
    LaserScanBinder::bind(view, gsl::span<const float>(payload.data(), ranges),
                          gsl::span<const float>(payload.data() + ranges, intensities));
    return view.valid() ? &view : nullptr;
}

// A fixed value valid() in place, as joint statuses.
template <class Value>
tl::expected<::rosa::direct::Reader<Value>, Failure<TransportError>> openChecked(const std::string& name) {
    using Core = ::rosa::direct::detail::Iceoryx2ReaderCore<Value, void, Value>;
    auto core = Core::open(name, readyName(name), [](const typename Core::Sample& sample, Value&) {
        const auto& value = sample.payload();
        return value.valid() ? &value : nullptr;
    });
    if (!core)
        return tl::make_unexpected(core.error());
    return HandleFactory::makeReader<Value>(std::move(*core));
}

// Hands out the shared value as it is; the consumer copies and converts it.
template <class Wire>
tl::expected<::rosa::direct::Reader<Wire>, Failure<TransportError>> openRawState(const std::string& name) {
    using Core = ::rosa::direct::detail::Iceoryx2ReaderCore<Wire, void, Wire>;
    auto core =
        Core::open(name, readyName(name), [](const typename Core::Sample& sample, Wire&) { return &sample.payload(); });
    if (!core)
        return tl::make_unexpected(core.error());
    return HandleFactory::makeReader<Wire>(std::move(*core));
}
} // namespace

tl::expected<::rosa::direct::Reader<JointStates>, Failure<TransportError>> openIceoryx2JointStates(
    const std::string& deviceId, std::shared_ptr<const JointSelection> selection) {
    const auto name = jointStatesName(deviceId);
    auto core = StatesCore::open(
        name, readyName(name), [selection = std::move(selection)](const StatesCore::Sample& sample, JointStates& view) {
            return mapStates(*selection, sample.payload(), view);
        });
    if (!core)
        return tl::make_unexpected(core.error());
    return HandleFactory::makeReader<JointStates>(std::move(*core));
}

tl::expected<::rosa::direct::Reader<JointStatusGroup>, Failure<TransportError>> openIceoryx2JointStatuses(
    const std::string& deviceId) {
    const auto name = jointStatusesName(deviceId);
    auto core = StatusesCore::open(name, readyName(name), [](const StatusesCore::Sample& sample, JointStatusGroup&) {
        const auto& group = sample.payload();
        return group.valid() ? &group : nullptr;
    });
    if (!core)
        return tl::make_unexpected(core.error());
    return HandleFactory::makeReader<JointStatusGroup>(std::move(*core));
}

tl::expected<::rosa::direct::Reader<CameraFrame>, Failure<TransportError>> openIceoryx2CameraFrames(
    std::string_view cameraId, std::string_view streamId) {
    const auto name = cameraFramesName(cameraId, streamId);
    auto core = FrameCore::open(name, readyName(name), &mapFrame);
    if (!core)
        return tl::make_unexpected(core.error());
    return HandleFactory::makeReader<CameraFrame>(std::move(*core));
}

tl::expected<::rosa::direct::Reader<CameraDeviceInfoWire>, Failure<TransportError>> openIceoryx2CameraInfo(
    std::string_view cameraId) {
    return openRawState<CameraDeviceInfoWire>(cameraInfoName(cameraId));
}

tl::expected<::rosa::direct::Reader<CameraStatusWire>, Failure<TransportError>> openIceoryx2CameraStatus(
    std::string_view cameraId) {
    return openRawState<CameraStatusWire>(cameraStatusName(cameraId));
}

tl::expected<::rosa::direct::Reader<StreamSettingsWire>, Failure<TransportError>> openIceoryx2StreamSettings(
    std::string_view cameraId, std::string_view streamId) {
    return openRawState<StreamSettingsWire>(cameraSettingsName(cameraId, streamId));
}

tl::expected<::rosa::direct::Reader<CameraCalibrationWire>, Failure<TransportError>> openIceoryx2Calibration(
    std::string_view cameraId, std::string_view streamId) {
    return openRawState<CameraCalibrationWire>(cameraCalibrationName(cameraId, streamId));
}

tl::expected<::rosa::direct::Reader<Odometry>, Failure<TransportError>> openIceoryx2Odometry() {
    return openChecked<Odometry>(chassisName(kChassisOdometry));
}

tl::expected<::rosa::direct::Reader<LaserScan>, Failure<TransportError>> openIceoryx2LaserScans(
    std::string_view sensorId) {
    const auto name = lidar2dName(sensorId, kLidar2DScans);
    auto core = ScanCore::open(name, readyName(name), &mapScan);
    if (!core)
        return tl::make_unexpected(core.error());
    return HandleFactory::makeReader<LaserScan>(std::move(*core));
}

tl::expected<::rosa::direct::Reader<ImuMeasurement>, Failure<TransportError>> openIceoryx2ImuMeasurements(
    std::string_view sensorId) {
    return openChecked<ImuMeasurement>(imuName(sensorId, kImuMeasurements));
}

tl::expected<::rosa::direct::Reader<ChassisDeviceInfoWire>, Failure<TransportError>> openIceoryx2ChassisInfo() {
    return openRawState<ChassisDeviceInfoWire>(chassisName(kChassisInfo));
}

tl::expected<::rosa::direct::Reader<ChassisStatusWire>, Failure<TransportError>> openIceoryx2ChassisStatus() {
    return openRawState<ChassisStatusWire>(chassisName(kChassisStatus));
}

tl::expected<::rosa::direct::Reader<Lidar2DDeviceInfoWire>, Failure<TransportError>> openIceoryx2Lidar2DInfo(
    std::string_view sensorId) {
    return openRawState<Lidar2DDeviceInfoWire>(lidar2dName(sensorId, kSensorInfo));
}

tl::expected<::rosa::direct::Reader<Lidar2DStatusWire>, Failure<TransportError>> openIceoryx2Lidar2DStatus(
    std::string_view sensorId) {
    return openRawState<Lidar2DStatusWire>(lidar2dName(sensorId, kSensorStatus));
}

tl::expected<::rosa::direct::Reader<ImuDeviceInfoWire>, Failure<TransportError>> openIceoryx2ImuInfo(
    std::string_view sensorId) {
    return openRawState<ImuDeviceInfoWire>(imuName(sensorId, kSensorInfo));
}

tl::expected<::rosa::direct::Reader<ImuSensorStatusWire>, Failure<TransportError>> openIceoryx2ImuStatus(
    std::string_view sensorId) {
    return openRawState<ImuSensorStatusWire>(imuName(sensorId, kSensorStatus));
}

} // namespace rosa::hardware::direct::detail
