#include "rosa/hardware/direct/ImuServant.h"

#include <atomic>
#include <mutex>
#include <utility>

#include "rosa/hardware/detail/StatePublisher.h"
#include "rosa/hardware/direct/Common.h"
#include "rosa/hardware/direct/detail/ImuWire.h"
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

// kProtocol for malformed id; kImuNotFound for unknown id.
tl::optional<ImuService::OpFailureType> checkImuId(std::string_view requested, const std::string& own) {
    if (requested.empty() || requested.size() > kMaxSensorIdLength)
        return ImuService::OpFailureType(TransportError::kProtocol);
    if (requested != own)
        return ImuService::OpFailureType(ImuError::kImuNotFound);
    return tl::nullopt;
}
} // namespace

struct ImuServant::State {
    explicit State(Description described)
        : description(std::move(described)),
          imuIdInline(makeInlineString<kMaxSensorIdLength>(description.descriptor.imuId)),
          frameIdInline(makeInlineString<kMaxTextLength>(description.descriptor.frameId)) {
        statusView.publish(::rosa::StateSnapshot<ImuStatus, TransportError>::current(status()));
    }

    ImuStatus status() const {
        ImuStatus value;
        value.imuId = description.descriptor.imuId;
        value.sampledAt = uptimeNow();
        value.state = state;
        return value;
    }
    void publishStatus() {
        publisher.enqueue([this, value = status()] {
            statusView.publish(::rosa::StateSnapshot<ImuStatus, TransportError>::current(value));
            if (auto attached = std::atomic_load(&port))
                (void)attached->writeStatus(value);
        });
    }
    void setState(ImuState next) {
        if (state == next)
            return;
        state = next;
        publishStatus();
    }

    const Description description;
    const SensorId imuIdInline;
    const FrameId frameIdInline;
    std::mutex stateMutex;
    detail::OrderedPublisher publisher;
    ImuState state{ImuState::kHealthy};
    std::atomic<uint64_t> nextSequence{1};
    ::rosa::hardware::detail::StatePublisher<ImuStatus, TransportError> statusView;
    std::shared_ptr<detail::ImuServantPort> port;
};

ImuServant::ImuServant(Description description) : state_(std::make_unique<State>(std::move(description))) {
}

ImuServant::~ImuServant() = default;

const std::string& ImuServant::imuId() const noexcept {
    return state_->description.descriptor.imuId;
}

const ImuServant::Description& ImuServant::description() const noexcept {
    return state_->description;
}

tl::expected<std::vector<ImuDescriptor>, ImuService::FailureType> ImuServant::listDescriptors() const {
    return std::vector<ImuDescriptor>{state_->description.descriptor};
}

tl::expected<tl::optional<ImuDescriptor>, ImuService::FailureType> ImuServant::queryDescriptor(
    std::string_view imuId) const {
    if (imuId.empty() || imuId.size() > kMaxSensorIdLength)
        return failure(TransportError::kProtocol);
    if (imuId != this->imuId())
        return tl::optional<ImuDescriptor>{};
    return tl::optional<ImuDescriptor>(state_->description.descriptor);
}

tl::expected<Reader<ImuMeasurement>, ImuService::OpFailureType> ImuServant::observeMeasurements(
    std::string_view imuId) const {
    if (auto problem = checkImuId(imuId, this->imuId()))
        return tl::make_unexpected(*problem);
    auto port = std::atomic_load(&state_->port);
    if (!port)
        return reject<tl::expected<Reader<ImuMeasurement>, OpFailureType>>(TransportError::kDisconnected);
    auto reader = port->openMeasurements();
    if (!reader) {
        auto reason = reader.error().getIf<TransportError>();
        return tl::make_unexpected(OpFailureType(reason ? *reason : TransportError::kUnknown, reader.error().code(),
                                                 reader.error().message()));
    }
    return std::move(*reader);
}

tl::expected<ImuStatusView, ImuService::OpFailureType> ImuServant::observeStatus(std::string_view imuId) const {
    if (auto problem = checkImuId(imuId, this->imuId()))
        return tl::make_unexpected(*problem);
    return state_->statusView.view();
}

tl::expected<Loan<ImuMeasurement>, ImuService::FailureType> ImuServant::loanMeasurement() {
    auto port = std::atomic_load(&state_->port);
    if (!port)
        return failure(TransportError::kDisconnected);
    return port->loanMeasurement();
}

tl::expected<void, ImuService::FailureType> ImuServant::writeMeasurement(Loan<ImuMeasurement>&& measurement) {
    Loan<ImuMeasurement> consumed(std::move(measurement));
    auto port = std::atomic_load(&state_->port);
    if (!port)
        return failure(TransportError::kDisconnected);
    if (!consumed)
        return failure(TransportError::kProtocol);
    consumed->imuId = state_->imuIdInline;
    if (consumed->frameId.empty())
        consumed->frameId = state_->frameIdInline;
    if (consumed->sequence == 0)
        consumed->sequence = state_->nextSequence.fetch_add(1, std::memory_order_relaxed);
    if (consumed->sampledAt == Uptime{})
        consumed->sampledAt = uptimeNow();
    if (!detail::supportedBy(*consumed, state_->description.descriptor))
        return failure(TransportError::kProtocol);
    return port->writeMeasurement(std::move(consumed));
}

tl::expected<void, ImuService::FailureType> ImuServant::writeFault() {
    auto& state = *state_;
    detail::OrderedPublisher::FlushOnExit flush(state.publisher);
    std::lock_guard<std::mutex> lock(state.stateMutex);
    state.setState(ImuState::kFaulted);
    return {};
}

tl::expected<void, ImuService::FailureType> ImuServant::writeCalibrating() {
    auto& state = *state_;
    detail::OrderedPublisher::FlushOnExit flush(state.publisher);
    std::lock_guard<std::mutex> lock(state.stateMutex);
    state.setState(ImuState::kCalibrating);
    return {};
}

tl::expected<void, ImuService::FailureType> ImuServant::writeRecovered() {
    auto& state = *state_;
    detail::OrderedPublisher::FlushOnExit flush(state.publisher);
    std::lock_guard<std::mutex> lock(state.stateMutex);
    state.setState(ImuState::kHealthy);
    return {};
}

namespace detail {

bool ServantAccess::attached(const ImuServant& servant) noexcept {
    return std::atomic_load(&servant.state_->port) != nullptr;
}

bool ServantAccess::attach(ImuServant& servant, std::shared_ptr<ImuServantPort> port) {
    auto& state = *servant.state_;
    OrderedPublisher::FlushOnExit flush(state.publisher);
    std::lock_guard<std::mutex> lock(state.stateMutex);
    std::shared_ptr<ImuServantPort> none;
    if (!std::atomic_compare_exchange_strong(&state.port, &none, port))
        return false;
    state.publisher.enqueue([port, status = state.status()] { (void)port->writeStatus(status); });
    return true;
}

void ServantAccess::detach(ImuServant& servant, const ImuServantPort& port) noexcept {
    auto& state = *servant.state_;
    std::lock_guard<std::mutex> lock(state.stateMutex);
    auto current = std::atomic_load(&state.port);
    if (current.get() == &port)
        (void)std::atomic_compare_exchange_strong(&state.port, &current, std::shared_ptr<ImuServantPort>{});
}

} // namespace detail
} // namespace rosa::hardware::direct
