#include "rosa/hardware/direct/detail/ChassisIceoryx2Host.h"

#include <atomic>
#include <iox2/iceoryx2.hpp>
#include <thread>
#include <utility>

#include "rosa/direct/detail/HandleFactory.h"
#include "rosa/direct/detail/Iceoryx2Reader.h"
#include "rosa/direct/detail/Iceoryx2Writer.h"
#include "rosa/hardware/detail/ChassisGatewayProxy.h"
#include "rosa/hardware/direct/detail/ChassisWire.h"
#include "rosa/hardware/direct/detail/Iceoryx2Protocol.h"
#include "rosa/hardware/direct/detail/Iceoryx2Requests.h"
#include "rosa/hardware/direct/detail/Iceoryx2Streams.h"
#include "rosa/hardware/direct/detail/ServantPort.h"
#include "rosa/hardware/direct/detail/WireValues.h"

namespace rosa::hardware::direct::detail {
namespace {
using ::rosa::direct::Loan;
using ::rosa::direct::detail::HandleFactory;
using ::rosa::direct::detail::Iceoryx2Node;
using OdometryStream = SampleStream<Odometry, void, Odometry>;
using InfoStream = StateStream<ChassisDeviceInfoWire>;
using StatusStream = StateStream<ChassisStatusWire>;

tl::unexpected<Failure<TransportError>> failure(TransportError error) {
    return tl::make_unexpected(Failure<TransportError>(error));
}

WallTimestamp wallClock() noexcept {
    return std::chrono::time_point_cast<WallTimestamp::duration>(std::chrono::system_clock::now());
}

bool validDescription(const ChassisServant::Description& description) {
    return validInfo(description.info) && description.defaultWatchdogTimeout.count() > 0 &&
           knownEnumerator(description.initialMode);
}

tl::expected<std::unique_ptr<OdometryStream>, Failure<TransportError>> openOdometry(
    const std::shared_ptr<Iceoryx2Node>& node, const ChassisHostOptions& options) {
    const StreamSizing sizing{options.maxReaders, options.queueDepth, options.maxLeases};
    auto opened = openStatePublisher<Odometry>(*node, chassisName(kChassisOdometry), sizing, options.maxLoans);
    if (!opened)
        return tl::make_unexpected(opened.error());
    auto writer = OdometryStream::Writer::assemble(
        node, std::move(opened->publisher), std::move(opened->notifier), nullptr,
        [](OdometryStream::Writer::SampleUninit&, Odometry& odometry) {
            if (!odometry.valid())
                return false;
            if (odometry.timestamp == WallTimestamp{})
                odometry.timestamp = wallClock();
            return true;
        },
        options.maxLoans);
    return std::unique_ptr<OdometryStream>(new OdometryStream{std::move(opened->service), std::move(writer), {}});
}

// The writers of the chassis, attached to the servant while the host runs.
class ChassisPort final : public ChassisServantPort {
   public:
    ChassisPort(std::unique_ptr<OdometryStream> odometry, std::shared_ptr<InfoStream> info,
                std::shared_ptr<StatusStream> status)
        : odometry_(std::move(odometry)), info_(std::move(info)), status_(std::move(status)) {
    }
    tl::expected<Loan<Odometry>, FailureType> loanOdometry() override {
        return odometry_->writer->loan();
    }
    tl::expected<void, FailureType> writeOdometry(Loan<Odometry>&& odometry) override {
        if (!HandleFactory::ownedBy(odometry, odometry_->writer->owner()))
            return failure(TransportError::kInvalidArgument);
        return HandleFactory::write(std::move(odometry));
    }
    tl::expected<::rosa::direct::Reader<Odometry>, FailureType> openOdometry() override {
        return openIceoryx2Odometry();
    }
    tl::expected<void, FailureType> writeStatus(const ChassisStatus& status, bool odometryWritten) override {
        ChassisStatusWire wire;
        toWire(status, odometryWritten, wire);
        return status_->write(wire);
    }
    // Readers that joined since the last call get each stream's latest value.
    void welcome() {
        info_->welcome();
        status_->welcome();
        odometry_->welcome();
    }
    void close() noexcept {
        odometry_->writer->close();
        info_->close();
        status_->close();
    }

   private:
    const std::unique_ptr<OdometryStream> odometry_;
    const std::shared_ptr<InfoStream> info_;
    const std::shared_ptr<StatusStream> status_;
};

void malformed(int32_t& transportError) {
    transportError = static_cast<int32_t>(TransportError::kInvalidArgument);
}
} // namespace

struct ChassisIceoryx2Host::Impl {
    Impl(std::shared_ptr<ChassisServant> hosted, ChassisHostOptions opts) : servant(std::move(hosted)), options(opts) {
    }

    tl::expected<void, FailureType> open() {
        auto created =
            ::iox2::NodeBuilder().signal_handling_mode(::iox2::SignalHandlingMode::Disabled).create<kIceoryx2Ipc>();
        if (!created.has_value())
            return failure(TransportError::kUnavailable);
        auto node = std::make_shared<Iceoryx2Node>(std::move(created.value()));
        // A crashed predecessor's publishers would otherwise occupy the single slots.
        ::rosa::direct::detail::cleanupDeadIceoryx2Nodes(*node);
        const StreamSizing sizing{options.maxReaders, options.queueDepth, options.maxLeases};
        // The description is static: written once, before any reader can see the chassis.
        auto info = InfoStream::open(node, chassisName(kChassisInfo), sizing);
        if (!info)
            return tl::make_unexpected(info.error());
        ChassisDeviceInfoWire infoWire;
        if (!toWire(servant->description().info, infoWire))
            return failure(TransportError::kInvalidArgument);
        auto written = (*info)->write(infoWire);
        if (!written)
            return written;
        auto status = StatusStream::open(node, chassisName(kChassisStatus), sizing);
        if (!status)
            return tl::make_unexpected(status.error());
        auto odometry = openOdometry(node, options);
        if (!odometry)
            return tl::make_unexpected(odometry.error());
        port = std::make_shared<ChassisPort>(std::move(*odometry), std::move(*info), std::move(*status));

        auto ready = responder.open(node, chassisName(kChassisRequestsReady), options.maxProxies,
                                    ::rosa::hardware::kChassisServiceName);
        if (!ready)
            return ready;
        bool opened = open(drive, kChassisDrive) && open(stop, kChassisStop) &&
                      open(enterFreeDrive, kChassisEnterFreeDrive) && open(park, kChassisPark) &&
                      open(estop, kChassisEstop) && open(resetEstop, kChassisResetEstop) &&
                      open(resetOdometry, kChassisResetOdometry);
        if (!opened)
            return failure(TransportError::kUnavailable);
        if (!ServantAccess::attach(*servant, port))
            return failure(TransportError::kFailedPrecondition);
        return {};
    }

    template <class Payload, class Response>
    bool open(std::unique_ptr<RequestServer<Payload, Response>>& server, RpcMethodDescriptor method) {
        auto opened = responder.openServer<Payload, Response>(chassisName(method), method.name);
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
        drive.reset();
        stop.reset();
        enterFreeDrive.reset();
        park.reset();
        estop.reset();
        resetEstop.reset();
        resetOdometry.reset();
        responder.close();
    }

    // Each handler works on a private copy of the request payload.
    void serve() {
        ChassisServant& chassis = *servant;
        while (running.load(std::memory_order_acquire)) {
            bool handled = responder.drain(*drive, [&](auto& request, Reply& reply) {
                const DriveRequest copy = request.payload();
                if (!copy.watchdogTimeoutNs.valid())
                    return malformed(reply.transportError);
                tl::optional<std::chrono::nanoseconds> timeout;
                if (copy.watchdogTimeoutNs)
                    timeout = std::chrono::nanoseconds(*copy.watchdogTimeoutNs);
                answer(reply, chassis.drive(copy.velocity, timeout));
            });
            handled |= responder.drain(*stop, [&](auto&, Reply& reply) { answer(reply, chassis.stop()); });
            handled |=
                responder.drain(*enterFreeDrive, [&](auto&, Reply& reply) { answer(reply, chassis.enterFreeDrive()); });
            handled |= responder.drain(*park, [&](auto&, Reply& reply) { answer(reply, chassis.park()); });
            handled |= responder.drain(*estop, [&](auto&, Reply& reply) { answer(reply, chassis.estop()); });
            handled |= responder.drain(*resetEstop, [&](auto&, Reply& reply) { answer(reply, chassis.resetEstop()); });
            handled |= responder.drain(*resetOdometry, [&](auto& request, Reply& reply) {
                const ResetOdometryRequest copy = request.payload();
                if (!copy.valid())
                    return malformed(reply.transportError);
                answer(reply, chassis.resetOdometry(copy.toOptional()));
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

    const std::shared_ptr<ChassisServant> servant;
    const ChassisHostOptions options;
    std::shared_ptr<ChassisPort> port;
    Iceoryx2Responder responder;
    std::unique_ptr<RequestServer<DriveRequest, Reply>> drive;
    std::unique_ptr<RequestServer<NoArguments, Reply>> stop;
    std::unique_ptr<RequestServer<NoArguments, Reply>> enterFreeDrive;
    std::unique_ptr<RequestServer<NoArguments, Reply>> park;
    std::unique_ptr<RequestServer<NoArguments, Reply>> estop;
    std::unique_ptr<RequestServer<NoArguments, Reply>> resetEstop;
    std::unique_ptr<RequestServer<ResetOdometryRequest, Reply>> resetOdometry;
    std::chrono::steady_clock::time_point nextReaderCheck{};
    std::atomic<bool> running{false};
    std::thread thread;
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

void ChassisIceoryx2Host::stop() noexcept {
    impl_->running.store(false, std::memory_order_release);
    if (impl_->thread.joinable())
        impl_->thread.join();
    impl_->close();
}

bool ChassisIceoryx2Host::running() const noexcept {
    return impl_->running.load(std::memory_order_acquire);
}

} // namespace rosa::hardware::direct::detail
