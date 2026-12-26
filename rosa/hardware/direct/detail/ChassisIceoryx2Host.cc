#include "rosa/hardware/direct/detail/ChassisIceoryx2Host.h"

#include <atomic>
#include <utility>

#include "rosa/direct/Domain.h"
#include "rosa/direct/Payload.h"
#include "rosa/direct/Topic.h"
#include "rosa/hardware/detail/ChassisGatewayProxy.h"
#include "rosa/hardware/direct/DirectChannel.h"
#include "rosa/hardware/direct/detail/ChassisWire.h"
#include "rosa/hardware/direct/detail/DirectDirectory.h"
#include "rosa/hardware/direct/detail/DirectRuntime.h"
#include "rosa/hardware/direct/detail/Iceoryx2Protocol.h"
#include "rosa/hardware/direct/detail/Iceoryx2Requests.h"
#include "rosa/hardware/direct/detail/Iceoryx2Streams.h"
#include "rosa/hardware/direct/detail/ServantPort.h"

namespace rosa::hardware::direct::detail {
namespace {
using ::rosa::hardware::direct::Loan;
using InfoStream = StateStream<ChassisDescriptorWire>;
using StatusStream = StateStream<ChassisStatusWire>;
using TransportError = ::rosa::remote::TransportError;
using TransportFailure = ::rosa::ErrorInfo<TransportError>;

tl::unexpected<TransportFailure> failure(TransportError error) {
    return tl::make_unexpected(TransportFailure(error));
}

class OdometryWriter {
   public:
    static tl::expected<std::shared_ptr<OdometryWriter>, TransportFailure> open(const ChassisHostOptions& options) {
        auto domain = sharedDirectDomain();
        if (!domain)
            return tl::make_unexpected(domain.error());
        const std::string channelName = chassisName(kChassisOdometry);
        auto channel = parseDirectChannel(channelName);
        if (!channel)
            return tl::make_unexpected(channel.error());
        ::rosa::direct::TopicOptions opts;
        opts.queueDepth = options.queueDepth;
        // Retained history-1 so subscribers get the latest snapshot via latestRetained() + live updates.
        opts.historyDepth = 1;
        opts.maxSubscribers = options.maxReaders;
        opts.maxLeasesPerSubscriber = options.maxLeases;
        opts.maxLoans = options.maxLoans;
        opts.overflowPolicy = ::rosa::direct::OverflowPolicy::kDropOldest;
        auto pub = (*domain)->openPublisher<::rosa::direct::Fixed<Odometry>>(*channel, opts);
        if (!pub)
            return tl::make_unexpected(mapDirectError(pub.error()));
        auto reg = DirectDirectory::announce(**domain, channelName);
        return std::shared_ptr<OdometryWriter>(new OdometryWriter(std::move(*domain), std::move(*pub), std::move(reg)));
    }

    tl::expected<Loan<Odometry>, TransportFailure> loan() {
        auto loaned = publisher_.loan();
        if (!loaned)
            return tl::make_unexpected(mapDirectError(loaned.error()));
        return makeFixedLoan<Odometry>(std::move(*loaned), this, [](Odometry& o) { return o.valid(); });
    }

    const void* owner() const noexcept {
        return this;
    }

    void close() noexcept {
        directoryReg_.release();
        publisher_.close();
    }

   private:
    OdometryWriter(std::shared_ptr<::rosa::direct::Domain> domain,
                   ::rosa::direct::Publisher<::rosa::direct::Fixed<Odometry>> publisher,
                   DirectDirectoryRegistration directoryReg)
        : domain_(std::move(domain)), publisher_(std::move(publisher)), directoryReg_(std::move(directoryReg)) {
    }

    std::shared_ptr<::rosa::direct::Domain> domain_;
    ::rosa::direct::Publisher<::rosa::direct::Fixed<Odometry>> publisher_;
    DirectDirectoryRegistration directoryReg_;
};

class ChassisPort final : public ChassisServantPort {
   public:
    ChassisPort(std::shared_ptr<OdometryWriter> odometry, std::shared_ptr<InfoStream> info,
                std::shared_ptr<StatusStream> status)
        : odometry_(std::move(odometry)), info_(std::move(info)), status_(std::move(status)) {
    }

    tl::expected<Loan<Odometry>, FailureType> loanOdometry() override {
        return odometry_->loan();
    }
    tl::expected<void, FailureType> writeOdometry(Loan<Odometry>&& odometry) override {
        if (!DirectChannelAccess::ownedBy(odometry, odometry_->owner()))
            return failure(TransportError::kProtocol);
        return DirectChannelAccess::writeLoan(std::move(odometry));
    }
    tl::expected<::rosa::hardware::direct::Reader<Odometry>, FailureType> openOdometry() override {
        return openIceoryx2Odometry();
    }
    tl::expected<void, FailureType> writeStatus(const ChassisStatus& status) override {
        ChassisStatusWire wire;
        toWire(status, wire);
        return status_->write(wire);
    }
    void close() noexcept {
        odometry_->close();
        info_->close();
        status_->close();
    }

   private:
    const std::shared_ptr<OdometryWriter> odometry_;
    const std::shared_ptr<InfoStream> info_;
    const std::shared_ptr<StatusStream> status_;
};
} // namespace

struct ChassisIceoryx2Host::Impl {
    Impl(std::shared_ptr<ChassisServant> hosted, ChassisHostOptions opts) : servant(std::move(hosted)), options(opts) {
    }

    template <class Result>
    static void answer(Reply& reply, const Result& result) {
        if (result)
            reply.accepted = 1;
        else
            ::rosa::hardware::direct::detail::fail(reply, result.error());
    }

    tl::expected<void, FailureType> open() {
        const StreamSizing sizing{options.maxReaders, 2, options.maxLeases};
        auto info = InfoStream::open(chassisName(kChassisInfo), sizing);
        if (!info)
            return tl::make_unexpected(info.error());
        ChassisDescriptorWire infoWire;
        if (!toWire(servant->description().descriptor, infoWire))
            return failure(TransportError::kProtocol);
        if (auto written = (*info)->write(infoWire); !written)
            return written;
        auto status = StatusStream::open(chassisName(kChassisStatus), sizing);
        if (!status)
            return tl::make_unexpected(status.error());
        auto odometry = OdometryWriter::open(options);
        if (!odometry)
            return tl::make_unexpected(odometry.error());
        port = std::make_shared<ChassisPort>(std::move(*odometry), std::move(*info), std::move(*status));

        if (auto ready = responder.open(options.maxProxies, ::rosa::hardware::kChassisServiceName); !ready)
            return ready;

        ChassisServant* chassis = servant.get();
        const bool attached =
            static_cast<bool>(responder.attach<DriveRequest, Reply>(
                chassisName(kChassisDrive), kChassisDrive.name,
                [chassis](const DriveRequest& request, Reply& reply) {
                    const DriveRequest local = request;
                    if (!local.watchdogTimeoutNs.isValid()) {
                        reply.transportError = static_cast<int32_t>(TransportError::kProtocol);
                        return;
                    }
                    tl::optional<std::chrono::nanoseconds> timeout;
                    if (local.watchdogTimeoutNs.hasValue())
                        timeout = std::chrono::nanoseconds(local.watchdogTimeoutNs.value());
                    answer(reply, chassis->drive(local.velocity, timeout));
                })) &&
            static_cast<bool>(responder.attach<NoArguments, Reply>(
                chassisName(kChassisStopControlled), kChassisStopControlled.name,
                [chassis](const NoArguments&, Reply& reply) { answer(reply, chassis->stopControlled()); })) &&
            static_cast<bool>(responder.attach<SetDriveModeRequest, Reply>(
                chassisName(kChassisSetDriveMode), kChassisSetDriveMode.name,
                [chassis](const SetDriveModeRequest& request, Reply& reply) {
                    answer(reply, chassis->setDriveMode(request.mode));
                })) &&
            static_cast<bool>(responder.attach<ResetOdometryRequest, Reply>(
                chassisName(kChassisResetOdometry), kChassisResetOdometry.name,
                [chassis](const ResetOdometryRequest& request, Reply& reply) {
                    const ResetOdometryRequest local = request;
                    if (!local.isValid()) {
                        reply.transportError = static_cast<int32_t>(TransportError::kProtocol);
                        return;
                    }
                    answer(reply, chassis->resetOdometry(local.toOptional()));
                }));
        if (!attached)
            return failure(TransportError::kDisconnected);
        if (!ServantAccess::attach(*servant, port))
            return failure(TransportError::kProtocol);
        return responder.start();
    }

    void close() noexcept {
        responder.close();
        if (port) {
            ServantAccess::detach(*servant, *port);
            port->close();
            port.reset();
        }
    }

    const std::shared_ptr<ChassisServant> servant;
    const ChassisHostOptions options;
    std::shared_ptr<ChassisPort> port;
    Iceoryx2Responder responder;
    std::atomic<bool> running{false};
};

ChassisIceoryx2Host::ChassisIceoryx2Host(std::shared_ptr<ChassisServant> servant, ChassisHostOptions options)
    : impl_(std::make_unique<Impl>(std::move(servant), options)) {
}

ChassisIceoryx2Host::~ChassisIceoryx2Host() {
    stop();
}

tl::expected<void, ChassisIceoryx2Host::FailureType> ChassisIceoryx2Host::start() {
    if (running())
        return {};
    if (!impl_->servant || ServantAccess::attached(*impl_->servant))
        return failure(TransportError::kProtocol);
    const auto& options = impl_->options;
    if (!validDescriptor(impl_->servant->description().descriptor) || options.maxReaders == 0 ||
        options.queueDepth == 0 || options.maxLeases == 0 || options.maxLoans == 0 || options.maxProxies == 0)
        return failure(TransportError::kProtocol);
    auto opened = impl_->open();
    if (!opened) {
        impl_->close();
        return opened;
    }
    impl_->running.store(true, std::memory_order_release);
    return {};
}

void ChassisIceoryx2Host::stop() noexcept {
    impl_->running.store(false, std::memory_order_release);
    impl_->close();
}

bool ChassisIceoryx2Host::running() const noexcept {
    return impl_->running.load(std::memory_order_acquire);
}

std::string_view ChassisIceoryx2Host::servicePrefix() noexcept {
    return kChassisPrefix;
}

} // namespace rosa::hardware::direct::detail
