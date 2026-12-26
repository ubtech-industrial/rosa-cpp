#include "rosa/hardware/direct/detail/ImuServiceIceoryx2Proxy.h"

#include <utility>

#include "rosa/hardware/direct/detail/Iceoryx2Devices.h"
#include "rosa/hardware/direct/detail/Iceoryx2Protocol.h"
#include "rosa/hardware/direct/detail/Iceoryx2Streams.h"
#include "rosa/hardware/direct/detail/ImuWire.h"

namespace rosa::hardware::direct::detail {
namespace {
using ::rosa::hardware::direct::Reader;
using TransportError = ::rosa::remote::TransportError;
using StatusFeed = StateFeed<ImuStatusWire, ImuStatus>;

bool validId(std::string_view imuId) noexcept {
    return !imuId.empty() && imuId.size() <= kMaxSensorIdLength;
}

ImuService::OpFailureType mapLookupFailure(const ImuService::FailureType& error) {
    const auto reason = transportReason(error);
    if (reason == TransportError::kDisconnected)
        return ImuService::OpFailureType(ImuError::kImuNotFound);
    return ImuService::OpFailureType(reason, error.code(), error.message());
}
} // namespace

struct ImuServiceIceoryx2Proxy::Impl {
    explicit Impl(ImuProxyOptions opts)
        : directory(kImuPrefix, kSensorInfo, kMaxSensorIdLength),
          infos([](std::string_view id) { return openIceoryx2ImuInfo(id); },
                [](const ImuDescriptorWire& wire, std::string_view id) {
                    auto info = fromWire(wire);
                    return info && info->imuId == id ? info : tl::nullopt;
                },
                opts.replyTimeout) {
    }

    Expected<std::shared_ptr<StatusFeed>> statusFeed(std::string_view imuId) {
        const std::string id(imuId);
        return statusFeeds.get(id, [id] {
            return openFeed<ImuStatusWire, ImuStatus>(openIceoryx2ImuStatus(id), [id](const ImuStatusWire& wire) {
                auto status = fromWire(wire);
                return status && status->imuId == id ? status : tl::nullopt;
            });
        });
    }

    DeviceDirectory<ImuDescriptorWire> directory;
    DeviceInfos<ImuDescriptorWire, ImuDescriptor> infos;
    SharedFeeds<StatusFeed> statusFeeds;
};

ImuServiceIceoryx2Proxy::ImuServiceIceoryx2Proxy(ImuProxyOptions options) : impl_(std::make_shared<Impl>(options)) {
}

ImuServiceIceoryx2Proxy::~ImuServiceIceoryx2Proxy() = default;

tl::expected<std::vector<ImuDescriptor>, ImuService::FailureType> ImuServiceIceoryx2Proxy::listDescriptors() const {
    auto ids = impl_->directory.list();
    if (!ids)
        return tl::make_unexpected(ids.error());
    return impl_->infos.list(*ids);
}

tl::expected<tl::optional<ImuDescriptor>, ImuService::FailureType> ImuServiceIceoryx2Proxy::queryDescriptor(
    std::string_view imuId) const {
    if (!validId(imuId))
        return transportFailure(TransportError::kProtocol);
    return impl_->infos.read(imuId);
}

tl::expected<Reader<ImuMeasurement>, ImuService::OpFailureType> ImuServiceIceoryx2Proxy::observeMeasurements(
    std::string_view imuId) const {
    if (!validId(imuId))
        return tl::make_unexpected(OpFailureType(TransportError::kProtocol));
    auto info = impl_->infos.present(imuId);
    if (!info)
        return tl::make_unexpected(mapLookupFailure(info.error()));
    auto reader = openIceoryx2ImuMeasurements(imuId);
    if (!reader) {
        if (transportReason(reader.error()) == TransportError::kDisconnected)
            impl_->infos.forget(imuId);
        return tl::make_unexpected(mapLookupFailure(reader.error()));
    }
    return std::move(*reader);
}

tl::expected<ImuStatusView, ImuService::OpFailureType> ImuServiceIceoryx2Proxy::observeStatus(
    std::string_view imuId) const {
    if (!validId(imuId))
        return tl::make_unexpected(OpFailureType(TransportError::kProtocol));
    auto info = impl_->infos.present(imuId);
    if (!info)
        return tl::make_unexpected(mapLookupFailure(info.error()));
    auto feed = impl_->statusFeed(imuId);
    if (!feed) {
        if (transportReason(feed.error()) == TransportError::kDisconnected)
            impl_->infos.forget(imuId);
        return tl::make_unexpected(mapLookupFailure(feed.error()));
    }
    return (*feed)->source.view(*feed);
}

} // namespace rosa::hardware::direct::detail
