#include "rosa/hardware/direct/Lidar2dServant.h"

#include <atomic>
#include <cmath>
#include <mutex>
#include <utility>

#include "rosa/hardware/detail/StatePublisher.h"
#include "rosa/hardware/direct/Common.h"
#include "rosa/hardware/direct/detail/Lidar2dWire.h"
#include "rosa/hardware/direct/detail/OrderedPublisher.h"
#include "rosa/hardware/direct/detail/ServantPort.h"

namespace rosa::hardware::direct {
namespace {
using ::rosa::hardware::direct::Loan;
using ::rosa::hardware::direct::Reader;
using TransportError = ::rosa::remote::TransportError;
using TransportFailure = ::rosa::ErrorInfo<TransportError>;

tl::unexpected<TransportFailure> failure(TransportError error) {
    return tl::make_unexpected(TransportFailure(error));
}

template <class Result, class Reason>
tl::unexpected<typename Result::error_type> reject(Reason reason) {
    return tl::make_unexpected(typename Result::error_type(reason));
}

tl::optional<Lidar2DService::OpFailureType> checkLidarId(std::string_view requested, const std::string& own) {
    if (requested.empty() || requested.size() > kMaxSensorIdLength)
        return Lidar2DService::OpFailureType(TransportError::kProtocol);
    if (requested != own)
        return Lidar2DService::OpFailureType(Lidar2DError::kLidar2DNotFound);
    return tl::nullopt;
}

template <class Call>
auto hook(detail::OrderedPublisher& publisher, Call call) {
    detail::OrderedPublisher::Hold hold(publisher);
    return call();
}
} // namespace

struct Lidar2DServant::State {
    explicit State(Description described)
        : description(std::move(described)),
          lidarIdInline(makeInlineString<kMaxSensorIdLength>(description.descriptor.lidarId)),
          frameIdInline(makeInlineString<kMaxTextLength>(description.descriptor.frameId)) {
        statusView.publish(::rosa::StateSnapshot<Lidar2DStatus, TransportError>::current(status()));
    }

    Lidar2DStatus status() const {
        Lidar2DStatus value;
        value.lidarId = description.descriptor.lidarId;
        value.sampledAt = uptimeNow();
        value.state = state;
        value.currentFrequencyHz = (state == Lidar2DState::kScanning) ? currentFrequencyHz : tl::nullopt;
        return value;
    }
    void publishStatus() {
        publisher.enqueue([this, value = status()] {
            statusView.publish(::rosa::StateSnapshot<Lidar2DStatus, TransportError>::current(value));
            if (auto attached = std::atomic_load(&port))
                (void)attached->writeStatus(value);
        });
    }

    const Description description;
    const SensorId lidarIdInline;
    const FrameId frameIdInline;
    std::mutex applyMutex;
    std::mutex stateMutex;
    detail::OrderedPublisher publisher;
    Lidar2DState state{Lidar2DState::kStandby};
    std::atomic<bool> faulted{false};
    tl::optional<double> currentFrequencyHz{};
    std::atomic<uint64_t> nextSequence{1};
    ::rosa::hardware::detail::StatePublisher<Lidar2DStatus, TransportError> statusView;
    std::shared_ptr<detail::Lidar2DServantPort> port;
};

Lidar2DServant::Lidar2DServant(Description description) : state_(std::make_unique<State>(std::move(description))) {
}

Lidar2DServant::~Lidar2DServant() = default;

const std::string& Lidar2DServant::lidarId() const noexcept {
    return state_->description.descriptor.lidarId;
}

const Lidar2DServant::Description& Lidar2DServant::description() const noexcept {
    return state_->description;
}

tl::expected<std::vector<Lidar2DDescriptor>, Lidar2DService::FailureType> Lidar2DServant::listDescriptors() const {
    return std::vector<Lidar2DDescriptor>{state_->description.descriptor};
}

tl::expected<tl::optional<Lidar2DDescriptor>, Lidar2DService::FailureType> Lidar2DServant::queryDescriptor(
    std::string_view lidarId) const {
    if (lidarId.empty() || lidarId.size() > kMaxSensorIdLength)
        return failure(TransportError::kProtocol);
    if (lidarId != this->lidarId())
        return tl::optional<Lidar2DDescriptor>{};
    return tl::optional<Lidar2DDescriptor>(state_->description.descriptor);
}

tl::expected<Reader<LaserScan>, Lidar2DService::OpFailureType> Lidar2DServant::observeScans(
    std::string_view lidarId) const {
    if (auto problem = checkLidarId(lidarId, this->lidarId()))
        return tl::make_unexpected(*problem);
    auto port = std::atomic_load(&state_->port);
    if (!port)
        return reject<tl::expected<Reader<LaserScan>, OpFailureType>>(TransportError::kDisconnected);
    auto reader = port->openScans();
    if (!reader) {
        auto reason = reader.error().getIf<TransportError>();
        return tl::make_unexpected(OpFailureType(reason ? *reason : TransportError::kUnknown, reader.error().code(),
                                                 reader.error().message()));
    }
    return std::move(*reader);
}

tl::expected<Lidar2DStatusView, Lidar2DService::OpFailureType> Lidar2DServant::observeStatus(
    std::string_view lidarId) const {
    if (auto problem = checkLidarId(lidarId, this->lidarId()))
        return tl::make_unexpected(*problem);
    return state_->statusView.view();
}

Lidar2DResult Lidar2DServant::setScanFrequency(std::string_view lidarId, double frequencyHz) {
    if (auto problem = checkLidarId(lidarId, this->lidarId()))
        return tl::make_unexpected(*problem);
    const auto& desc = state_->description.descriptor;
    if (desc.supportedCapabilities.count(Lidar2DCapability::kFrequencyConfig) == 0)
        return reject<Lidar2DResult>(Lidar2DError::kUnsupportedCapability);
    if (!std::isfinite(frequencyHz))
        return reject<Lidar2DResult>(Lidar2DError::kInvalidParameters);
    if (frequencyHz < desc.minFrequencyHz || frequencyHz > desc.maxFrequencyHz)
        return reject<Lidar2DResult>(Lidar2DError::kParameterOutOfRange);

    auto& state = *state_;
    detail::OrderedPublisher::FlushOnExit flush(state.publisher);
    std::lock_guard<std::mutex> apply(state.applyMutex);
    {
        std::lock_guard<std::mutex> lock(state.stateMutex);
        if (state.state == Lidar2DState::kFaulted)
            return reject<Lidar2DResult>(Lidar2DError::kHardwareFault);
    }
    auto result = hook(state.publisher, [&] { return applyScanFrequency(frequencyHz); });
    if (!result)
        return reject<Lidar2DResult>(result.error());
    return {};
}

tl::expected<Loan<LaserScan>, Lidar2DService::FailureType> Lidar2DServant::loanScan(uint32_t beams) {
    if (beams == 0 || beams > state_->description.maxBeams)
        return failure(TransportError::kProtocol);
    if (state_->faulted.load(std::memory_order_acquire))
        return failure(TransportError::kProtocol);
    auto port = std::atomic_load(&state_->port);
    if (!port)
        return failure(TransportError::kDisconnected);
    return port->loanScan(beams);
}

tl::expected<void, Lidar2DService::FailureType> Lidar2DServant::writeScan(Loan<LaserScan>&& scan) {
    Loan<LaserScan> consumed(std::move(scan));
    auto port = std::atomic_load(&state_->port);
    if (!port)
        return failure(TransportError::kDisconnected);
    if (!port->issued(consumed))
        return failure(TransportError::kProtocol);
    if (state_->faulted.load(std::memory_order_acquire))
        return failure(TransportError::kProtocol);
    consumed->lidarId = state_->lidarIdInline;
    if (consumed->frameId.empty())
        consumed->frameId = state_->frameIdInline;
    if (consumed->sequence == 0)
        consumed->sequence = state_->nextSequence.fetch_add(1, std::memory_order_relaxed);
    if (consumed->sampledAt == Uptime{})
        consumed->sampledAt = uptimeNow();
    if (!consumed->valid())
        return failure(TransportError::kProtocol);
    auto written = port->writeScan(std::move(consumed));
    if (written) {
        auto& state = *state_;
        detail::OrderedPublisher::FlushOnExit flush(state.publisher);
        std::lock_guard<std::mutex> lock(state.stateMutex);
        if (state.state == Lidar2DState::kStandby) {
            state.state = Lidar2DState::kScanning;
            state.publishStatus();
        }
    }
    return written;
}

tl::expected<void, Lidar2DService::FailureType> Lidar2DServant::writeState(Lidar2DState nextState,
                                                                           tl::optional<double> currentFrequencyHz) {
    if (!detail::knownEnumerator(nextState))
        return failure(TransportError::kProtocol);
    if (currentFrequencyHz && (!std::isfinite(*currentFrequencyHz) || *currentFrequencyHz < 0.0))
        return failure(TransportError::kProtocol);
    auto& state = *state_;
    detail::OrderedPublisher::FlushOnExit flush(state.publisher);
    std::lock_guard<std::mutex> lock(state.stateMutex);
    state.state = nextState;
    state.faulted.store(nextState == Lidar2DState::kFaulted, std::memory_order_release);
    state.currentFrequencyHz = (nextState == Lidar2DState::kScanning) ? currentFrequencyHz : tl::nullopt;
    state.publishStatus();
    return {};
}

tl::expected<void, Lidar2DService::FailureType> Lidar2DServant::writeFault() {
    return writeState(Lidar2DState::kFaulted, tl::nullopt);
}

tl::expected<void, Lidar2DService::FailureType> Lidar2DServant::writeScanning(tl::optional<double> currentFrequencyHz) {
    return writeState(Lidar2DState::kScanning, currentFrequencyHz);
}

tl::expected<void, Lidar2DService::FailureType> Lidar2DServant::writeStandby() {
    return writeState(Lidar2DState::kStandby, tl::nullopt);
}

namespace detail {

bool ServantAccess::attached(const Lidar2DServant& servant) noexcept {
    return std::atomic_load(&servant.state_->port) != nullptr;
}

bool ServantAccess::attach(Lidar2DServant& servant, std::shared_ptr<Lidar2DServantPort> port) {
    auto& state = *servant.state_;
    OrderedPublisher::FlushOnExit flush(state.publisher);
    std::lock_guard<std::mutex> lock(state.stateMutex);
    std::shared_ptr<Lidar2DServantPort> none;
    if (!std::atomic_compare_exchange_strong(&state.port, &none, port))
        return false;
    state.publisher.enqueue([port, status = state.status()] { (void)port->writeStatus(status); });
    return true;
}

void ServantAccess::detach(Lidar2DServant& servant, const Lidar2DServantPort& port) noexcept {
    auto& state = *servant.state_;
    std::lock_guard<std::mutex> lock(state.stateMutex);
    auto current = std::atomic_load(&state.port);
    if (current.get() == &port)
        (void)std::atomic_compare_exchange_strong(&state.port, &current, std::shared_ptr<Lidar2DServantPort>{});
}

} // namespace detail
} // namespace rosa::hardware::direct
