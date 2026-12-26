#include "rosa/hardware/direct/ChassisServant.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <condition_variable>
#include <mutex>
#include <thread>
#include <utility>

#include "rosa/hardware/detail/StatePublisher.h"
#include "rosa/hardware/direct/Common.h"
#include "rosa/hardware/direct/detail/ChassisWire.h"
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

template <class Call>
auto hook(detail::OrderedPublisher& publisher, Call call) {
    detail::OrderedPublisher::Hold hold(publisher);
    return call();
}

bool isZero(const ::rosa::spatial::direct::Twist2& velocity) noexcept {
    return velocity.linearXMeterPerSec == 0.0 && velocity.linearYMeterPerSec == 0.0 &&
           velocity.angularZRadPerSec == 0.0;
}
} // namespace

struct ChassisServant::State {
    State(Description described, ChassisServant& ownerRef)
        : description(std::move(described)),
          owner(ownerRef),
          odometryFrameInline(makeInlineString<kMaxTextLength>(description.descriptor.odometryFrameId)),
          baseFrameInline(makeInlineString<kMaxTextLength>(description.descriptor.baseFrameId)),
          driveMode(description.initialDriveMode) {
        statusView.publish(::rosa::StateSnapshot<ChassisStatus, TransportError>::current(status()));
        watchdogThread = std::thread([this] { watchdogLoop(); });
    }

    ~State() {
        {
            std::lock_guard<std::mutex> lock(watchdogMutex);
            stopping = true;
            watchdogArmed = false;
        }
        watchdogCv.notify_all();
        if (watchdogThread.joinable())
            watchdogThread.join();
    }

    ChassisState computeState() const noexcept {
        if (faultActive)
            return ChassisState::kFaulted;
        if (safetyStopActive)
            return ChassisState::kSafetyStopActive;
        if (driveActive || (driveMode == ChassisDriveMode::kFreeDrive && moving))
            return ChassisState::kActive;
        return ChassisState::kStandby;
    }

    ChassisStatus status() const noexcept {
        ChassisStatus value;
        value.sampledAt = uptimeNow();
        value.state = computeState();
        value.driveMode = driveMode;
        value.moving = moving;
        return value;
    }

    void publishStatus() {
        publisher.enqueue([this, value = status()] {
            statusView.publish(::rosa::StateSnapshot<ChassisStatus, TransportError>::current(value));
            if (auto attached = std::atomic_load(&port))
                (void)attached->writeStatus(value);
        });
    }

    void armWatchdog(std::chrono::nanoseconds timeout) {
        {
            std::lock_guard<std::mutex> lock(watchdogMutex);
            ++watchdogGeneration;
            const auto now = std::chrono::steady_clock::now();
            watchdogDeadline = now + std::min(timeout, std::chrono::steady_clock::time_point::max() - now);
            watchdogArmed = true;
        }
        watchdogCv.notify_all();
    }

    void disarmWatchdog() {
        {
            std::lock_guard<std::mutex> lock(watchdogMutex);
            ++watchdogGeneration;
            watchdogArmed = false;
        }
        watchdogCv.notify_all();
    }

    void watchdogLoop() {
        std::unique_lock<std::mutex> lock(watchdogMutex);
        while (!stopping) {
            if (!watchdogArmed) {
                watchdogCv.wait(lock, [this] { return stopping || watchdogArmed; });
                continue;
            }
            const uint64_t gen = watchdogGeneration;
            const auto deadline = watchdogDeadline;
            if (watchdogCv.wait_until(
                    lock, deadline, [this, gen] { return stopping || !watchdogArmed || watchdogGeneration != gen; })) {
                continue;
            }
            // Expired!
            watchdogArmed = false;
            lock.unlock();
            {
                detail::OrderedPublisher::FlushOnExit flush(publisher);
                std::lock_guard<std::mutex> apply(applyMutex);
                bool stillExpired = false;
                {
                    std::lock_guard<std::mutex> wlock(watchdogMutex);
                    stillExpired = !stopping && !watchdogArmed && watchdogGeneration == gen;
                }
                if (stillExpired) {
                    bool shouldStop = false;
                    {
                        std::lock_guard<std::mutex> slock(stateMutex);
                        if (!faultActive && !safetyStopActive && driveMode == ChassisDriveMode::kPowered &&
                            driveActive) {
                            shouldStop = true;
                        }
                    }
                    if (shouldStop) {
                        (void)hook(publisher, [&] { return owner.applyStopControlled(); });
                        std::lock_guard<std::mutex> slock(stateMutex);
                        driveActive = false;
                        publishStatus();
                    }
                }
            }
            lock.lock();
        }
    }

    const Description description;
    ChassisServant& owner;
    const FrameId odometryFrameInline;
    const FrameId baseFrameInline;
    std::mutex applyMutex;
    std::mutex stateMutex;
    detail::OrderedPublisher publisher;
    ChassisDriveMode driveMode{ChassisDriveMode::kPowered};
    bool moving{false};
    bool safetyStopActive{false};
    bool driveInterrupted{false};
    std::chrono::nanoseconds driveTimeout{};
    bool faultActive{false};
    bool driveActive{false};
    ::rosa::hardware::detail::StatePublisher<ChassisStatus, TransportError> statusView;
    std::shared_ptr<detail::ChassisServantPort> port;

    std::mutex watchdogMutex;
    std::condition_variable watchdogCv;
    bool stopping{false};
    bool watchdogArmed{false};
    uint64_t watchdogGeneration{0};
    std::chrono::steady_clock::time_point watchdogDeadline{};
    std::thread watchdogThread;
};

ChassisServant::ChassisServant(Description description)
    : state_(std::make_unique<State>(std::move(description), *this)) {
}

ChassisServant::~ChassisServant() = default;

const ChassisServant::Description& ChassisServant::description() const noexcept {
    return state_->description;
}

tl::expected<ChassisDescriptor, Chassis::FailureType> ChassisServant::queryDescriptor() const {
    return state_->description.descriptor;
}

tl::optional<std::chrono::nanoseconds> ChassisServant::currentDriveTimeout() const {
    std::lock_guard<std::mutex> lock(state_->stateMutex);
    if (state_->driveInterrupted)
        return tl::nullopt;
    return state_->driveTimeout;
}

ChassisResult ChassisServant::drive(const ::rosa::spatial::direct::Twist2& velocity,
                                    tl::optional<std::chrono::nanoseconds> watchdogTimeout) {
    if (!::rosa::spatial::direct::finite(velocity))
        return reject<ChassisResult>(ChassisError::kInvalidParameters);
    const auto& desc = state_->description.descriptor;
    const std::chrono::nanoseconds effectiveTimeout = watchdogTimeout ? *watchdogTimeout : desc.defaultWatchdogTimeout;
    if (effectiveTimeout <= std::chrono::nanoseconds::zero())
        return reject<ChassisResult>(ChassisError::kInvalidParameters);
    if (desc.kinematics == DriveKinematics::kDifferential && velocity.linearYMeterPerSec != 0.0)
        return reject<ChassisResult>(ChassisError::kNonHolonomicConstraintViolation);
    if (std::abs(velocity.linearXMeterPerSec) > desc.maxLinearXMeterPerSec ||
        std::abs(velocity.linearYMeterPerSec) > desc.maxLinearYMeterPerSec ||
        std::abs(velocity.angularZRadPerSec) > desc.maxAngularZRadPerSec) {
        return reject<ChassisResult>(ChassisError::kParameterOutOfRange);
    }

    auto& state = *state_;
    detail::OrderedPublisher::FlushOnExit flush(state.publisher);
    std::lock_guard<std::mutex> apply(state.applyMutex);
    {
        std::lock_guard<std::mutex> lock(state.stateMutex);
        if (state.faultActive)
            return reject<ChassisResult>(ChassisError::kHardwareFault);
        if (state.safetyStopActive)
            return reject<ChassisResult>(ChassisError::kSafetyStopActive);
        if (state.driveMode != ChassisDriveMode::kPowered)
            return reject<ChassisResult>(ChassisError::kInvalidDriveMode);
        state.driveInterrupted = false;
        state.driveTimeout = effectiveTimeout;
    }
    auto result = hook(state.publisher, [&] { return applyDrive(velocity); });
    if (!result)
        return reject<ChassisResult>(result.error());
    {
        std::lock_guard<std::mutex> lock(state.stateMutex);
        if (state.faultActive)
            return reject<ChassisResult>(ChassisError::kHardwareFault);
        if (state.safetyStopActive || state.driveInterrupted)
            return reject<ChassisResult>(ChassisError::kSafetyStopActive);
        const bool nextActive = !isZero(velocity);
        const bool changed = (state.driveActive != nextActive);
        state.driveActive = nextActive;
        if (nextActive)
            state.armWatchdog(effectiveTimeout);
        else
            state.disarmWatchdog();
        if (changed)
            state.publishStatus();
    }
    return {};
}

ChassisResult ChassisServant::stopControlled() {
    auto& state = *state_;
    detail::OrderedPublisher::FlushOnExit flush(state.publisher);
    std::lock_guard<std::mutex> apply(state.applyMutex);
    {
        std::lock_guard<std::mutex> lock(state.stateMutex);
        // SafetyStopActive takes precedence over drive mode: always succeeds
        // idempotently without changing drive enablement or parking brakes.
        if (state.safetyStopActive) {
            state.disarmWatchdog();
            state.driveActive = false;
            return {};
        }
        if (state.faultActive)
            return reject<ChassisResult>(ChassisError::kHardwareFault);
        if (state.driveMode == ChassisDriveMode::kParked) {
            state.disarmWatchdog();
            state.driveActive = false;
            return {};
        }
        if (state.driveMode == ChassisDriveMode::kFreeDrive)
            return reject<ChassisResult>(ChassisError::kInvalidDriveMode);
    }
    state.disarmWatchdog();
    auto result = hook(state.publisher, [&] { return applyStopControlled(); });
    if (!result)
        return reject<ChassisResult>(result.error());
    {
        std::lock_guard<std::mutex> lock(state.stateMutex);
        if (state.driveActive) {
            state.driveActive = false;
            state.publishStatus();
        }
    }
    return {};
}

ChassisResult ChassisServant::setDriveMode(ChassisDriveMode mode) {
    if (!detail::knownEnumerator(mode))
        return reject<ChassisResult>(ChassisError::kInvalidParameters);
    const auto& caps = state_->description.descriptor.supportedCapabilities;
    if (mode == ChassisDriveMode::kFreeDrive && caps.count(ChassisCapability::kFreeDrive) == 0)
        return reject<ChassisResult>(ChassisError::kUnsupportedCapability);
    if (mode == ChassisDriveMode::kParked && caps.count(ChassisCapability::kParkingBrake) == 0)
        return reject<ChassisResult>(ChassisError::kUnsupportedCapability);

    auto& state = *state_;
    detail::OrderedPublisher::FlushOnExit flush(state.publisher);
    std::lock_guard<std::mutex> apply(state.applyMutex);
    {
        std::lock_guard<std::mutex> lock(state.stateMutex);
        if (state.faultActive)
            return reject<ChassisResult>(ChassisError::kHardwareFault);
        if (state.safetyStopActive)
            return reject<ChassisResult>(ChassisError::kSafetyStopActive);
        if (state.driveMode == mode)
            return {};
        if (state.moving)
            return reject<ChassisResult>(ChassisError::kChassisMoving);
    }
    state.disarmWatchdog();
    auto result = hook(state.publisher, [&] { return applyDriveMode(mode); });
    if (!result)
        return reject<ChassisResult>(result.error());
    {
        std::lock_guard<std::mutex> lock(state.stateMutex);
        state.driveMode = mode;
        state.driveActive = false;
        state.publishStatus();
    }
    return {};
}

ChassisResult ChassisServant::resetOdometry(const tl::optional<::rosa::spatial::direct::Pose2>& newPose) {
    if (newPose && !::rosa::spatial::direct::finite(*newPose))
        return reject<ChassisResult>(ChassisError::kInvalidParameters);
    auto& state = *state_;
    detail::OrderedPublisher::FlushOnExit flush(state.publisher);
    std::lock_guard<std::mutex> apply(state.applyMutex);
    {
        std::lock_guard<std::mutex> lock(state.stateMutex);
        if (state.faultActive)
            return reject<ChassisResult>(ChassisError::kHardwareFault);
        if (state.moving)
            return reject<ChassisResult>(ChassisError::kChassisMoving);
    }
    auto result = hook(state.publisher, [&] { return applyResetOdometry(newPose); });
    if (!result)
        return reject<ChassisResult>(result.error());
    return {};
}

tl::expected<ChassisStatusView, Chassis::FailureType> ChassisServant::observeStatus() const {
    return state_->statusView.view();
}

tl::expected<Reader<Odometry>, Chassis::FailureType> ChassisServant::observeOdometry() const {
    auto port = std::atomic_load(&state_->port);
    if (!port)
        return failure(TransportError::kDisconnected);
    return port->openOdometry();
}

tl::expected<Loan<Odometry>, Chassis::FailureType> ChassisServant::loanOdometry() {
    auto port = std::atomic_load(&state_->port);
    if (!port)
        return failure(TransportError::kDisconnected);
    return port->loanOdometry();
}

tl::expected<void, Chassis::FailureType> ChassisServant::writeOdometry(Loan<Odometry>&& odometry) {
    Loan<Odometry> consumed(std::move(odometry));
    auto port = std::atomic_load(&state_->port);
    if (!port)
        return failure(TransportError::kDisconnected);
    if (!consumed)
        return failure(TransportError::kProtocol);
    if (consumed->frameId.empty())
        consumed->frameId = state_->odometryFrameInline;
    if (consumed->childFrameId.empty())
        consumed->childFrameId = state_->baseFrameInline;
    if (consumed->sampledAt == Uptime{})
        consumed->sampledAt = uptimeNow();
    if (!consumed->valid())
        return failure(TransportError::kProtocol);
    return port->writeOdometry(std::move(consumed));
}

tl::expected<void, Chassis::FailureType> ChassisServant::writeMoving(bool moving) {
    auto& state = *state_;
    detail::OrderedPublisher::FlushOnExit flush(state.publisher);
    std::lock_guard<std::mutex> lock(state.stateMutex);
    if (state.moving == moving)
        return {};
    state.moving = moving;
    state.publishStatus();
    return {};
}

tl::expected<void, Chassis::FailureType> ChassisServant::writeSafetyStop(bool active) {
    auto& state = *state_;
    detail::OrderedPublisher::FlushOnExit flush(state.publisher);
    std::lock_guard<std::mutex> lock(state.stateMutex);
    if (state.safetyStopActive == active)
        return {};
    state.safetyStopActive = active;
    if (active) {
        state.driveInterrupted = true;
        state.driveActive = false;
        state.disarmWatchdog();
    }
    state.publishStatus();
    return {};
}

tl::expected<void, Chassis::FailureType> ChassisServant::writeFault(bool active) {
    auto& state = *state_;
    detail::OrderedPublisher::FlushOnExit flush(state.publisher);
    std::lock_guard<std::mutex> lock(state.stateMutex);
    if (state.faultActive == active)
        return {};
    state.faultActive = active;
    if (active) {
        state.driveActive = false;
        state.disarmWatchdog();
    }
    state.publishStatus();
    return {};
}

tl::expected<void, Chassis::FailureType> ChassisServant::writeDriveMode(ChassisDriveMode mode) {
    if (!detail::knownEnumerator(mode))
        return failure(TransportError::kProtocol);
    auto& state = *state_;
    detail::OrderedPublisher::FlushOnExit flush(state.publisher);
    std::lock_guard<std::mutex> lock(state.stateMutex);
    if (state.driveMode == mode)
        return {};
    state.driveMode = mode;
    if (mode != ChassisDriveMode::kPowered) {
        state.driveActive = false;
        state.disarmWatchdog();
    }
    state.publishStatus();
    return {};
}

namespace detail {

bool ServantAccess::attached(const ChassisServant& servant) noexcept {
    return std::atomic_load(&servant.state_->port) != nullptr;
}

bool ServantAccess::attach(ChassisServant& servant, std::shared_ptr<ChassisServantPort> port) {
    auto& state = *servant.state_;
    OrderedPublisher::FlushOnExit flush(state.publisher);
    std::lock_guard<std::mutex> lock(state.stateMutex);
    std::shared_ptr<ChassisServantPort> none;
    if (!std::atomic_compare_exchange_strong(&state.port, &none, port))
        return false;
    state.publisher.enqueue([port, status = state.status()] { (void)port->writeStatus(status); });
    return true;
}

void ServantAccess::detach(ChassisServant& servant, const ChassisServantPort& port) noexcept {
    auto& state = *servant.state_;
    std::lock_guard<std::mutex> lock(state.stateMutex);
    auto current = std::atomic_load(&state.port);
    if (current.get() == &port)
        (void)std::atomic_compare_exchange_strong(&state.port, &current, std::shared_ptr<ChassisServantPort>{});
}

} // namespace detail
} // namespace rosa::hardware::direct
