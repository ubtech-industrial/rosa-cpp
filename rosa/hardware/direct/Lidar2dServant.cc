#include "rosa/hardware/direct/Lidar2dServant.h"

#include <atomic>
#include <cmath>
#include <mutex>
#include <utility>

#include "rosa/detail/RemoteStateSource.h"
#include "rosa/hardware/direct/detail/LatestSample.h"
#include "rosa/hardware/direct/detail/Lidar2dWire.h"
#include "rosa/hardware/direct/detail/OrderedPublisher.h"
#include "rosa/hardware/direct/detail/ServantPort.h"

namespace rosa::hardware::direct {
namespace {
using ::rosa::direct::Lease;
using ::rosa::direct::Loan;
using ::rosa::direct::Reader;
using TransportFailure = Failure<TransportError>;
using Issue = ::rosa::Issue<TransportError>;

tl::unexpected<TransportFailure> failure(TransportError error) {
    return tl::make_unexpected(TransportFailure(
        error, 0, "lidar operation failed (transport error=" + std::to_string(static_cast<int>(error)) + ")"));
}
template <class Result, class Reason>
tl::unexpected<typename Result::error_type> reject(Reason reason) {
    return tl::make_unexpected(typename Result::error_type(
        reason, 0, "lidar control request rejected (error=" + std::to_string(static_cast<int>(reason)) + ")"));
}

// kInvalidArgument for an id no scanner can have, kNotFound for another scanner.
tl::optional<TransportError> sensorProblem(std::string_view requested, const std::string& own) noexcept {
    if (requested.empty() || requested.size() > kMaxSensorIdLength)
        return TransportError::kInvalidArgument;
    if (requested != own)
        return TransportError::kNotFound;
    return tl::nullopt;
}

template <class Call>
auto hook(detail::OrderedPublisher& publisher, Call call) {
    detail::OrderedPublisher::Hold hold(publisher);
    return call();
}

WallTimestamp wallClock() noexcept {
    return std::chrono::time_point_cast<WallTimestamp::duration>(std::chrono::system_clock::now());
}
} // namespace

struct Lidar2DSensorServant::State {
    explicit State(Description described) : description(std::move(described)) {
        lastStatus = status();
        statusView.onSessionSubscribers([this](size_t count, uint64_t token) {
            if (count == 0)
                return;
            detail::OrderedPublisher::FlushOnExit flush(publisher);
            std::lock_guard<std::mutex> lock(stateMutex);
            publisher.enqueue([this, value = lastStatus, token] {
                statusView.publish(::rosa::StateSnapshot<Lidar2DStatus, Issue>::current(value), token);
            });
        });
    }

    // The callers below hold stateMutex.
    Lidar2DStatus status() const {
        Lidar2DStatus value;
        value.sensorId = description.info.sensorId;
        value.timestamp = wallClock();
        value.state = state;
        value.currentFrequency = frequency;
        value.motorRpm = motorRpm;
        return value;
    }
    void publishStatus() {
        lastStatus = status();
        publisher.enqueue([this, value = lastStatus, written = scansWritten.load()] {
            statusView.publish(::rosa::StateSnapshot<Lidar2DStatus, Issue>::current(value), statusView.session());
            if (auto attached = std::atomic_load(&port))
                (void)attached->writeStatus(value, written);
        });
    }
    void setState(Lidar2DState next) {
        state = next;
        scansAccepted.store(next == Lidar2DState::kScanning, std::memory_order_release);
        publishStatus();
    }

    const Description description;
    // Serializes the calls that reach the apply hooks.
    std::mutex applyMutex;
    // Guards the state below and orders its publication; never held across a
    // hook or while publishing.
    std::mutex stateMutex;
    detail::OrderedPublisher publisher;
    Lidar2DState state{Lidar2DState::kStandby};
    int32_t faultCode{};
    std::string faultMessage;
    double frequency{0};
    tl::optional<double> motorRpm;
    // Read without the lock. Set once a start hook succeeded, cleared before
    // a stop hook runs and by a fault.
    std::atomic<bool> scansAccepted{false};
    // Whether the attached port's stream holds a scan.
    std::atomic<bool> scansWritten{false};
    // Device state outlives observation sessions, just as joint lastStatus does.
    Lidar2DStatus lastStatus;
    ::rosa::detail::RemoteStateSource<Lidar2DStatus, Issue> statusView;
    std::shared_ptr<detail::Lidar2DServantPort> port;
};

Lidar2DSensorServant::Lidar2DSensorServant(Description description)
    : state_(std::make_unique<State>(std::move(description))) {
}

Lidar2DSensorServant::~Lidar2DSensorServant() = default;

const std::string& Lidar2DSensorServant::sensorId() const noexcept {
    return state_->description.info.sensorId;
}

const Lidar2DSensorServant::Description& Lidar2DSensorServant::description() const noexcept {
    return state_->description;
}

tl::expected<std::vector<Lidar2DDeviceInfo>, Lidar2DSensorService::FailureType> Lidar2DSensorServant::listSensors() {
    return std::vector<Lidar2DDeviceInfo>{state_->description.info};
}

tl::expected<std::vector<std::string>, Lidar2DSensorService::FailureType> Lidar2DSensorServant::listSensorIds() {
    return std::vector<std::string>{sensorId()};
}

tl::expected<tl::optional<Lidar2DDeviceInfo>, Lidar2DSensorService::FailureType> Lidar2DSensorServant::getDeviceInfo(
    std::string_view sensorId) {
    if (auto problem = sensorProblem(sensorId, this->sensorId())) {
        if (*problem == TransportError::kNotFound)
            return tl::optional<Lidar2DDeviceInfo>{};
        return failure(*problem);
    }
    return tl::optional<Lidar2DDeviceInfo>(state_->description.info);
}

ScanControlResult Lidar2DSensorServant::startScanning(std::string_view sensorId) {
    if (auto problem = sensorProblem(sensorId, this->sensorId()))
        return reject<ScanControlResult>(*problem);
    auto& state = *state_;
    detail::OrderedPublisher::FlushOnExit flush(state.publisher);
    std::lock_guard<std::mutex> apply(state.applyMutex);
    {
        std::lock_guard<std::mutex> lock(state.stateMutex);
        if (state.state == Lidar2DState::kScanning)
            return tl::make_unexpected(ScanControlResult::error_type(ScanControlError::kAlreadyScanning, 0,
                                                                     this->sensorId() + ": already scanning"));
        if (state.state == Lidar2DState::kFaulted)
            return tl::make_unexpected(
                ScanControlResult::error_type(ScanControlError::kHardwareFault, state.faultCode, state.faultMessage));
    }
    auto result = hook(state.publisher, [&] { return applyStartScanning(); });
    std::lock_guard<std::mutex> lock(state.stateMutex);
    if (!result)
        return tl::make_unexpected(result.error());
    // writeFault from inside the hook wins over its success.
    if (state.state == Lidar2DState::kFaulted)
        return tl::make_unexpected(
            ScanControlResult::error_type(ScanControlError::kHardwareFault, state.faultCode, state.faultMessage));
    state.setState(Lidar2DState::kScanning);
    return {};
}

tl::expected<void, Lidar2DSensorService::FailureType> Lidar2DSensorServant::stopScanning(std::string_view sensorId) {
    if (auto problem = sensorProblem(sensorId, this->sensorId()))
        return failure(*problem);
    auto& state = *state_;
    detail::OrderedPublisher::FlushOnExit flush(state.publisher);
    std::lock_guard<std::mutex> apply(state.applyMutex);
    {
        std::lock_guard<std::mutex> lock(state.stateMutex);
        if (state.state == Lidar2DState::kStandby)
            return {};
        state.scansAccepted.store(false, std::memory_order_release);
    }
    auto result = hook(state.publisher, [&] { return applyStopScanning(); });
    std::lock_guard<std::mutex> lock(state.stateMutex);
    if (!result) {
        state.faultCode = result.error().code();
        state.faultMessage = result.error().message();
        state.setState(Lidar2DState::kFaulted);
        return tl::make_unexpected(result.error());
    }
    state.faultCode = 0;
    state.faultMessage.clear();
    state.setState(Lidar2DState::kStandby);
    return {};
}

ScanFrequencyResult Lidar2DSensorServant::setScanFrequency(std::string_view sensorId, double frequencyHz) {
    if (auto problem = sensorProblem(sensorId, this->sensorId()))
        return reject<ScanFrequencyResult>(*problem);
    auto& state = *state_;
    const auto& info = state.description.info;
    detail::OrderedPublisher::FlushOnExit flush(state.publisher);
    std::lock_guard<std::mutex> apply(state.applyMutex);
    {
        std::lock_guard<std::mutex> lock(state.stateMutex);
        if (state.state == Lidar2DState::kFaulted)
            return tl::make_unexpected(ScanFrequencyResult::error_type(ScanFrequencyError::kHardwareFault,
                                                                       state.faultCode, state.faultMessage));
    }
    if (!std::isfinite(frequencyHz) || frequencyHz < info.minFrequency || frequencyHz > info.maxFrequency)
        return tl::make_unexpected(ScanFrequencyResult::error_type(
            ScanFrequencyError::kFrequencyOutOfRange, 0,
            this->sensorId() + ": scan frequency must be finite and within [" + std::to_string(info.minFrequency) +
                ", " + std::to_string(info.maxFrequency) + "] Hz; requested " + std::to_string(frequencyHz)));
    auto result = hook(state.publisher, [&] { return applyScanFrequency(frequencyHz); });
    if (!result)
        return tl::make_unexpected(result.error());
    return {};
}

tl::expected<Lease<LaserScan>, Lidar2DSensorService::FailureType> Lidar2DSensorServant::getLatestScan(
    std::string_view sensorId) {
    if (auto problem = sensorProblem(sensorId, this->sensorId()))
        return failure(*problem);
    auto port = std::atomic_load(&state_->port);
    if (!port)
        return failure(TransportError::kUnavailable);
    if (!state_->scansWritten.load(std::memory_order_acquire))
        return Lease<LaserScan>{};
    return detail::readLatest<LaserScan>(port->openScans(), detail::kLatestSampleTimeout);
}

tl::expected<Reader<LaserScan>, Lidar2DSensorService::FailureType> Lidar2DSensorServant::subscribeScans(
    std::string_view sensorId) {
    if (auto problem = sensorProblem(sensorId, this->sensorId()))
        return failure(*problem);
    auto port = std::atomic_load(&state_->port);
    if (!port)
        return failure(TransportError::kUnavailable);
    return port->openScans();
}

tl::expected<Lidar2DStatusView, Lidar2DSensorService::FailureType> Lidar2DSensorServant::observeStatus(
    std::string_view sensorId) {
    if (auto problem = sensorProblem(sensorId, this->sensorId()))
        return failure(*problem);
    return state_->statusView.view();
}

tl::expected<Loan<LaserScan>, Lidar2DSensorService::FailureType> Lidar2DSensorServant::loanScan(uint32_t beams) {
    auto& state = *state_;
    if (beams == 0 || beams > state.description.maxBeams)
        return failure(TransportError::kOutOfRange);
    if (!state.scansAccepted.load(std::memory_order_acquire))
        return failure(TransportError::kFailedPrecondition);
    auto port = std::atomic_load(&state.port);
    if (!port)
        return failure(TransportError::kUnavailable);
    return port->loanScan(beams);
}

tl::expected<void, Lidar2DSensorService::FailureType> Lidar2DSensorServant::writeScan(Loan<LaserScan>&& scan) {
    // Consumed on every outcome.
    Loan<LaserScan> consumed(std::move(scan));
    auto& state = *state_;
    auto port = std::atomic_load(&state.port);
    if (!port)
        return failure(TransportError::kUnavailable);
    if (!port->issued(consumed))
        return failure(TransportError::kInvalidArgument);
    if (!state.scansAccepted.load(std::memory_order_acquire))
        return failure(TransportError::kFailedPrecondition);
    auto written = port->writeScan(std::move(consumed));
    if (!written || state.scansWritten.load(std::memory_order_acquire))
        return written;
    detail::OrderedPublisher::FlushOnExit flush(state.publisher);
    std::lock_guard<std::mutex> lock(state.stateMutex);
    // Only the attached port's stream holds it.
    if (std::atomic_load(&state.port) == port && !state.scansWritten.exchange(true, std::memory_order_acq_rel))
        state.publishStatus();
    return written;
}

tl::expected<void, Lidar2DSensorService::FailureType> Lidar2DSensorServant::writeFault() {
    return writeFault(0, sensorId() + ": lidar is faulted");
}

tl::expected<void, Lidar2DSensorService::FailureType> Lidar2DSensorServant::writeFault(int32_t code,
                                                                                       std::string message) {
    auto& state = *state_;
    detail::OrderedPublisher::FlushOnExit flush(state.publisher);
    std::lock_guard<std::mutex> lock(state.stateMutex);
    state.faultCode = code;
    state.faultMessage = std::move(message);
    state.setState(Lidar2DState::kFaulted);
    return {};
}

tl::expected<void, Lidar2DSensorService::FailureType> Lidar2DSensorServant::writeRotation(
    double frequencyHz, tl::optional<double> motorRpm) {
    if (!detail::validRotation(frequencyHz, motorRpm))
        return failure(TransportError::kInvalidArgument);
    auto& state = *state_;
    detail::OrderedPublisher::FlushOnExit flush(state.publisher);
    std::lock_guard<std::mutex> lock(state.stateMutex);
    if (state.frequency != frequencyHz || state.motorRpm != motorRpm) {
        state.frequency = frequencyHz;
        state.motorRpm = motorRpm;
        state.publishStatus();
    }
    return {};
}

namespace detail {

bool ServantAccess::attached(const Lidar2DSensorServant& servant) noexcept {
    return std::atomic_load(&servant.state_->port) != nullptr;
}

bool ServantAccess::attach(Lidar2DSensorServant& servant, std::shared_ptr<Lidar2DServantPort> port) {
    auto& state = *servant.state_;
    OrderedPublisher::FlushOnExit flush(state.publisher);
    std::lock_guard<std::mutex> lock(state.stateMutex);
    std::shared_ptr<Lidar2DServantPort> none;
    if (!std::atomic_compare_exchange_strong(&state.port, &none, port))
        return false;
    state.scansWritten.store(false, std::memory_order_release);
    state.publisher.enqueue([port, status = state.status()] { (void)port->writeStatus(status, false); });
    return true;
}

void ServantAccess::detach(Lidar2DSensorServant& servant, const Lidar2DServantPort& port) noexcept {
    auto& state = *servant.state_;
    std::lock_guard<std::mutex> lock(state.stateMutex);
    auto current = std::atomic_load(&state.port);
    if (current.get() == &port)
        (void)std::atomic_compare_exchange_strong(&state.port, &current, std::shared_ptr<Lidar2DServantPort>{});
}

} // namespace detail
} // namespace rosa::hardware::direct
