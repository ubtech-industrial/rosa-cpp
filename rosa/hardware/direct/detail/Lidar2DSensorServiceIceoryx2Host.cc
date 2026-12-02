#include "rosa/hardware/direct/detail/Lidar2DSensorServiceIceoryx2Host.h"

#include <atomic>
#include <iox2/iceoryx2.hpp>
#include <thread>
#include <utility>

#include "rosa/direct/detail/HandleFactory.h"
#include "rosa/direct/detail/Iceoryx2Reader.h"
#include "rosa/direct/detail/Iceoryx2Writer.h"
#include "rosa/hardware/detail/Lidar2DSensorServiceGatewayProxy.h"
#include "rosa/hardware/direct/detail/Iceoryx2Protocol.h"
#include "rosa/hardware/direct/detail/Iceoryx2Requests.h"
#include "rosa/hardware/direct/detail/Iceoryx2Streams.h"
#include "rosa/hardware/direct/detail/Lidar2dWire.h"
#include "rosa/hardware/direct/detail/ServantPort.h"

namespace rosa::hardware::direct::detail {
namespace {
using ::rosa::direct::Loan;
using ::rosa::direct::detail::HandleFactory;
using ::rosa::direct::detail::Iceoryx2Node;
using ScanStream = SampleStream<::iox2::bb::Slice<float>, ScanHeader, LaserScan>;
using InfoStream = StateStream<Lidar2DDeviceInfoWire>;
using StatusStream = StateStream<Lidar2DStatusWire>;

tl::unexpected<Failure<TransportError>> failure(TransportError error) {
    return tl::make_unexpected(Failure<TransportError>(error));
}

WallTimestamp wallClock() noexcept {
    return std::chrono::time_point_cast<WallTimestamp::duration>(std::chrono::system_clock::now());
}

// Floats a scan of beams rays takes: ranges, and as many intensities when measured.
uint64_t floatsOf(uint64_t beams, bool intensities) noexcept {
    return intensities ? 2 * beams : beams;
}

bool validDescription(const Lidar2DSensorServant::Description& description) {
    return validInfo(description.info) && description.maxBeams > 0;
}

tl::expected<std::unique_ptr<ScanStream>, Failure<TransportError>> openScans(
    const std::shared_ptr<Iceoryx2Node>& node, const Lidar2DSensorServant::Description& description,
    const Lidar2DHostOptions& options) {
    const auto& info = description.info;
    const auto name = lidar2dName(info.sensorId, kLidar2DScans);
    auto dataName = ::iox2::ServiceName::create(name.c_str());
    auto ready = ::iox2::ServiceName::create(readyName(name).c_str());
    if (!dataName.has_value() || !ready.has_value())
        return failure(TransportError::kInvalidArgument);
    // history 1 for getLatestScan.
    auto service = node->service_builder(dataName.value())
                       .publish_subscribe<::iox2::bb::Slice<float>>()
                       .user_header<ScanHeader>()
                       .history_size(1)
                       .subscriber_max_buffer_size(options.queueDepth)
                       .subscriber_max_borrowed_samples(options.maxLeases)
                       .max_subscribers(options.maxReaders)
                       .max_publishers(1)
                       .open_or_create();
    if (!service.has_value())
        return failure(TransportError::kUnavailable);
    auto publisher = service.value()
                         .publisher_builder()
                         .initial_max_slice_len(floatsOf(description.maxBeams, info.supportsIntensity))
                         .max_loaned_samples(options.maxLoans)
                         .create();
    auto event = node->service_builder(ready.value())
                     .event()
                     .max_notifiers(1)
                     .max_listeners(options.maxReaders)
                     .open_or_create();
    if (!publisher.has_value() || !event.has_value())
        return failure(TransportError::kUnavailable);
    auto notifier = event.value().notifier_builder().create();
    if (!notifier.has_value())
        return failure(TransportError::kUnavailable);
    const SensorId sensorId(info.sensorId);
    const bool intensities = info.supportsIntensity;
    auto writer = ScanStream::Writer::assemble(
        node, std::move(publisher.value()), std::move(notifier.value()),
        [sensorId, intensities](ScanStream::Writer::SampleUninit& sample, LaserScan& scan) {
            auto payload = sample.payload_mut();
            const size_t beams = intensities ? payload.number_of_elements() / 2 : payload.number_of_elements();
            LaserScanBinder::bind(scan, gsl::span<float>(payload.data(), beams),
                                  gsl::span<float>(payload.data() + beams, intensities ? beams : 0));
            scan.sensorId = sensorId;
        },
        // The spans are bound above and cannot be re-pointed, so only the fields need checking.
        [sensorId](ScanStream::Writer::SampleUninit& sample, LaserScan& scan) {
            scan.sensorId = sensorId;
            if (!scan.valid())
                return false;
            if (scan.timestamp == WallTimestamp{})
                scan.timestamp = wallClock();
            auto& header = sample.user_header_mut();
            header.sensorId = scan.sensorId;
            header.frameId = scan.frameId;
            header.timestamp = scan.timestamp;
            header.angleMin = scan.angleMin;
            header.angleMax = scan.angleMax;
            header.angleIncrement = scan.angleIncrement;
            header.timeIncrement = scan.timeIncrement;
            header.scanTime = scan.scanTime;
            header.rangeMin = scan.rangeMin;
            header.rangeMax = scan.rangeMax;
            header.rangeCount = static_cast<uint32_t>(scan.ranges().size());
            header.intensityCount = static_cast<uint32_t>(scan.intensities().size());
            return true;
        },
        options.maxLoans);
    return std::unique_ptr<ScanStream>(new ScanStream{std::move(service.value()), std::move(writer), {}});
}

// The writers of one scanner, attached to the servant while the host runs.
class ScannerPort final : public Lidar2DServantPort {
   public:
    ScannerPort(std::string sensorId, bool intensities, std::unique_ptr<ScanStream> scans,
                std::shared_ptr<InfoStream> info, std::shared_ptr<StatusStream> status)
        : sensorId_(std::move(sensorId)),
          intensities_(intensities),
          scans_(std::move(scans)),
          info_(std::move(info)),
          status_(std::move(status)) {
    }
    tl::expected<Loan<LaserScan>, FailureType> loanScan(uint32_t beams) override {
        return scans_->writer->loan(floatsOf(beams, intensities_));
    }
    bool issued(const Loan<LaserScan>& scan) const override {
        return HandleFactory::ownedBy(scan, scans_->writer->owner());
    }
    tl::expected<void, FailureType> writeScan(Loan<LaserScan>&& scan) override {
        if (!issued(scan))
            return failure(TransportError::kInvalidArgument);
        return HandleFactory::write(std::move(scan));
    }
    tl::expected<::rosa::direct::Reader<LaserScan>, FailureType> openScans() override {
        return openIceoryx2LaserScans(sensorId_);
    }
    tl::expected<void, FailureType> writeStatus(const Lidar2DStatus& status, bool scansWritten) override {
        Lidar2DStatusWire wire;
        if (!toWire(status, scansWritten, wire))
            return failure(TransportError::kInvalidArgument);
        return status_->write(wire);
    }
    // Readers that joined since the last call get each stream's latest value.
    void welcome() {
        info_->welcome();
        status_->welcome();
        scans_->welcome();
    }
    void close() noexcept {
        scans_->writer->close();
        info_->close();
        status_->close();
    }

   private:
    const std::string sensorId_;
    const bool intensities_;
    const std::unique_ptr<ScanStream> scans_;
    const std::shared_ptr<InfoStream> info_;
    const std::shared_ptr<StatusStream> status_;
};
} // namespace

struct Lidar2DSensorServiceIceoryx2Host::Impl {
    Impl(std::shared_ptr<Lidar2DSensorServant> hosted, Lidar2DHostOptions opts)
        : servant(std::move(hosted)), options(opts) {
    }

    tl::expected<void, FailureType> open() {
        // The process Runtime owns SIGINT/SIGTERM. Transport waits must not intercept them.
        auto created =
            ::iox2::NodeBuilder().signal_handling_mode(::iox2::SignalHandlingMode::Disabled).create<kIceoryx2Ipc>();
        if (!created.has_value())
            return failure(TransportError::kUnavailable);
        auto node = std::make_shared<Iceoryx2Node>(std::move(created.value()));
        // A crashed predecessor's publishers would otherwise occupy the single slots.
        ::rosa::direct::detail::cleanupDeadIceoryx2Nodes(*node);
        const auto& description = servant->description();
        const auto& id = description.info.sensorId;
        const StreamSizing sizing{options.maxReaders, options.queueDepth, options.maxLeases};
        // The description is static: written once, before any reader can see the scanner.
        auto info = InfoStream::open(node, lidar2dName(id, kSensorInfo), sizing);
        if (!info)
            return tl::make_unexpected(info.error());
        Lidar2DDeviceInfoWire infoWire;
        if (!toWire(description.info, infoWire))
            return failure(TransportError::kInvalidArgument);
        auto written = (*info)->write(infoWire);
        if (!written)
            return written;
        auto status = StatusStream::open(node, lidar2dName(id, kSensorStatus), sizing);
        if (!status)
            return tl::make_unexpected(status.error());
        auto scans = openScans(node, description, options);
        if (!scans)
            return tl::make_unexpected(scans.error());
        port = std::make_shared<ScannerPort>(id, description.info.supportsIntensity, std::move(*scans),
                                             std::move(*info), std::move(*status));

        auto ready = responder.open(node, lidar2dName(id, kSensorRequestsReady), options.maxProxies,
                                    ::rosa::hardware::kLidar2DSensorServiceServiceName);
        if (!ready)
            return ready;
        bool opened = open(startScanning, kLidar2DStartScanning) && open(stopScanning, kLidar2DStopScanning) &&
                      open(setFrequency, kLidar2DSetScanFrequency);
        if (!opened)
            return failure(TransportError::kUnavailable);
        if (!ServantAccess::attach(*servant, port))
            return failure(TransportError::kFailedPrecondition);
        return {};
    }

    template <class Payload, class Response>
    bool open(std::unique_ptr<RequestServer<Payload, Response>>& server, RpcMethodDescriptor method) {
        auto opened = responder.openServer<Payload, Response>(lidar2dName(servant->sensorId(), method), method.name);
        if (!opened)
            return false;
        server = std::move(*opened);
        return true;
    }

    // Detached first, so new servant calls fail with kUnavailable; one already
    // holding the port fails on the closed writers.
    void close() noexcept {
        if (port) {
            ServantAccess::detach(*servant, *port);
            port->close();
            port.reset();
        }
        nextReaderCheck = {};
        startScanning.reset();
        stopScanning.reset();
        setFrequency.reset();
        responder.close();
    }

    void serve() {
        Lidar2DSensorServant& scanner = *servant;
        const std::string& id = scanner.sensorId();
        while (running.load(std::memory_order_acquire)) {
            bool handled =
                responder.drain(*startScanning, [&](auto&, Reply& reply) { answer(reply, scanner.startScanning(id)); });
            handled |=
                responder.drain(*stopScanning, [&](auto&, Reply& reply) { answer(reply, scanner.stopScanning(id)); });
            handled |= responder.drain(*setFrequency, [&](auto& request, Reply& reply) {
                const ScanFrequencyRequest copy = request.payload();
                answer(reply, scanner.setScanFrequency(id, copy.frequencyHz));
            });
            welcomeReaders();
            if (!handled)
                responder.wait();
        }
    }

    template <class Result>
    static void answer(Reply& reply, const Result& result) {
        if (result)
            reply.accepted = 1;
        else
            ::rosa::hardware::direct::detail::fail(reply, result.error());
    }

    // At most once per wait, hand readers that joined the latest values.
    void welcomeReaders() {
        const auto now = std::chrono::steady_clock::now();
        if (now < nextReaderCheck)
            return;
        nextReaderCheck = now + Iceoryx2Responder::kWait;
        port->welcome();
    }

    const std::shared_ptr<Lidar2DSensorServant> servant;
    const Lidar2DHostOptions options;
    std::shared_ptr<ScannerPort> port;
    Iceoryx2Responder responder;
    std::unique_ptr<RequestServer<NoArguments, Reply>> startScanning;
    std::unique_ptr<RequestServer<NoArguments, Reply>> stopScanning;
    std::unique_ptr<RequestServer<ScanFrequencyRequest, Reply>> setFrequency;
    std::chrono::steady_clock::time_point nextReaderCheck{};
    std::atomic<bool> running{false};
    std::thread thread;
};

Lidar2DSensorServiceIceoryx2Host::Lidar2DSensorServiceIceoryx2Host(std::shared_ptr<Lidar2DSensorServant> servant,
                                                                   Lidar2DHostOptions options)
    : impl_(std::make_unique<Impl>(std::move(servant), options)) {
}

Lidar2DSensorServiceIceoryx2Host::~Lidar2DSensorServiceIceoryx2Host() {
    stop();
}

tl::expected<void, Lidar2DSensorServiceIceoryx2Host::FailureType> Lidar2DSensorServiceIceoryx2Host::start() {
    if (running())
        return {};
    if (!impl_->servant || ServantAccess::attached(*impl_->servant))
        return failure(TransportError::kFailedPrecondition);
    const auto& options = impl_->options;
    if (!validDescription(impl_->servant->description()) || options.maxReaders == 0 || options.queueDepth == 0 ||
        options.maxLeases == 0 || options.maxLoans == 0 || options.maxProxies == 0)
        return failure(TransportError::kInvalidArgument);
    auto opened = impl_->open();
    if (!opened) {
        impl_->close();
        return opened;
    }
    impl_->running.store(true, std::memory_order_release);
    try {
        impl_->thread = std::thread([impl = impl_.get()] { impl->serve(); });
    } catch (...) {
        impl_->running.store(false, std::memory_order_release);
        impl_->close();
        return failure(TransportError::kResourceExhausted);
    }
    return {};
}

void Lidar2DSensorServiceIceoryx2Host::stop() noexcept {
    impl_->running.store(false, std::memory_order_release);
    if (impl_->thread.joinable())
        impl_->thread.join();
    impl_->close();
}

bool Lidar2DSensorServiceIceoryx2Host::running() const noexcept {
    return impl_->running.load(std::memory_order_acquire);
}

} // namespace rosa::hardware::direct::detail
