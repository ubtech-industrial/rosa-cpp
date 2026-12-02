#include "rosa/hardware/direct/ImuServant.h"

#include <atomic>
#include <mutex>
#include <utility>

#include "rosa/detail/RemoteStateSource.h"
#include "rosa/hardware/direct/detail/ImuWire.h"
#include "rosa/hardware/direct/detail/LatestSample.h"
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
    return tl::make_unexpected(TransportFailure(error));
}
template <class Result, class Reason>
tl::unexpected<typename Result::error_type> reject(Reason reason) {
    return tl::make_unexpected(typename Result::error_type(reason));
}

// kInvalidArgument for an id no unit can have, kNotFound for another unit.
tl::optional<TransportError> sensorProblem(std::string_view requested, const std::string& own) noexcept {
    if (requested.empty() || requested.size() > kMaxSensorIdLength)
        return TransportError::kInvalidArgument;
    if (requested != own)
        return TransportError::kNotFound;
    return tl::nullopt;
}

WallTimestamp wallClock() noexcept {
    return std::chrono::time_point_cast<WallTimestamp::duration>(std::chrono::system_clock::now());
}
} // namespace

struct ImuSensorServant::State {
    explicit State(Description described) : description(std::move(described)) {
        // RemoteStateSource drops publishes while no observer is attached, and the status is
        // only published on construction and transitions; without a resident subscriber a late
        // consumer would never read the current value.
        statusKeepAlive = statusView.view().observe([](const auto&) {}, [] {});
        statusView.publish(::rosa::StateSnapshot<ImuSensorStatus, Issue>::current(status()), statusView.session());
    }

    // The callers below hold stateMutex.
    ImuSensorStatus status() const {
        ImuSensorStatus value;
        value.sensorId = description.info.sensorId;
        value.timestamp = wallClock();
        value.state = state;
        return value;
    }
    void publishStatus() {
        publisher.enqueue([this, value = status(), written = measurementsWritten.load()] {
            statusView.publish(::rosa::StateSnapshot<ImuSensorStatus, Issue>::current(value), statusView.session());
            if (auto attached = std::atomic_load(&port))
                (void)attached->writeStatus(value, written);
        });
    }
    void setState(ImuSensorState next) {
        if (state == next)
            return;
        state = next;
        publishStatus();
    }

    const Description description;
    // Guards the state below and orders its publication; never held across
    // the hook or while publishing. A calibration is excluded by the state.
    std::mutex stateMutex;
    detail::OrderedPublisher publisher;
    ImuSensorState state{ImuSensorState::kHealthy};
    // A fault reported while calibrating outlasts the calibration.
    bool faultedWhileCalibrating{false};
    // Whether the attached port's stream holds a measurement, read without the lock.
    std::atomic<bool> measurementsWritten{false};
    ::rosa::detail::RemoteStateSource<ImuSensorStatus, Issue> statusView;
    ::rosa::Subscription statusKeepAlive;
    std::shared_ptr<detail::ImuServantPort> port;
};

ImuSensorServant::ImuSensorServant(Description description) : state_(std::make_unique<State>(std::move(description))) {
}

ImuSensorServant::~ImuSensorServant() = default;

const std::string& ImuSensorServant::sensorId() const noexcept {
    return state_->description.info.sensorId;
}

const ImuSensorServant::Description& ImuSensorServant::description() const noexcept {
    return state_->description;
}

tl::expected<std::vector<ImuDeviceInfo>, ImuSensorService::FailureType> ImuSensorServant::listSensors() {
    return std::vector<ImuDeviceInfo>{state_->description.info};
}

tl::expected<std::vector<std::string>, ImuSensorService::FailureType> ImuSensorServant::listSensorIds() {
    return std::vector<std::string>{sensorId()};
}

tl::expected<tl::optional<ImuDeviceInfo>, ImuSensorService::FailureType> ImuSensorServant::getDeviceInfo(
    std::string_view sensorId) {
    if (auto problem = sensorProblem(sensorId, this->sensorId())) {
        if (*problem == TransportError::kNotFound)
            return tl::optional<ImuDeviceInfo>{};
        return failure(*problem);
    }
    return tl::optional<ImuDeviceInfo>(state_->description.info);
}

tl::expected<Reader<ImuMeasurement>, ImuSensorService::FailureType> ImuSensorServant::subscribeMeasurements(
    std::string_view sensorId) {
    if (auto problem = sensorProblem(sensorId, this->sensorId()))
        return failure(*problem);
    auto port = std::atomic_load(&state_->port);
    if (!port)
        return failure(TransportError::kUnavailable);
    return port->openMeasurements();
}

tl::expected<Lease<ImuMeasurement>, ImuSensorService::FailureType> ImuSensorServant::getLatestMeasurement(
    std::string_view sensorId) {
    if (auto problem = sensorProblem(sensorId, this->sensorId()))
        return failure(*problem);
    auto port = std::atomic_load(&state_->port);
    if (!port)
        return failure(TransportError::kUnavailable);
    if (!state_->measurementsWritten.load(std::memory_order_acquire))
        return Lease<ImuMeasurement>{};
    return detail::readLatest<ImuMeasurement>(port->openMeasurements(), detail::kLatestSampleTimeout);
}

tl::expected<ImuSensorStatusView, ImuSensorService::FailureType> ImuSensorServant::observeStatus(
    std::string_view sensorId) {
    if (auto problem = sensorProblem(sensorId, this->sensorId()))
        return failure(*problem);
    return state_->statusView.view();
}

CalibrateResult ImuSensorServant::calibrateZeroBias(std::string_view sensorId, std::chrono::nanoseconds duration) {
    if (auto problem = sensorProblem(sensorId, this->sensorId()))
        return reject<CalibrateResult>(*problem);
    auto begun = detail::ServantAccess::beginCalibration(*this, duration);
    if (!begun)
        return begun;
    return detail::ServantAccess::runCalibration(*this, duration);
}

tl::expected<Loan<ImuMeasurement>, ImuSensorService::FailureType> ImuSensorServant::loanMeasurement() {
    auto port = std::atomic_load(&state_->port);
    if (!port)
        return failure(TransportError::kUnavailable);
    return port->loanMeasurement();
}

tl::expected<void, ImuSensorService::FailureType> ImuSensorServant::writeMeasurement(
    Loan<ImuMeasurement>&& measurement) {
    // Consumed on every outcome.
    Loan<ImuMeasurement> consumed(std::move(measurement));
    auto& state = *state_;
    auto port = std::atomic_load(&state.port);
    if (!port)
        return failure(TransportError::kUnavailable);
    auto written = port->writeMeasurement(std::move(consumed));
    if (!written || state.measurementsWritten.load(std::memory_order_acquire))
        return written;
    detail::OrderedPublisher::FlushOnExit flush(state.publisher);
    std::lock_guard<std::mutex> lock(state.stateMutex);
    // Only the attached port's stream holds it.
    if (std::atomic_load(&state.port) == port && !state.measurementsWritten.exchange(true, std::memory_order_acq_rel))
        state.publishStatus();
    return written;
}

tl::expected<void, ImuSensorService::FailureType> ImuSensorServant::writeFault() {
    auto& state = *state_;
    detail::OrderedPublisher::FlushOnExit flush(state.publisher);
    std::lock_guard<std::mutex> lock(state.stateMutex);
    if (state.state == ImuSensorState::kCalibrating)
        state.faultedWhileCalibrating = true;
    state.setState(ImuSensorState::kFaulted);
    return {};
}

tl::expected<void, ImuSensorService::FailureType> ImuSensorServant::writeRecovered() {
    auto& state = *state_;
    detail::OrderedPublisher::FlushOnExit flush(state.publisher);
    std::lock_guard<std::mutex> lock(state.stateMutex);
    if (state.state == ImuSensorState::kFaulted)
        state.setState(ImuSensorState::kHealthy);
    return {};
}

namespace detail {

bool ServantAccess::attached(const ImuSensorServant& servant) noexcept {
    return std::atomic_load(&servant.state_->port) != nullptr;
}

bool ServantAccess::attach(ImuSensorServant& servant, std::shared_ptr<ImuServantPort> port) {
    auto& state = *servant.state_;
    OrderedPublisher::FlushOnExit flush(state.publisher);
    std::lock_guard<std::mutex> lock(state.stateMutex);
    std::shared_ptr<ImuServantPort> none;
    if (!std::atomic_compare_exchange_strong(&state.port, &none, port))
        return false;
    state.measurementsWritten.store(false, std::memory_order_release);
    state.publisher.enqueue([port, status = state.status()] { (void)port->writeStatus(status, false); });
    return true;
}

void ServantAccess::detach(ImuSensorServant& servant, const ImuServantPort& port) noexcept {
    auto& state = *servant.state_;
    std::lock_guard<std::mutex> lock(state.stateMutex);
    auto current = std::atomic_load(&state.port);
    if (current.get() == &port)
        (void)std::atomic_compare_exchange_strong(&state.port, &current, std::shared_ptr<ImuServantPort>{});
}

CalibrateResult ServantAccess::beginCalibration(ImuSensorServant& servant, std::chrono::nanoseconds duration) {
    using CalibrateFailure = Failure<ImuCalibrationError, TransportError>;
    if (duration.count() <= 0 || duration > kMaxCalibrationDuration)
        return tl::make_unexpected(CalibrateFailure(TransportError::kInvalidArgument));
    auto& state = *servant.state_;
    OrderedPublisher::FlushOnExit flush(state.publisher);
    std::lock_guard<std::mutex> lock(state.stateMutex);
    if (state.state == ImuSensorState::kFaulted)
        return tl::make_unexpected(CalibrateFailure(ImuCalibrationError::kHardwareFault));
    if (state.state == ImuSensorState::kCalibrating)
        return tl::make_unexpected(CalibrateFailure(ImuCalibrationError::kDeviceBusy));
    state.faultedWhileCalibrating = false;
    state.setState(ImuSensorState::kCalibrating);
    return {};
}

CalibrateResult ServantAccess::runCalibration(ImuSensorServant& servant, std::chrono::nanoseconds duration) {
    using CalibrateFailure = Failure<ImuCalibrationError, TransportError>;
    auto& state = *servant.state_;
    OrderedPublisher::FlushOnExit flush(state.publisher);
    tl::expected<void, ImuCalibrationError> result;
    {
        OrderedPublisher::Hold hold(state.publisher);
        try {
            result = servant.applyCalibrateZeroBias(duration);
        } catch (...) {
            std::lock_guard<std::mutex> lock(state.stateMutex);
            if (!state.faultedWhileCalibrating)
                state.setState(ImuSensorState::kHealthy);
            throw;
        }
    }
    std::lock_guard<std::mutex> lock(state.stateMutex);
    const bool faulted = state.faultedWhileCalibrating;
    if (!faulted)
        state.setState(ImuSensorState::kHealthy);
    if (!result)
        return tl::make_unexpected(CalibrateFailure(result.error()));
    // writeFault from inside the hook wins over its success.
    if (faulted)
        return tl::make_unexpected(CalibrateFailure(ImuCalibrationError::kHardwareFault));
    return {};
}

} // namespace detail
} // namespace rosa::hardware::direct
