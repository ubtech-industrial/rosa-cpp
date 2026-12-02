#include "rosa/hardware/direct/detail/Lidar2DSensorServiceIceoryx2Proxy.h"

#include <utility>

#include "rosa/hardware/detail/Lidar2DSensorServiceGatewayProxy.h"
#include "rosa/hardware/direct/detail/Iceoryx2Devices.h"
#include "rosa/hardware/direct/detail/Iceoryx2Protocol.h"
#include "rosa/hardware/direct/detail/Iceoryx2Streams.h"
#include "rosa/hardware/direct/detail/Lidar2dWire.h"

namespace rosa::hardware::direct::detail {
namespace {
using ::rosa::direct::Lease;
using ::rosa::direct::Reader;

template <class Result, class Reason>
tl::unexpected<typename Result::error_type> reject(Reason reason) {
    return tl::make_unexpected(typename Result::error_type(reason, 0, "invalid lidar sensor id"));
}

template <class Result>
tl::unexpected<typename Result::error_type> requestFailure(const Failure<TransportError>& failure,
                                                           std::string_view sensorId, std::string_view operation) {
    auto message = failure.message();
    if (message.empty())
        message = std::string(sensorId) + ": " + std::string(operation) +
                  " request failed (transport error=" + std::to_string(static_cast<int>(transportReason(failure))) +
                  ")";
    return tl::make_unexpected(
        typename Result::error_type(transportReason(failure), failure.code(), std::move(message)));
}

using StatusFeed = StateFeed<Lidar2DStatusWire, Lidar2DStatus>;

// The request path to one scanner; see RequestLinks.
struct Link : RequestLink {
    std::unique_ptr<RequestClient<NoArguments, Reply>> startScanning;
    std::unique_ptr<RequestClient<NoArguments, Reply>> stopScanning;
    std::unique_ptr<RequestClient<ScanFrequencyRequest, Reply>> setFrequency;
};

bool validSensorId(std::string_view sensorId) noexcept {
    return !sensorId.empty() && sensorId.size() <= kMaxSensorIdLength;
}
} // namespace

struct Lidar2DSensorServiceIceoryx2Proxy::Impl {
    explicit Impl(Lidar2DProxyOptions opts)
        : options(opts),
          directory(kLidar2DPrefix, kSensorInfo, kMaxSensorIdLength),
          infos([](std::string_view id) { return openIceoryx2Lidar2DInfo(id); },
                [](const Lidar2DDeviceInfoWire& wire, std::string_view id) {
                    auto info = fromWire(wire);
                    return info && info->sensorId == id && validInfo(*info) ? info : tl::nullopt;
                },
                opts.replyTimeout),
          links([](std::string_view id, std::string_view leaf) { return lidar2dName(id, leaf); }, kSensorRequestsReady,
                [this](std::string_view id) { infos.forget(id); }, ::rosa::hardware::kLidar2DSensorServiceServiceName) {
    }

    template <class Payload, class OnReply>
    auto request(std::string_view id, std::unique_ptr<RequestClient<Payload, Reply>> Link::* client,
                 RpcMethodDescriptor method, const Payload& payload, OnReply onReply) {
        return links.request(id, client, method, payload, options.replyTimeout, std::move(onReply));
    }

    Expected<std::shared_ptr<StatusFeed>> openStatus(const std::string& id) {
        return openFeed<Lidar2DStatusWire, Lidar2DStatus>(
            openIceoryx2Lidar2DStatus(id),
            [id](const Lidar2DStatusWire& wire) {
                auto status = fromWire(wire);
                const bool valid =
                    status && status->sensorId == id && validRotation(status->currentFrequency, status->motorRpm);
                return valid ? status : tl::nullopt;
            },
            [](const Lidar2DStatusWire& wire) { return static_cast<int>(wire.scansWritten); });
    }

    const Lidar2DProxyOptions options;
    DeviceDirectory<Lidar2DDeviceInfoWire> directory;
    DeviceInfos<Lidar2DDeviceInfoWire, Lidar2DDeviceInfo> infos;
    RequestLinks<Link> links;
    SharedFeeds<StatusFeed> statusFeeds;
};

Lidar2DSensorServiceIceoryx2Proxy::Lidar2DSensorServiceIceoryx2Proxy(Lidar2DProxyOptions options)
    : impl_(std::make_shared<Impl>(options)) {
}

Lidar2DSensorServiceIceoryx2Proxy::~Lidar2DSensorServiceIceoryx2Proxy() = default;

tl::expected<std::vector<Lidar2DDeviceInfo>, Lidar2DSensorService::FailureType>
Lidar2DSensorServiceIceoryx2Proxy::listSensors() {
    auto ids = impl_->directory.list();
    if (!ids)
        return tl::make_unexpected(ids.error());
    return impl_->infos.list(*ids);
}

tl::expected<std::vector<std::string>, Lidar2DSensorService::FailureType>
Lidar2DSensorServiceIceoryx2Proxy::listSensorIds() {
    return impl_->directory.list();
}

tl::expected<tl::optional<Lidar2DDeviceInfo>, Lidar2DSensorService::FailureType>
Lidar2DSensorServiceIceoryx2Proxy::getDeviceInfo(std::string_view sensorId) {
    if (!validSensorId(sensorId))
        return transportFailure(TransportError::kInvalidArgument);
    return impl_->infos.read(sensorId);
}

ScanControlResult Lidar2DSensorServiceIceoryx2Proxy::startScanning(std::string_view sensorId) {
    if (!validSensorId(sensorId))
        return reject<ScanControlResult>(TransportError::kInvalidArgument);
    auto result = impl_->request(sensorId, &Link::startScanning, kLidar2DStartScanning, NoArguments{},
                                 [](const Reply& reply) { return resultOf<ScanControlError>(reply); });
    if (!result)
        return requestFailure<ScanControlResult>(result.error(), sensorId, "startScanning");
    return *result;
}

tl::expected<void, Lidar2DSensorService::FailureType> Lidar2DSensorServiceIceoryx2Proxy::stopScanning(
    std::string_view sensorId) {
    if (!validSensorId(sensorId))
        return transportFailure(TransportError::kInvalidArgument);
    auto result = impl_->request(sensorId, &Link::stopScanning, kLidar2DStopScanning, NoArguments{},
                                 [](const Reply& reply) { return resultOf(reply); });
    if (!result)
        return requestFailure<tl::expected<void, FailureType>>(result.error(), sensorId, "stopScanning");
    return *result;
}

ScanFrequencyResult Lidar2DSensorServiceIceoryx2Proxy::setScanFrequency(std::string_view sensorId, double frequencyHz) {
    if (!validSensorId(sensorId))
        return reject<ScanFrequencyResult>(TransportError::kInvalidArgument);
    auto result =
        impl_->request(sensorId, &Link::setFrequency, kLidar2DSetScanFrequency, ScanFrequencyRequest{frequencyHz},
                       [](const Reply& reply) { return resultOf<ScanFrequencyError>(reply); });
    if (!result)
        return requestFailure<ScanFrequencyResult>(result.error(), sensorId, "setScanFrequency");
    return *result;
}

tl::expected<Lease<LaserScan>, Lidar2DSensorService::FailureType> Lidar2DSensorServiceIceoryx2Proxy::getLatestScan(
    std::string_view sensorId) {
    if (!validSensorId(sensorId))
        return transportFailure(TransportError::kInvalidArgument);
    const std::string id(sensorId);
    auto feed = impl_->statusFeeds.keep(id, [&] { return impl_->openStatus(id); });
    if (!feed)
        return tl::make_unexpected(feed.error());
    auto scan =
        latestSample<LaserScan>(**feed, impl_->options.replyTimeout, [&] { return openIceoryx2LaserScans(id); });
    if (!scan && transportReason(scan.error()) == TransportError::kUnavailable)
        impl_->infos.forget(id);
    return scan;
}

tl::expected<Reader<LaserScan>, Lidar2DSensorService::FailureType> Lidar2DSensorServiceIceoryx2Proxy::subscribeScans(
    std::string_view sensorId) {
    if (!validSensorId(sensorId))
        return transportFailure(TransportError::kInvalidArgument);
    auto reader = openIceoryx2LaserScans(sensorId);
    if (!reader && transportReason(reader.error()) == TransportError::kUnavailable)
        impl_->infos.forget(sensorId);
    return reader;
}

tl::expected<Lidar2DStatusView, Lidar2DSensorService::FailureType> Lidar2DSensorServiceIceoryx2Proxy::observeStatus(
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

} // namespace rosa::hardware::direct::detail
