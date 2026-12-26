#include "rosa/hardware/direct/detail/ChassisIceoryx2Proxy.h"

#include <utility>

#include "rosa/hardware/detail/ChassisGatewayProxy.h"
#include "rosa/hardware/direct/detail/ChassisWire.h"
#include "rosa/hardware/direct/detail/Iceoryx2Devices.h"
#include "rosa/hardware/direct/detail/Iceoryx2Protocol.h"
#include "rosa/hardware/direct/detail/Iceoryx2Streams.h"

namespace rosa::hardware::direct::detail {
namespace {
using ::rosa::hardware::direct::Reader;
using TransportError = ::rosa::remote::TransportError;
using StatusFeed = StateFeed<ChassisStatusWire, ChassisStatus>;

constexpr std::string_view kSingletonChassis = "chassis";

struct Link : RequestLink {
    std::unique_ptr<RequestClient<DriveRequest, Reply>> drive;
    std::unique_ptr<RequestClient<NoArguments, Reply>> stopControlled;
    std::unique_ptr<RequestClient<SetDriveModeRequest, Reply>> setDriveMode;
    std::unique_ptr<RequestClient<ResetOdometryRequest, Reply>> resetOdometry;
};

ChassisResult mapTransportError(const Chassis::FailureType& error) {
    return tl::make_unexpected(Chassis::OpFailureType(transportReason(error), error.code(), error.message()));
}
} // namespace

struct ChassisIceoryx2Proxy::Impl {
    explicit Impl(ChassisProxyOptions opts)
        : options(opts),
          infos([](std::string_view) { return openIceoryx2ChassisInfo(); },
                [](const ChassisDescriptorWire& wire, std::string_view) { return fromWire(wire); }, opts.replyTimeout),
          links([](std::string_view, std::string_view leaf) { return chassisName(leaf); },
                [this](std::string_view id) { infos.forget(id); }, ::rosa::hardware::kChassisServiceName) {
    }

    Expected<std::shared_ptr<StatusFeed>> statusFeed() {
        return statusFeeds.get(std::string(kSingletonChassis), [] {
            return openFeed<ChassisStatusWire, ChassisStatus>(
                openIceoryx2ChassisStatus(), [](const ChassisStatusWire& wire) { return fromWire(wire); });
        });
    }

    const ChassisProxyOptions options;
    DeviceInfos<ChassisDescriptorWire, ChassisDescriptor> infos;
    RequestLinks<Link> links;
    SharedFeeds<StatusFeed> statusFeeds;
};

ChassisIceoryx2Proxy::ChassisIceoryx2Proxy(ChassisProxyOptions options) : impl_(std::make_shared<Impl>(options)) {
}

ChassisIceoryx2Proxy::~ChassisIceoryx2Proxy() = default;

tl::expected<ChassisDescriptor, Chassis::FailureType> ChassisIceoryx2Proxy::queryDescriptor() const {
    auto info = impl_->infos.read(kSingletonChassis);
    if (!info)
        return tl::make_unexpected(info.error());
    if (!*info)
        return transportFailure(TransportError::kDisconnected);
    return std::move(**info);
}

ChassisResult ChassisIceoryx2Proxy::drive(const ::rosa::spatial::direct::Twist2& velocity,
                                          tl::optional<std::chrono::nanoseconds> watchdogTimeout) {
    if (!::rosa::spatial::direct::finite(velocity))
        return tl::make_unexpected(OpFailureType(ChassisError::kInvalidParameters));
    if (watchdogTimeout && *watchdogTimeout <= std::chrono::nanoseconds::zero())
        return tl::make_unexpected(OpFailureType(ChassisError::kInvalidParameters));
    DriveRequest req;
    req.velocity = velocity;
    if (watchdogTimeout)
        req.watchdogTimeoutNs = watchdogTimeout->count();
    auto result = impl_->links.request(kSingletonChassis, &Link::drive, kChassisDrive, req, impl_->options.replyTimeout,
                                       [](const Reply& reply) { return resultOf<ChassisError>(reply); });
    if (!result)
        return mapTransportError(result.error());
    return *result;
}

ChassisResult ChassisIceoryx2Proxy::stopControlled() {
    auto result = impl_->links.request(kSingletonChassis, &Link::stopControlled, kChassisStopControlled, NoArguments{},
                                       impl_->options.replyTimeout,
                                       [](const Reply& reply) { return resultOf<ChassisError>(reply); });
    if (!result)
        return mapTransportError(result.error());
    return *result;
}

ChassisResult ChassisIceoryx2Proxy::setDriveMode(ChassisDriveMode mode) {
    if (!knownEnumerator(mode))
        return tl::make_unexpected(OpFailureType(ChassisError::kInvalidParameters));
    auto result = impl_->links.request(kSingletonChassis, &Link::setDriveMode, kChassisSetDriveMode,
                                       SetDriveModeRequest{mode}, impl_->options.replyTimeout,
                                       [](const Reply& reply) { return resultOf<ChassisError>(reply); });
    if (!result)
        return mapTransportError(result.error());
    return *result;
}

ChassisResult ChassisIceoryx2Proxy::resetOdometry(const tl::optional<::rosa::spatial::direct::Pose2>& newPose) {
    if (newPose && !::rosa::spatial::direct::finite(*newPose))
        return tl::make_unexpected(OpFailureType(ChassisError::kInvalidParameters));
    ResetOdometryRequest req;
    if (newPose)
        req = *newPose;
    auto result = impl_->links.request(kSingletonChassis, &Link::resetOdometry, kChassisResetOdometry, req,
                                       impl_->options.replyTimeout,
                                       [](const Reply& reply) { return resultOf<ChassisError>(reply); });
    if (!result)
        return mapTransportError(result.error());
    return *result;
}

tl::expected<ChassisStatusView, Chassis::FailureType> ChassisIceoryx2Proxy::observeStatus() const {
    auto info = impl_->infos.present(kSingletonChassis);
    if (!info)
        return tl::make_unexpected(info.error());
    auto feed = impl_->statusFeed();
    if (!feed) {
        if (transportReason(feed.error()) == TransportError::kDisconnected)
            impl_->infos.forget(kSingletonChassis);
        return tl::make_unexpected(feed.error());
    }
    return (*feed)->source.view(*feed);
}

tl::expected<Reader<Odometry>, Chassis::FailureType> ChassisIceoryx2Proxy::observeOdometry() const {
    auto info = impl_->infos.present(kSingletonChassis);
    if (!info)
        return tl::make_unexpected(info.error());
    auto reader = openIceoryx2Odometry();
    if (!reader) {
        if (transportReason(reader.error()) == TransportError::kDisconnected)
            impl_->infos.forget(kSingletonChassis);
        return tl::make_unexpected(reader.error());
    }
    return std::move(*reader);
}

} // namespace rosa::hardware::direct::detail
