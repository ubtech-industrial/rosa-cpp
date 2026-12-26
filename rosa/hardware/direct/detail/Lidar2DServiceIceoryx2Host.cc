#include "rosa/hardware/direct/detail/Lidar2DServiceIceoryx2Host.h"

#include <atomic>
#include <utility>

#include "rosa/direct/Domain.h"
#include "rosa/direct/Payload.h"
#include "rosa/direct/Topic.h"
#include "rosa/hardware/detail/Lidar2DServiceGatewayProxy.h"
#include "rosa/hardware/direct/DirectChannel.h"
#include "rosa/hardware/direct/detail/DirectDirectory.h"
#include "rosa/hardware/direct/detail/DirectRuntime.h"
#include "rosa/hardware/direct/detail/Iceoryx2Protocol.h"
#include "rosa/hardware/direct/detail/Iceoryx2Requests.h"
#include "rosa/hardware/direct/detail/Iceoryx2Streams.h"
#include "rosa/hardware/direct/detail/Lidar2dWire.h"
#include "rosa/hardware/direct/detail/ServantPort.h"

namespace rosa::hardware::direct::detail {
namespace {
using ::rosa::hardware::direct::Loan;
using ScanPayload = ::rosa::direct::Framed<ScanHeader, float>;
using InfoStream = StateStream<Lidar2DDescriptorWire>;
using StatusStream = StateStream<Lidar2DStatusWire>;
using TransportError = ::rosa::remote::TransportError;
using TransportFailure = ::rosa::ErrorInfo<TransportError>;

tl::unexpected<TransportFailure> failure(TransportError error) {
    return tl::make_unexpected(TransportFailure(error));
}

class ScanWriter {
   public:
    static tl::expected<std::shared_ptr<ScanWriter>, TransportFailure> open(
        const Lidar2DServant::Description& description, const Lidar2DHostOptions& options) {
        auto domain = sharedDirectDomain();
        if (!domain)
            return tl::make_unexpected(domain.error());
        const std::string channelName = lidar2dName(description.descriptor.lidarId, kLidar2DScans);
        auto channel = parseDirectChannel(channelName);
        if (!channel)
            return tl::make_unexpected(channel.error());
        const bool hasIntensity = description.descriptor.supportedCapabilities.count(Lidar2DCapability::kIntensity) > 0;
        ::rosa::direct::TopicOptions opts;
        opts.queueDepth = options.queueDepth;
        opts.historyDepth = 0;
        opts.maxSubscribers = options.maxReaders;
        opts.maxLeasesPerSubscriber = options.maxLeases;
        opts.maxLoans = options.maxLoans;
        opts.maxElements = static_cast<uint64_t>(description.maxBeams) * (hasIntensity ? 2ULL : 1ULL);
        opts.overflowPolicy = ::rosa::direct::OverflowPolicy::kDropOldest;
        auto pub = (*domain)->openPublisher<ScanPayload>(*channel, opts);
        if (!pub)
            return tl::make_unexpected(mapDirectError(pub.error()));
        auto reg = DirectDirectory::announce(**domain, channelName);
        return std::shared_ptr<ScanWriter>(
            new ScanWriter(std::move(*domain), std::move(*pub), std::move(reg), hasIntensity));
    }

    tl::expected<Loan<LaserScan>, TransportFailure> loan(uint32_t beams) {
        const uint64_t totalFloats = static_cast<uint64_t>(beams) * (hasIntensity_ ? 2ULL : 1ULL);
        auto loaned = publisher_.loanForOverwrite(totalFloats);
        if (!loaned)
            return tl::make_unexpected(mapDirectError(loaned.error()));
        const auto elems = loaned->elements();
        LaserScan view;
        LaserScanBinder::bind(view, gsl::span<float>(elems.data(), beams),
                              hasIntensity_ ? gsl::span<float>(elems.data() + beams, beams) : gsl::span<float>{});
        const uint32_t intensityCount = hasIntensity_ ? beams : 0;
        return makeFramedLoan<ScanHeader, float, LaserScan>(
            std::move(*loaned), std::move(view), this, [beams, intensityCount](ScanHeader& header, LaserScan& scan) {
                if (!scan.valid())
                    return false;
                header.lidarId = scan.lidarId;
                header.frameId = scan.frameId;
                header.sequence = scan.sequence;
                header.sampledAt = scan.sampledAt;
                header.startAngleRad = scan.startAngleRad;
                header.endAngleRad = scan.endAngleRad;
                header.angleIncrementRad = scan.angleIncrementRad;
                header.rayTimeIncrementNs = scan.rayTimeIncrement.count();
                header.scanDurationNs = scan.scanDuration.count();
                header.minRangeMeter = scan.minRangeMeter;
                header.maxRangeMeter = scan.maxRangeMeter;
                header.rangeCount = beams;
                header.intensityCount = intensityCount;
                return true;
            });
    }

    const void* owner() const noexcept {
        return this;
    }

    void close() noexcept {
        directoryReg_.release();
        publisher_.close();
    }

   private:
    ScanWriter(std::shared_ptr<::rosa::direct::Domain> domain, ::rosa::direct::Publisher<ScanPayload> publisher,
               DirectDirectoryRegistration directoryReg, bool hasIntensity)
        : domain_(std::move(domain)),
          publisher_(std::move(publisher)),
          directoryReg_(std::move(directoryReg)),
          hasIntensity_(hasIntensity) {
    }

    std::shared_ptr<::rosa::direct::Domain> domain_;
    ::rosa::direct::Publisher<ScanPayload> publisher_;
    DirectDirectoryRegistration directoryReg_;
    const bool hasIntensity_;
};

class Lidar2DPort final : public Lidar2DServantPort {
   public:
    Lidar2DPort(std::string lidarId, std::shared_ptr<ScanWriter> scans, std::shared_ptr<InfoStream> info,
                std::shared_ptr<StatusStream> status)
        : lidarId_(std::move(lidarId)), scans_(std::move(scans)), info_(std::move(info)), status_(std::move(status)) {
    }

    tl::expected<Loan<LaserScan>, FailureType> loanScan(uint32_t beams) override {
        return scans_->loan(beams);
    }
    bool issued(const Loan<LaserScan>& scan) const override {
        return DirectChannelAccess::ownedBy(scan, scans_->owner());
    }
    tl::expected<void, FailureType> writeScan(Loan<LaserScan>&& scan) override {
        if (!issued(scan))
            return failure(TransportError::kProtocol);
        return DirectChannelAccess::writeLoan(std::move(scan));
    }
    tl::expected<::rosa::hardware::direct::Reader<LaserScan>, FailureType> openScans() override {
        return openIceoryx2LaserScans(lidarId_);
    }
    tl::expected<void, FailureType> writeStatus(const Lidar2DStatus& status) override {
        Lidar2DStatusWire wire;
        if (!toWire(status, wire))
            return failure(TransportError::kProtocol);
        return status_->write(wire);
    }
    void close() noexcept {
        scans_->close();
        info_->close();
        status_->close();
    }

   private:
    const std::string lidarId_;
    const std::shared_ptr<ScanWriter> scans_;
    const std::shared_ptr<InfoStream> info_;
    const std::shared_ptr<StatusStream> status_;
};
} // namespace

struct Lidar2DServiceIceoryx2Host::Impl {
    Impl(std::shared_ptr<Lidar2DServant> hosted, Lidar2DHostOptions opts) : servant(std::move(hosted)), options(opts) {
    }

    template <class Result>
    static void answer(Reply& reply, const Result& result) {
        if (result)
            reply.accepted = 1;
        else
            ::rosa::hardware::direct::detail::fail(reply, result.error());
    }

    tl::expected<void, FailureType> open() {
        const auto& id = servant->lidarId();
        const StreamSizing sizing{options.maxReaders, 2, options.maxLeases};
        auto info = InfoStream::open(lidar2dName(id, kSensorInfo), sizing);
        if (!info)
            return tl::make_unexpected(info.error());
        Lidar2DDescriptorWire infoWire;
        if (!toWire(servant->description().descriptor, infoWire))
            return failure(TransportError::kProtocol);
        if (auto written = (*info)->write(infoWire); !written)
            return written;
        auto status = StatusStream::open(lidar2dName(id, kSensorStatus), sizing);
        if (!status)
            return tl::make_unexpected(status.error());
        auto scans = ScanWriter::open(servant->description(), options);
        if (!scans)
            return tl::make_unexpected(scans.error());
        port = std::make_shared<Lidar2DPort>(id, std::move(*scans), std::move(*info), std::move(*status));

        if (auto ready = responder.open(options.maxProxies, ::rosa::hardware::kLidar2DServiceServiceName); !ready)
            return ready;
        Lidar2DServant* lidar = servant.get();
        const std::string lidarId = id;
        const bool attached = static_cast<bool>(responder.attach<ScanFrequencyRequest, Reply>(
            lidar2dName(id, kLidar2DSetScanFrequency), kLidar2DSetScanFrequency.name,
            [lidar, lidarId](const ScanFrequencyRequest& request, Reply& reply) {
                answer(reply, lidar->setScanFrequency(lidarId, request.frequencyHz));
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

    const std::shared_ptr<Lidar2DServant> servant;
    const Lidar2DHostOptions options;
    std::shared_ptr<Lidar2DPort> port;
    Iceoryx2Responder responder;
    std::atomic<bool> running{false};
};

Lidar2DServiceIceoryx2Host::Lidar2DServiceIceoryx2Host(std::shared_ptr<Lidar2DServant> servant,
                                                       Lidar2DHostOptions options)
    : impl_(std::make_unique<Impl>(std::move(servant), options)) {
}

Lidar2DServiceIceoryx2Host::~Lidar2DServiceIceoryx2Host() {
    stop();
}

tl::expected<void, Lidar2DServiceIceoryx2Host::FailureType> Lidar2DServiceIceoryx2Host::start() {
    if (running())
        return {};
    if (!impl_->servant || ServantAccess::attached(*impl_->servant))
        return failure(TransportError::kProtocol);
    const auto& options = impl_->options;
    const auto& desc = impl_->servant->description();
    if (!validDescriptor(desc.descriptor) || desc.maxBeams == 0 || options.maxReaders == 0 || options.queueDepth == 0 ||
        options.maxLeases == 0 || options.maxLoans == 0 || options.maxProxies == 0)
        return failure(TransportError::kProtocol);
    auto opened = impl_->open();
    if (!opened) {
        impl_->close();
        return opened;
    }
    impl_->running.store(true, std::memory_order_release);
    return {};
}

void Lidar2DServiceIceoryx2Host::stop() noexcept {
    impl_->running.store(false, std::memory_order_release);
    impl_->close();
}

bool Lidar2DServiceIceoryx2Host::running() const noexcept {
    return impl_->running.load(std::memory_order_acquire);
}

std::string_view Lidar2DServiceIceoryx2Host::servicePrefix() noexcept {
    return kLidar2DPrefix;
}

} // namespace rosa::hardware::direct::detail
