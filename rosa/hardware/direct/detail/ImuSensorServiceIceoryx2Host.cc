#include "rosa/hardware/direct/detail/ImuSensorServiceIceoryx2Host.h"

#include <atomic>
#include <iox2/iceoryx2.hpp>
#include <thread>
#include <utility>

#include "rosa/direct/detail/HandleFactory.h"
#include "rosa/direct/detail/Iceoryx2Reader.h"
#include "rosa/direct/detail/Iceoryx2Writer.h"
#include "rosa/hardware/detail/ImuSensorServiceGatewayProxy.h"
#include "rosa/hardware/direct/detail/Iceoryx2Protocol.h"
#include "rosa/hardware/direct/detail/Iceoryx2Requests.h"
#include "rosa/hardware/direct/detail/Iceoryx2Streams.h"
#include "rosa/hardware/direct/detail/ImuWire.h"
#include "rosa/hardware/direct/detail/ServantPort.h"

namespace rosa::hardware::direct::detail {
namespace {
using ::rosa::direct::Loan;
using ::rosa::direct::detail::HandleFactory;
using ::rosa::direct::detail::Iceoryx2Node;
using MeasurementStream = SampleStream<ImuMeasurement, void, ImuMeasurement>;
using InfoStream = StateStream<ImuDeviceInfoWire>;
using StatusStream = StateStream<ImuSensorStatusWire>;
using CalibrateServer = RequestServer<CalibrateRequest, Reply>;

tl::unexpected<Failure<TransportError>> failure(TransportError error) {
    return tl::make_unexpected(Failure<TransportError>(error));
}

WallTimestamp wallClock() noexcept {
    return std::chrono::time_point_cast<WallTimestamp::duration>(std::chrono::system_clock::now());
}

tl::expected<std::unique_ptr<MeasurementStream>, Failure<TransportError>> openMeasurements(
    const std::shared_ptr<Iceoryx2Node>& node, const ImuDeviceInfo& info, const ImuHostOptions& options) {
    const StreamSizing sizing{options.maxReaders, options.queueDepth, options.maxLeases};
    auto opened =
        openStatePublisher<ImuMeasurement>(*node, imuName(info.sensorId, kImuMeasurements), sizing, options.maxLoans);
    if (!opened)
        return tl::make_unexpected(opened.error());
    const SensorId sensorId(info.sensorId);
    auto writer = MeasurementStream::Writer::assemble(
        node, std::move(opened->publisher), std::move(opened->notifier),
        [sensorId](MeasurementStream::Writer::SampleUninit&, ImuMeasurement& measurement) {
            measurement.sensorId = sensorId;
        },
        [sensorId, info](MeasurementStream::Writer::SampleUninit&, ImuMeasurement& measurement) {
            measurement.sensorId = sensorId;
            if (!supportedBy(measurement, info))
                return false;
            if (measurement.timestamp == WallTimestamp{})
                measurement.timestamp = wallClock();
            return true;
        },
        options.maxLoans);
    return std::unique_ptr<MeasurementStream>(new MeasurementStream{std::move(opened->service), std::move(writer), {}});
}

// The writers of one unit, attached to the servant while the host runs.
class UnitPort final : public ImuServantPort {
   public:
    UnitPort(std::string sensorId, std::unique_ptr<MeasurementStream> measurements, std::shared_ptr<InfoStream> info,
             std::shared_ptr<StatusStream> status)
        : sensorId_(std::move(sensorId)),
          measurements_(std::move(measurements)),
          info_(std::move(info)),
          status_(std::move(status)) {
    }
    tl::expected<Loan<ImuMeasurement>, FailureType> loanMeasurement() override {
        return measurements_->writer->loan();
    }
    tl::expected<void, FailureType> writeMeasurement(Loan<ImuMeasurement>&& measurement) override {
        if (!HandleFactory::ownedBy(measurement, measurements_->writer->owner()))
            return failure(TransportError::kInvalidArgument);
        return HandleFactory::write(std::move(measurement));
    }
    tl::expected<::rosa::direct::Reader<ImuMeasurement>, FailureType> openMeasurements() override {
        return openIceoryx2ImuMeasurements(sensorId_);
    }
    tl::expected<void, FailureType> writeStatus(const ImuSensorStatus& status, bool measurementsWritten) override {
        ImuSensorStatusWire wire;
        if (!toWire(status, measurementsWritten, wire))
            return failure(TransportError::kInvalidArgument);
        return status_->write(wire);
    }
    // Readers that joined since the last call get each stream's latest value.
    void welcome() {
        info_->welcome();
        status_->welcome();
        measurements_->welcome();
    }
    void close() noexcept {
        measurements_->writer->close();
        info_->close();
        status_->close();
    }

   private:
    const std::string sensorId_;
    const std::unique_ptr<MeasurementStream> measurements_;
    const std::shared_ptr<InfoStream> info_;
    const std::shared_ptr<StatusStream> status_;
};

template <class Result>
void answer(Reply& reply, const Result& result) {
    if (result)
        reply.accepted = 1;
    else
        ::rosa::hardware::direct::detail::fail(reply, result.error());
}
} // namespace

struct ImuSensorServiceIceoryx2Host::Impl {
    Impl(std::shared_ptr<ImuSensorServant> hosted, ImuHostOptions opts) : servant(std::move(hosted)), options(opts) {
    }

    tl::expected<void, FailureType> open() {
        auto created =
            ::iox2::NodeBuilder().signal_handling_mode(::iox2::SignalHandlingMode::Disabled).create<kIceoryx2Ipc>();
        if (!created.has_value())
            return failure(TransportError::kUnavailable);
        auto node = std::make_shared<Iceoryx2Node>(std::move(created.value()));
        // A crashed predecessor's publishers would otherwise occupy the single slots.
        ::rosa::direct::detail::cleanupDeadIceoryx2Nodes(*node);
        const auto& info = servant->description().info;
        const auto& id = info.sensorId;
        const StreamSizing sizing{options.maxReaders, options.queueDepth, options.maxLeases};
        // The description is static: written once, before any reader can see the unit.
        auto infoStream = InfoStream::open(node, imuName(id, kSensorInfo), sizing);
        if (!infoStream)
            return tl::make_unexpected(infoStream.error());
        ImuDeviceInfoWire infoWire;
        if (!toWire(info, infoWire))
            return failure(TransportError::kInvalidArgument);
        auto written = (*infoStream)->write(infoWire);
        if (!written)
            return written;
        auto status = StatusStream::open(node, imuName(id, kSensorStatus), sizing);
        if (!status)
            return tl::make_unexpected(status.error());
        auto measurements = openMeasurements(node, info, options);
        if (!measurements)
            return tl::make_unexpected(measurements.error());
        port = std::make_shared<UnitPort>(id, std::move(*measurements), std::move(*infoStream), std::move(*status));

        auto ready = responder.open(node, imuName(id, kSensorRequestsReady), options.maxProxies,
                                    ::rosa::hardware::kImuSensorServiceServiceName);
        if (!ready)
            return ready;
        auto server = responder.openServer<CalibrateRequest, Reply>(imuName(id, kImuCalibrateZeroBias),
                                                                    kImuCalibrateZeroBias.name);
        if (!server)
            return failure(TransportError::kUnavailable);
        calibrate = std::move(*server);
        if (!ServantAccess::attach(*servant, port))
            return failure(TransportError::kFailedPrecondition);
        return {};
    }

    // Detached first, so new servant calls fail with kUnavailable; one already
    // holding the port fails on the closed writers. The calibration thread is
    // joined before.
    void close() noexcept {
        if (calibration.joinable())
            calibration.join();
        if (port) {
            ServantAccess::detach(*servant, *port);
            port->close();
            port.reset();
        }
        nextReaderCheck = {};
        calibrate.reset();
        responder.close();
    }

    void serve() {
        while (running.load(std::memory_order_acquire)) {
            bool handled = responder.drainDeferred(
                *calibrate, [this](Iceoryx2Responder::Pending<CalibrateRequest, Reply> pending) {
                    const CalibrateRequest copy = pending.payload();
                    start(std::move(pending), std::chrono::nanoseconds(copy.durationNs));
                });
            welcomeReaders();
            if (!handled)
                responder.wait();
        }
    }

    // Answers at once unless the calibration can begin; then runs it on the
    // calibration thread, which answers when it ends. Only one calibration
    // begins at a time, so a previous thread has ended its hook.
    void start(Iceoryx2Responder::Pending<CalibrateRequest, Reply> pending, std::chrono::nanoseconds duration) {
        auto begun = ServantAccess::beginCalibration(*servant, duration);
        if (!begun) {
            Reply reply{};
            answer(reply, begun);
            pending.answer(reply);
            return;
        }
        if (calibration.joinable())
            calibration.join();
        // Shared, so the request survives a thread that fails to start.
        auto request = std::make_shared<Iceoryx2Responder::Pending<CalibrateRequest, Reply>>(std::move(pending));
        auto run = [this, duration, request] {
            Reply reply{};
            try {
                answer(reply, ServantAccess::runCalibration(*servant, duration));
            } catch (...) {
                reply = Reply{};
                reply.transportError = static_cast<int32_t>(TransportError::kInternal);
            }
            request->answer(reply);
        };
        try {
            calibration = std::thread(run);
        } catch (...) {
            // Without a thread, calibrate here: the request thread waits for it.
            run();
        }
    }

    // At most once per wait, hand readers that joined the latest values.
    void welcomeReaders() {
        const auto now = std::chrono::steady_clock::now();
        if (now < nextReaderCheck)
            return;
        nextReaderCheck = now + Iceoryx2Responder::kWait;
        port->welcome();
    }

    const std::shared_ptr<ImuSensorServant> servant;
    const ImuHostOptions options;
    std::shared_ptr<UnitPort> port;
    Iceoryx2Responder responder;
    std::unique_ptr<CalibrateServer> calibrate;
    std::thread calibration;
    std::chrono::steady_clock::time_point nextReaderCheck{};
    std::atomic<bool> running{false};
    std::thread thread;
};

ImuSensorServiceIceoryx2Host::ImuSensorServiceIceoryx2Host(std::shared_ptr<ImuSensorServant> servant,
                                                           ImuHostOptions options)
    : impl_(std::make_unique<Impl>(std::move(servant), options)) {
}

ImuSensorServiceIceoryx2Host::~ImuSensorServiceIceoryx2Host() {
    stop();
}

tl::expected<void, ImuSensorServiceIceoryx2Host::FailureType> ImuSensorServiceIceoryx2Host::start() {
    if (running())
        return {};
    if (!impl_->servant || ServantAccess::attached(*impl_->servant))
        return failure(TransportError::kFailedPrecondition);
    const auto& options = impl_->options;
    if (!validInfo(impl_->servant->description().info) || options.maxReaders == 0 || options.queueDepth == 0 ||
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

void ImuSensorServiceIceoryx2Host::stop() noexcept {
    impl_->running.store(false, std::memory_order_release);
    if (impl_->thread.joinable())
        impl_->thread.join();
    impl_->close();
}

bool ImuSensorServiceIceoryx2Host::running() const noexcept {
    return impl_->running.load(std::memory_order_acquire);
}

} // namespace rosa::hardware::direct::detail
