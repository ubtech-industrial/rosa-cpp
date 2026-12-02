#include "rosa/hardware/direct/detail/ImuSensorServiceIceoryx2Proxy.h"

#include <utility>

#include "rosa/hardware/detail/ImuSensorServiceGatewayProxy.h"
#include "rosa/hardware/direct/detail/Iceoryx2Devices.h"
#include "rosa/hardware/direct/detail/Iceoryx2Protocol.h"
#include "rosa/hardware/direct/detail/Iceoryx2Streams.h"
#include "rosa/hardware/direct/detail/ImuWire.h"

namespace rosa::hardware::direct::detail {
namespace {
using ::rosa::direct::Lease;
using ::rosa::direct::Reader;

template <class Result, class Reason>
tl::unexpected<typename Result::error_type> reject(Reason reason) {
    return tl::make_unexpected(typename Result::error_type(reason));
}

using StatusFeed = StateFeed<ImuSensorStatusWire, ImuSensorStatus>;

// The request path to one unit; see RequestLinks.
struct Link : RequestLink {
    std::unique_ptr<RequestClient<CalibrateRequest, Reply>> calibrate;
};

bool validSensorId(std::string_view sensorId) noexcept {
    return !sensorId.empty() && sensorId.size() <= kMaxSensorIdLength;
}
} // namespace

struct ImuSensorServiceIceoryx2Proxy::Impl {
    explicit Impl(ImuProxyOptions opts)
        : options(opts),
          directory(kImuPrefix, kSensorInfo, kMaxSensorIdLength),
          infos([](std::string_view id) { return openIceoryx2ImuInfo(id); },
                [](const ImuDeviceInfoWire& wire, std::string_view id) {
                    auto info = fromWire(wire);
                    return info && info->sensorId == id && validInfo(*info) ? info : tl::nullopt;
                },
                opts.replyTimeout),
          links([](std::string_view id, std::string_view leaf) { return imuName(id, leaf); }, kSensorRequestsReady,
                [this](std::string_view id) { infos.forget(id); }, ::rosa::hardware::kImuSensorServiceServiceName) {
    }

    Expected<std::shared_ptr<StatusFeed>> openStatus(const std::string& id) {
        return openFeed<ImuSensorStatusWire, ImuSensorStatus>(
            openIceoryx2ImuStatus(id),
            [id](const ImuSensorStatusWire& wire) {
                auto status = fromWire(wire);
                return status && status->sensorId == id ? status : tl::nullopt;
            },
            [](const ImuSensorStatusWire& wire) { return static_cast<int>(wire.measurementsWritten); });
    }

    const ImuProxyOptions options;
    DeviceDirectory<ImuDeviceInfoWire> directory;
    DeviceInfos<ImuDeviceInfoWire, ImuDeviceInfo> infos;
    RequestLinks<Link> links;
    SharedFeeds<StatusFeed> statusFeeds;
};

ImuSensorServiceIceoryx2Proxy::ImuSensorServiceIceoryx2Proxy(ImuProxyOptions options)
    : impl_(std::make_shared<Impl>(options)) {
}

ImuSensorServiceIceoryx2Proxy::~ImuSensorServiceIceoryx2Proxy() = default;

tl::expected<std::vector<ImuDeviceInfo>, ImuSensorService::FailureType> ImuSensorServiceIceoryx2Proxy::listSensors() {
    auto ids = impl_->directory.list();
    if (!ids)
        return tl::make_unexpected(ids.error());
    return impl_->infos.list(*ids);
}

tl::expected<std::vector<std::string>, ImuSensorService::FailureType> ImuSensorServiceIceoryx2Proxy::listSensorIds() {
    return impl_->directory.list();
}

tl::expected<tl::optional<ImuDeviceInfo>, ImuSensorService::FailureType> ImuSensorServiceIceoryx2Proxy::getDeviceInfo(
    std::string_view sensorId) {
    if (!validSensorId(sensorId))
        return transportFailure(TransportError::kInvalidArgument);
    return impl_->infos.read(sensorId);
}

tl::expected<Reader<ImuMeasurement>, ImuSensorService::FailureType>
ImuSensorServiceIceoryx2Proxy::subscribeMeasurements(std::string_view sensorId) {
    if (!validSensorId(sensorId))
        return transportFailure(TransportError::kInvalidArgument);
    auto reader = openIceoryx2ImuMeasurements(sensorId);
    if (!reader && transportReason(reader.error()) == TransportError::kUnavailable)
        impl_->infos.forget(sensorId);
    return reader;
}

tl::expected<Lease<ImuMeasurement>, ImuSensorService::FailureType> ImuSensorServiceIceoryx2Proxy::getLatestMeasurement(
    std::string_view sensorId) {
    if (!validSensorId(sensorId))
        return transportFailure(TransportError::kInvalidArgument);
    const std::string id(sensorId);
    auto feed = impl_->statusFeeds.keep(id, [&] { return impl_->openStatus(id); });
    if (!feed)
        return tl::make_unexpected(feed.error());
    auto measurement = latestSample<ImuMeasurement>(**feed, impl_->options.replyTimeout,
                                                    [&] { return openIceoryx2ImuMeasurements(id); });
    if (!measurement && transportReason(measurement.error()) == TransportError::kUnavailable)
        impl_->infos.forget(id);
    return measurement;
}

tl::expected<ImuSensorStatusView, ImuSensorService::FailureType> ImuSensorServiceIceoryx2Proxy::observeStatus(
    std::string_view sensorId) {
    if (!validSensorId(sensorId))
        return transportFailure(TransportError::kInvalidArgument);
    auto info = impl_->infos.present(sensorId);
    if (!info)
        return tl::make_unexpected(info.error());
    const std::string id(sensorId);
    auto feed = impl_->statusFeeds.get(id, [&] { return impl_->openStatus(id); });
    if (!feed)
        return tl::make_unexpected(feed.error());
    return (*feed)->source.view(*feed);
}

CalibrateResult ImuSensorServiceIceoryx2Proxy::calibrateZeroBias(std::string_view sensorId,
                                                                 std::chrono::nanoseconds duration) {
    if (!validSensorId(sensorId) || duration.count() <= 0 || duration > kMaxCalibrationDuration)
        return reject<CalibrateResult>(TransportError::kInvalidArgument);
    // The host answers once the calibration ended.
    const auto timeout = duration + std::chrono::nanoseconds(impl_->options.replyTimeout);
    auto result = impl_->links.request(sensorId, &Link::calibrate, kImuCalibrateZeroBias,
                                       CalibrateRequest{static_cast<int64_t>(duration.count())}, timeout,
                                       [](const Reply& reply) { return resultOf<ImuCalibrationError>(reply); });
    if (!result)
        return reject<CalibrateResult>(transportReason(result.error()));
    return *result;
}

} // namespace rosa::hardware::direct::detail
