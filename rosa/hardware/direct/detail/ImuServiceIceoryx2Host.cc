#include "rosa/hardware/direct/detail/ImuServiceIceoryx2Host.h"

#include <atomic>
#include <utility>

#include "rosa/direct/Domain.h"
#include "rosa/direct/Payload.h"
#include "rosa/direct/Topic.h"
#include "rosa/hardware/direct/DirectChannel.h"
#include "rosa/hardware/direct/detail/DirectDirectory.h"
#include "rosa/hardware/direct/detail/DirectRuntime.h"
#include "rosa/hardware/direct/detail/Iceoryx2Protocol.h"
#include "rosa/hardware/direct/detail/Iceoryx2Requests.h"
#include "rosa/hardware/direct/detail/Iceoryx2Streams.h"
#include "rosa/hardware/direct/detail/ImuWire.h"
#include "rosa/hardware/direct/detail/ServantPort.h"

namespace rosa::hardware::direct::detail {
namespace {
using ::rosa::hardware::direct::Loan;
using InfoStream = StateStream<ImuDescriptorWire>;
using StatusStream = StateStream<ImuStatusWire>;
using TransportError = ::rosa::remote::TransportError;
using TransportFailure = ::rosa::ErrorInfo<TransportError>;

tl::unexpected<TransportFailure> failure(TransportError error) {
    return tl::make_unexpected(TransportFailure(error));
}

class MeasurementWriter {
   public:
    static tl::expected<std::shared_ptr<MeasurementWriter>, TransportFailure> open(const std::string& imuId,
                                                                                   const ImuHostOptions& options) {
        auto domain = sharedDirectDomain();
        if (!domain)
            return tl::make_unexpected(domain.error());
        const std::string channelName = imuName(imuId, kImuMeasurements);
        auto channel = parseDirectChannel(channelName);
        if (!channel)
            return tl::make_unexpected(channel.error());
        ::rosa::direct::TopicOptions opts;
        opts.queueDepth = options.queueDepth;
        opts.historyDepth = 0;
        opts.maxSubscribers = options.maxReaders;
        opts.maxLeasesPerSubscriber = options.maxLeases;
        opts.maxLoans = options.maxLoans;
        opts.overflowPolicy = ::rosa::direct::OverflowPolicy::kDropOldest;
        auto pub = (*domain)->openPublisher<::rosa::direct::Fixed<ImuMeasurement>>(*channel, opts);
        if (!pub)
            return tl::make_unexpected(mapDirectError(pub.error()));
        auto reg = DirectDirectory::announce(**domain, channelName);
        return std::shared_ptr<MeasurementWriter>(
            new MeasurementWriter(std::move(*domain), std::move(*pub), std::move(reg)));
    }

    tl::expected<Loan<ImuMeasurement>, TransportFailure> loan() {
        auto loaned = publisher_.loan();
        if (!loaned)
            return tl::make_unexpected(mapDirectError(loaned.error()));
        return makeFixedLoan<ImuMeasurement>(std::move(*loaned), this, [](ImuMeasurement& m) { return m.valid(); });
    }

    const void* owner() const noexcept {
        return this;
    }

    void close() noexcept {
        directoryReg_.release();
        publisher_.close();
    }

   private:
    MeasurementWriter(std::shared_ptr<::rosa::direct::Domain> domain,
                      ::rosa::direct::Publisher<::rosa::direct::Fixed<ImuMeasurement>> publisher,
                      DirectDirectoryRegistration directoryReg)
        : domain_(std::move(domain)), publisher_(std::move(publisher)), directoryReg_(std::move(directoryReg)) {
    }

    std::shared_ptr<::rosa::direct::Domain> domain_;
    ::rosa::direct::Publisher<::rosa::direct::Fixed<ImuMeasurement>> publisher_;
    DirectDirectoryRegistration directoryReg_;
};

class ImuPort final : public ImuServantPort {
   public:
    ImuPort(std::string imuId, std::shared_ptr<MeasurementWriter> measurements, std::shared_ptr<InfoStream> info,
            std::shared_ptr<StatusStream> status)
        : imuId_(std::move(imuId)),
          measurements_(std::move(measurements)),
          info_(std::move(info)),
          status_(std::move(status)) {
    }

    tl::expected<Loan<ImuMeasurement>, FailureType> loanMeasurement() override {
        return measurements_->loan();
    }
    tl::expected<void, FailureType> writeMeasurement(Loan<ImuMeasurement>&& measurement) override {
        if (!DirectChannelAccess::ownedBy(measurement, measurements_->owner()))
            return failure(TransportError::kProtocol);
        return DirectChannelAccess::writeLoan(std::move(measurement));
    }
    tl::expected<::rosa::hardware::direct::Reader<ImuMeasurement>, FailureType> openMeasurements() override {
        return openIceoryx2ImuMeasurements(imuId_);
    }
    tl::expected<void, FailureType> writeStatus(const ImuStatus& status) override {
        ImuStatusWire wire;
        if (!toWire(status, wire))
            return failure(TransportError::kProtocol);
        return status_->write(wire);
    }
    void close() noexcept {
        measurements_->close();
        info_->close();
        status_->close();
    }

   private:
    const std::string imuId_;
    const std::shared_ptr<MeasurementWriter> measurements_;
    const std::shared_ptr<InfoStream> info_;
    const std::shared_ptr<StatusStream> status_;
};
} // namespace

struct ImuServiceIceoryx2Host::Impl {
    Impl(std::shared_ptr<ImuServant> hosted, ImuHostOptions opts) : servant(std::move(hosted)), options(opts) {
    }

    tl::expected<void, FailureType> open() {
        const auto& id = servant->imuId();
        const StreamSizing sizing{options.maxReaders, 2, options.maxLeases};
        auto info = InfoStream::open(imuName(id, kSensorInfo), sizing);
        if (!info)
            return tl::make_unexpected(info.error());
        ImuDescriptorWire infoWire;
        if (!toWire(servant->description().descriptor, infoWire))
            return failure(TransportError::kProtocol);
        if (auto written = (*info)->write(infoWire); !written)
            return written;
        auto status = StatusStream::open(imuName(id, kSensorStatus), sizing);
        if (!status)
            return tl::make_unexpected(status.error());
        auto measurements = MeasurementWriter::open(id, options);
        if (!measurements)
            return tl::make_unexpected(measurements.error());
        port = std::make_shared<ImuPort>(id, std::move(*measurements), std::move(*info), std::move(*status));
        if (!ServantAccess::attach(*servant, port))
            return failure(TransportError::kProtocol);
        return {};
    }

    void close() noexcept {
        if (port) {
            ServantAccess::detach(*servant, *port);
            port->close();
            port.reset();
        }
    }

    const std::shared_ptr<ImuServant> servant;
    const ImuHostOptions options;
    std::shared_ptr<ImuPort> port;
    std::atomic<bool> running{false};
};

ImuServiceIceoryx2Host::ImuServiceIceoryx2Host(std::shared_ptr<ImuServant> servant, ImuHostOptions options)
    : impl_(std::make_unique<Impl>(std::move(servant), options)) {
}

ImuServiceIceoryx2Host::~ImuServiceIceoryx2Host() {
    stop();
}

tl::expected<void, ImuServiceIceoryx2Host::FailureType> ImuServiceIceoryx2Host::start() {
    if (running())
        return {};
    if (!impl_->servant || ServantAccess::attached(*impl_->servant))
        return failure(TransportError::kProtocol);
    const auto& options = impl_->options;
    if (!validDescriptor(impl_->servant->description().descriptor) || options.maxReaders == 0 ||
        options.queueDepth == 0 || options.maxLeases == 0 || options.maxLoans == 0)
        return failure(TransportError::kProtocol);
    auto opened = impl_->open();
    if (!opened) {
        impl_->close();
        return opened;
    }
    impl_->running.store(true, std::memory_order_release);
    return {};
}

void ImuServiceIceoryx2Host::stop() noexcept {
    impl_->running.store(false, std::memory_order_release);
    impl_->close();
}

bool ImuServiceIceoryx2Host::running() const noexcept {
    return impl_->running.load(std::memory_order_acquire);
}

std::string_view ImuServiceIceoryx2Host::servicePrefix() noexcept {
    return kImuPrefix;
}

} // namespace rosa::hardware::direct::detail
