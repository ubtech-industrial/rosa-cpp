#include "rosa/hardware/direct/detail/ChassisIceoryx2Proxy.h"

#include <utility>

#include "rosa/hardware/detail/ChassisGatewayProxy.h"
#include "rosa/hardware/direct/detail/ChassisWire.h"
#include "rosa/hardware/direct/detail/Iceoryx2Devices.h"
#include "rosa/hardware/direct/detail/Iceoryx2Protocol.h"
#include "rosa/hardware/direct/detail/Iceoryx2Streams.h"

namespace rosa::hardware::direct::detail {
namespace {
using ::rosa::direct::Lease;
using ::rosa::direct::Reader;

template <class Result, class Reason>
tl::unexpected<typename Result::error_type> reject(Reason reason) {
    return tl::make_unexpected(typename Result::error_type(reason));
}

using StatusFeed = StateFeed<ChassisStatusWire, ChassisStatus>;
// The chassis is the only device of its kind; links and feeds use this key.
const std::string kTheChassis;

// The request path to the chassis; see RequestLinks.
struct Link : RequestLink {
    std::unique_ptr<RequestClient<DriveRequest, Reply>> drive;
    std::unique_ptr<RequestClient<NoArguments, Reply>> stop;
    std::unique_ptr<RequestClient<NoArguments, Reply>> enterFreeDrive;
    std::unique_ptr<RequestClient<NoArguments, Reply>> park;
    std::unique_ptr<RequestClient<NoArguments, Reply>> estop;
    std::unique_ptr<RequestClient<NoArguments, Reply>> resetEstop;
    std::unique_ptr<RequestClient<ResetOdometryRequest, Reply>> resetOdometry;
};
} // namespace

struct ChassisIceoryx2Proxy::Impl {
    explicit Impl(ChassisProxyOptions opts)
        : options(opts),
          infos([](std::string_view) { return openIceoryx2ChassisInfo(); },
                [](const ChassisDeviceInfoWire& wire, std::string_view) {
                    auto info = fromWire(wire);
                    return info && validInfo(*info) ? info : tl::nullopt;
                },
                opts.replyTimeout),
          links([](std::string_view, std::string_view leaf) { return chassisName(leaf); }, kChassisRequestsReady,
                [this](std::string_view) { infos.forget(kTheChassis); }, ::rosa::hardware::kChassisServiceName) {
    }

    template <class Payload, class OnReply>
    auto request(std::unique_ptr<RequestClient<Payload, Reply>> Link::* client, RpcMethodDescriptor method,
                 const Payload& payload, OnReply onReply) {
        return links.request(kTheChassis, client, method, payload, options.replyTimeout, std::move(onReply));
    }

    // The outcome of a method with domain errors.
    template <class Result, class Domain, class Payload>
    Result call(std::unique_ptr<RequestClient<Payload, Reply>> Link::* client, RpcMethodDescriptor method,
                const Payload& payload) {
        auto result = request(client, method, payload, [](const Reply& reply) { return resultOf<Domain>(reply); });
        if (!result)
            return reject<Result>(transportReason(result.error()));
        return *result;
    }
    // The outcome of a method without domain errors.
    template <class Payload>
    Expected<void> call(std::unique_ptr<RequestClient<Payload, Reply>> Link::* client, RpcMethodDescriptor method,
                        const Payload& payload) {
        auto result = request(client, method, payload, [](const Reply& reply) { return resultOf(reply); });
        if (!result)
            return tl::make_unexpected(result.error());
        return *result;
    }

    Expected<std::shared_ptr<StatusFeed>> openStatus() {
        return openFeed<ChassisStatusWire, ChassisStatus>(
            openIceoryx2ChassisStatus(), [](const ChassisStatusWire& wire) { return fromWire(wire); },
            [](const ChassisStatusWire& wire) { return static_cast<int>(wire.odometryWritten); });
    }

    const ChassisProxyOptions options;
    DeviceInfos<ChassisDeviceInfoWire, ChassisDeviceInfo> infos;
    RequestLinks<Link> links;
    SharedFeeds<StatusFeed> statusFeeds;
};

ChassisIceoryx2Proxy::ChassisIceoryx2Proxy(ChassisProxyOptions options) : impl_(std::make_shared<Impl>(options)) {
}

ChassisIceoryx2Proxy::~ChassisIceoryx2Proxy() = default;

tl::expected<ChassisDeviceInfo, Chassis::FailureType> ChassisIceoryx2Proxy::getDeviceInfo() {
    auto info = impl_->infos.read(kTheChassis);
    if (!info)
        return tl::make_unexpected(info.error());
    if (!*info)
        return transportFailure(TransportError::kUnavailable);
    return std::move(**info);
}

DriveResult ChassisIceoryx2Proxy::drive(const ChassisVelocity& velocity,
                                        tl::optional<std::chrono::nanoseconds> watchdogTimeout) {
    DriveRequest request;
    request.velocity = velocity;
    if (watchdogTimeout)
        request.watchdogTimeoutNs = static_cast<int64_t>(watchdogTimeout->count());
    return impl_->call<DriveResult, DriveError>(&Link::drive, kChassisDrive, request);
}

tl::expected<void, Chassis::FailureType> ChassisIceoryx2Proxy::stop() {
    return impl_->call(&Link::stop, kChassisStop, NoArguments{});
}

FreeDriveResult ChassisIceoryx2Proxy::enterFreeDrive() {
    return impl_->call<FreeDriveResult, FreeDriveError>(&Link::enterFreeDrive, kChassisEnterFreeDrive, NoArguments{});
}

ParkResult ChassisIceoryx2Proxy::park() {
    return impl_->call<ParkResult, ParkError>(&Link::park, kChassisPark, NoArguments{});
}

tl::expected<void, Chassis::FailureType> ChassisIceoryx2Proxy::estop() {
    return impl_->call(&Link::estop, kChassisEstop, NoArguments{});
}

ResetEstopResult ChassisIceoryx2Proxy::resetEstop() {
    return impl_->call<ResetEstopResult, ResetEstopError>(&Link::resetEstop, kChassisResetEstop, NoArguments{});
}

ResetOdometryResult ChassisIceoryx2Proxy::resetOdometry(const tl::optional<::rosa::geometry::direct::Pose>& newPose) {
    return impl_->call<ResetOdometryResult, ResetOdometryError>(&Link::resetOdometry, kChassisResetOdometry,
                                                                ResetOdometryRequest(newPose));
}

tl::expected<ChassisStatusView, Chassis::FailureType> ChassisIceoryx2Proxy::observeStatus() {
    auto info = impl_->infos.present(kTheChassis);
    if (!info)
        return tl::make_unexpected(info.error());
    auto feed = impl_->statusFeeds.get(kTheChassis, [&] { return impl_->openStatus(); });
    if (!feed)
        return tl::make_unexpected(feed.error());
    return (*feed)->source.view(*feed);
}

tl::expected<Reader<Odometry>, Chassis::FailureType> ChassisIceoryx2Proxy::observeOdometry() {
    return openIceoryx2Odometry();
}

tl::expected<Lease<Odometry>, Chassis::FailureType> ChassisIceoryx2Proxy::getLatestOdometry() {
    auto feed = impl_->statusFeeds.keep(kTheChassis, [&] { return impl_->openStatus(); });
    if (!feed)
        return tl::make_unexpected(feed.error());
    return latestSample<Odometry>(**feed, impl_->options.replyTimeout, [] { return openIceoryx2Odometry(); });
}

} // namespace rosa::hardware::direct::detail
