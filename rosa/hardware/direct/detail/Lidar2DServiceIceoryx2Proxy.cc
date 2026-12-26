#include "rosa/hardware/direct/detail/Lidar2DServiceIceoryx2Proxy.h"

#include <cmath>
#include <utility>

#include "rosa/hardware/detail/Lidar2DServiceGatewayProxy.h"
#include "rosa/hardware/direct/detail/Iceoryx2Devices.h"
#include "rosa/hardware/direct/detail/Iceoryx2Protocol.h"
#include "rosa/hardware/direct/detail/Iceoryx2Streams.h"
#include "rosa/hardware/direct/detail/Lidar2dWire.h"

namespace rosa::hardware::direct::detail {
namespace {
using ::rosa::hardware::direct::Reader;
using TransportError = ::rosa::remote::TransportError;
using StatusFeed = StateFeed<Lidar2DStatusWire, Lidar2DStatus>;

struct Link : RequestLink {
    std::unique_ptr<RequestClient<ScanFrequencyRequest, Reply>> setScanFrequency;
};

bool validId(std::string_view lidarId) noexcept {
    return !lidarId.empty() && lidarId.size() <= kMaxSensorIdLength;
}

Lidar2DService::OpFailureType mapLookupFailure(const Lidar2DService::FailureType& error) {
    const auto reason = transportReason(error);
    if (reason == TransportError::kDisconnected)
        return Lidar2DService::OpFailureType(Lidar2DError::kLidar2DNotFound);
    return Lidar2DService::OpFailureType(reason, error.code(), error.message());
}
} // namespace

struct Lidar2DServiceIceoryx2Proxy::Impl {
    explicit Impl(Lidar2DProxyOptions opts)
        : options(opts),
          directory(kLidar2DPrefix, kSensorInfo, kMaxSensorIdLength),
          infos([](std::string_view id) { return openIceoryx2Lidar2DInfo(id); },
                [](const Lidar2DDescriptorWire& wire, std::string_view id) {
                    auto info = fromWire(wire);
                    return info && info->lidarId == id ? info : tl::nullopt;
                },
                opts.replyTimeout),
          links([](std::string_view id, std::string_view leaf) { return lidar2dName(id, leaf); },
                [this](std::string_view id) { infos.forget(id); }, ::rosa::hardware::kLidar2DServiceServiceName) {
    }

    Expected<std::shared_ptr<StatusFeed>> statusFeed(std::string_view lidarId) {
        const std::string id(lidarId);
        return statusFeeds.get(id, [id] {
            return openFeed<Lidar2DStatusWire, Lidar2DStatus>(
                openIceoryx2Lidar2DStatus(id), [id](const Lidar2DStatusWire& wire) {
                    auto status = fromWire(wire);
                    return status && status->lidarId == id ? status : tl::nullopt;
                });
        });
    }

    const Lidar2DProxyOptions options;
    DeviceDirectory<Lidar2DDescriptorWire> directory;
    DeviceInfos<Lidar2DDescriptorWire, Lidar2DDescriptor> infos;
    RequestLinks<Link> links;
    SharedFeeds<StatusFeed> statusFeeds;
};

Lidar2DServiceIceoryx2Proxy::Lidar2DServiceIceoryx2Proxy(Lidar2DProxyOptions options)
    : impl_(std::make_shared<Impl>(options)) {
}

Lidar2DServiceIceoryx2Proxy::~Lidar2DServiceIceoryx2Proxy() = default;

tl::expected<std::vector<Lidar2DDescriptor>, Lidar2DService::FailureType> Lidar2DServiceIceoryx2Proxy::listDescriptors()
    const {
    auto ids = impl_->directory.list();
    if (!ids)
        return tl::make_unexpected(ids.error());
    return impl_->infos.list(*ids);
}

tl::expected<tl::optional<Lidar2DDescriptor>, Lidar2DService::FailureType> Lidar2DServiceIceoryx2Proxy::queryDescriptor(
    std::string_view lidarId) const {
    if (!validId(lidarId))
        return transportFailure(TransportError::kProtocol);
    return impl_->infos.read(lidarId);
}

tl::expected<Reader<LaserScan>, Lidar2DService::OpFailureType> Lidar2DServiceIceoryx2Proxy::observeScans(
    std::string_view lidarId) const {
    if (!validId(lidarId))
        return tl::make_unexpected(OpFailureType(TransportError::kProtocol));
    auto info = impl_->infos.present(lidarId);
    if (!info)
        return tl::make_unexpected(mapLookupFailure(info.error()));
    auto reader = openIceoryx2LaserScans(lidarId);
    if (!reader) {
        if (transportReason(reader.error()) == TransportError::kDisconnected)
            impl_->infos.forget(lidarId);
        return tl::make_unexpected(mapLookupFailure(reader.error()));
    }
    return std::move(*reader);
}

tl::expected<Lidar2DStatusView, Lidar2DService::OpFailureType> Lidar2DServiceIceoryx2Proxy::observeStatus(
    std::string_view lidarId) const {
    if (!validId(lidarId))
        return tl::make_unexpected(OpFailureType(TransportError::kProtocol));
    auto info = impl_->infos.present(lidarId);
    if (!info)
        return tl::make_unexpected(mapLookupFailure(info.error()));
    auto feed = impl_->statusFeed(lidarId);
    if (!feed) {
        if (transportReason(feed.error()) == TransportError::kDisconnected)
            impl_->infos.forget(lidarId);
        return tl::make_unexpected(mapLookupFailure(feed.error()));
    }
    return (*feed)->source.view(*feed);
}

Lidar2DResult Lidar2DServiceIceoryx2Proxy::setScanFrequency(std::string_view lidarId, double frequencyHz) {
    if (!validId(lidarId))
        return tl::make_unexpected(OpFailureType(TransportError::kProtocol));
    if (!std::isfinite(frequencyHz))
        return tl::make_unexpected(OpFailureType(Lidar2DError::kInvalidParameters));
    auto result = impl_->links.request(lidarId, &Link::setScanFrequency, kLidar2DSetScanFrequency,
                                       ScanFrequencyRequest{frequencyHz}, impl_->options.replyTimeout,
                                       [](const Reply& reply) { return resultOf<Lidar2DError>(reply); });
    if (!result)
        return tl::make_unexpected(mapLookupFailure(result.error()));
    return *result;
}

} // namespace rosa::hardware::direct::detail
