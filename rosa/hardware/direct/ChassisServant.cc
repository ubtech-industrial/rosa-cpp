#include "rosa/hardware/direct/ChassisServant.h"

#include <atomic>
#include <cmath>
#include <condition_variable>
#include <mutex>
#include <system_error>
#include <thread>
#include <utility>

#include "rosa/detail/RemoteStateSource.h"
#include "rosa/hardware/direct/detail/ChassisWire.h"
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

// Runs an apply hook; the publications it causes wait for the end of the call.
template <class Call>
auto hook(detail::OrderedPublisher& publisher, Call call) {
    detail::OrderedPublisher::Hold hold(publisher);
    return call();
}

WallTimestamp wallClock() noexcept {
    return std::chrono::time_point_cast<WallTimestamp::duration>(std::chrono::system_clock::now());
}

bool withinLimit(double value, double limit) noexcept {
    return std::isfinite(value) && std::fabs(value) <= limit;
}

// Shared by the servant and its thread, which may outlive it by the end of
// one expiry when it ends up releasing the servant itself.
struct Watchdog {
    std::mutex mutex;
    std::condition_variable changed;
    // Bumped whenever the deadline is set or cleared, so an expiry knows it is still the latest.
    uint64_t generation{0};
    tl::optional<std::chrono::steady_clock::time_point> deadline;
    bool stopping{false};
};
} // namespace

struct ChassisServant::State {
    explicit State(Description described) : description(std::move(described)), mode(description.initialMode) {
        statusView.onSessionSubscribers([this](size_t count, uint64_t token) {
            if (count == 0)
                return;
            detail::OrderedPublisher::FlushOnExit flush(publisher);
            std::lock_guard<std::mutex> lock(stateMutex);
            publisher.enqueue([this, value = status(), token] {
                statusView.publish(::rosa::StateSnapshot<ChassisStatus, Issue>::current(value), token);
            });
        });
    }
    ~State() {
        {
            std::lock_guard<std::mutex> lock(watchdog->mutex);
            watchdog->stopping = true;
        }
        watchdog->changed.notify_all();
        if (watchdogThread.joinable()) {
            // The thread released the servant's last reference itself and
            // exits on its own once this returns.
            if (watchdogThread.get_id() == std::this_thread::get_id())
                watchdogThread.detach();
            else
                watchdogThread.join();
        }
    }

    // The callers below hold stateMutex.
    ChassisStatus status() const {
        ChassisStatus value;
        value.timestamp = wallClock();
        value.mode = mode;
        value.moving = moving;
        value.estop = mode == ChassisMode::kEStopped;
        value.fault = fault;
        return value;
    }
    // Queue the current value for local views, then remote readers when a
    // host is attached; flushed once the caller holds no lock.
    void publishStatus() {
        publisher.enqueue([this, value = status(), written = odometryWritten.load()] {
            statusView.publish(::rosa::StateSnapshot<ChassisStatus, Issue>::current(value), statusView.session());
            if (auto attached = std::atomic_load(&port))
                (void)attached->writeStatus(value, written);
        });
    }
    void setMode(ChassisMode next) {
        if (mode == next)
            return;
        mode = next;
        publishStatus();
    }
    // Returns the generation that identifies this arming.
    uint64_t arm(std::chrono::nanoseconds timeout) {
        std::lock_guard<std::mutex> lock(watchdog->mutex);
        watchdog->deadline = std::chrono::steady_clock::now() + timeout;
        const uint64_t generation = ++watchdog->generation;
        watchdog->changed.notify_all();
        return generation;
    }
    void disarm() {
        std::lock_guard<std::mutex> lock(watchdog->mutex);
        if (!watchdog->deadline)
            return;
        watchdog->deadline.reset();
        ++watchdog->generation;
        watchdog->changed.notify_all();
    }
    // Whether the arming of generation expired and nothing re-armed or cleared it since.
    bool expired(uint64_t generation) {
        std::lock_guard<std::mutex> lock(watchdog->mutex);
        return watchdog->generation == generation;
    }

    const Description description;
    // Serializes the calls that reach the apply hooks.
    std::mutex applyMutex;
    // Guards the state below and orders its publication; never held across a
    // hook or while publishing.
    std::mutex stateMutex;
    detail::OrderedPublisher publisher;
    ChassisMode mode;
    bool moving{false};
    bool fault{false};
    // Whether the attached port's stream holds an estimate, read without the lock.
    std::atomic<bool> odometryWritten{false};
    ::rosa::detail::RemoteStateSource<ChassisStatus, Issue> statusView;
    std::shared_ptr<detail::ChassisServantPort> port;
    std::shared_ptr<Watchdog> watchdog{std::make_shared<Watchdog>()};
    // Started by the first drive; guarded by applyMutex.
    std::thread watchdogThread;
};

ChassisServant::ChassisServant(Description description) : state_(std::make_unique<State>(std::move(description))) {
}

ChassisServant::~ChassisServant() = default;

const ChassisServant::Description& ChassisServant::description() const noexcept {
    return state_->description;
}

tl::expected<ChassisDeviceInfo, Chassis::FailureType> ChassisServant::getDeviceInfo() {
    return state_->description.info;
}

DriveResult ChassisServant::drive(const ChassisVelocity& velocity,
                                  tl::optional<std::chrono::nanoseconds> watchdogTimeout) {
    auto& state = *state_;
    std::weak_ptr<ChassisServant> self = weak_from_this();
    if (self.expired())
        return reject<DriveResult>(TransportError::kFailedPrecondition);
    detail::OrderedPublisher::FlushOnExit flush(state.publisher);
    std::lock_guard<std::mutex> apply(state.applyMutex);
    {
        std::lock_guard<std::mutex> lock(state.stateMutex);
        if (state.mode == ChassisMode::kEStopped)
            return reject<DriveResult>(DriveError::kEStopped);
        if (state.fault)
            return reject<DriveResult>(DriveError::kFaulted);
    }
    const auto& info = state.description.info;
    if (!holonomic(info.kinematicType) && velocity.linearY != 0)
        return reject<DriveResult>(DriveError::kNonHolonomicConstraintViolation);
    if (!withinLimit(velocity.linearX, info.maxLinearSpeedX) || !withinLimit(velocity.linearY, info.maxLinearSpeedY) ||
        !withinLimit(velocity.angularZ, info.maxAngularSpeedZ))
        return reject<DriveResult>(DriveError::kVelocityOutOfLimit);
    // Last, as documented: the device's state and limits come before the argument.
    if (watchdogTimeout && watchdogTimeout->count() <= 0)
        return reject<DriveResult>(TransportError::kInvalidArgument);
    const auto timeout = watchdogTimeout.value_or(state.description.defaultWatchdogTimeout);
    if (!state.watchdogThread.joinable()) {
        try {
            state.watchdogThread = std::thread([watchdog = state.watchdog, self] {
                std::unique_lock<std::mutex> lock(watchdog->mutex);
                while (!watchdog->stopping) {
                    if (!watchdog->deadline) {
                        watchdog->changed.wait(lock);
                        continue;
                    }
                    const auto deadline = *watchdog->deadline;
                    const uint64_t generation = watchdog->generation;
                    if (watchdog->changed.wait_until(
                            lock, deadline, [&] { return watchdog->stopping || watchdog->generation != generation; }))
                        continue;
                    lock.unlock();
                    if (auto servant = self.lock())
                        servant->expire(generation);
                    lock.lock();
                }
            });
        } catch (const std::system_error&) {
            return reject<DriveResult>(TransportError::kResourceExhausted);
        }
    }
    auto result = hook(state.publisher, [&] { return applyDrive(velocity, timeout); });
    if (!result)
        return reject<DriveResult>(result.error());
    std::lock_guard<std::mutex> lock(state.stateMutex);
    // A fault or emergency stop reported from inside the hook wins over its success.
    if (state.mode == ChassisMode::kEStopped)
        return reject<DriveResult>(DriveError::kEStopped);
    if (state.fault)
        return reject<DriveResult>(DriveError::kFaulted);
    state.arm(timeout);
    state.setMode(ChassisMode::kAutonomous);
    return {};
}

void ChassisServant::expire(uint64_t generation) {
    auto& state = *state_;
    detail::OrderedPublisher::FlushOnExit flush(state.publisher);
    std::lock_guard<std::mutex> apply(state.applyMutex);
    {
        std::lock_guard<std::mutex> lock(state.stateMutex);
        // A drive, stop or mode change since then settled it.
        if (!state.expired(generation) || state.mode != ChassisMode::kAutonomous)
            return;
        state.disarm();
    }
    hook(state.publisher, [&] { applyStop(); });
}

tl::expected<void, Chassis::FailureType> ChassisServant::stop() {
    auto& state = *state_;
    detail::OrderedPublisher::FlushOnExit flush(state.publisher);
    std::lock_guard<std::mutex> apply(state.applyMutex);
    {
        std::lock_guard<std::mutex> lock(state.stateMutex);
        if (state.mode == ChassisMode::kParked || state.mode == ChassisMode::kEStopped)
            return {};
        state.disarm();
    }
    hook(state.publisher, [&] { applyStop(); });
    std::lock_guard<std::mutex> lock(state.stateMutex);
    if (state.mode == ChassisMode::kFreeDrive)
        state.setMode(ChassisMode::kAutonomous);
    return {};
}

FreeDriveResult ChassisServant::enterFreeDrive() {
    auto& state = *state_;
    detail::OrderedPublisher::FlushOnExit flush(state.publisher);
    std::lock_guard<std::mutex> apply(state.applyMutex);
    {
        std::lock_guard<std::mutex> lock(state.stateMutex);
        if (state.mode == ChassisMode::kEStopped)
            return reject<FreeDriveResult>(FreeDriveError::kEStopped);
        if (state.fault)
            return reject<FreeDriveResult>(FreeDriveError::kFaulted);
        if (state.mode == ChassisMode::kFreeDrive)
            return {};
        state.disarm();
    }
    auto result = hook(state.publisher, [&] { return applyEnterFreeDrive(); });
    if (!result)
        return reject<FreeDriveResult>(result.error());
    std::lock_guard<std::mutex> lock(state.stateMutex);
    if (state.mode == ChassisMode::kEStopped)
        return reject<FreeDriveResult>(FreeDriveError::kEStopped);
    state.setMode(ChassisMode::kFreeDrive);
    return {};
}

ParkResult ChassisServant::park() {
    auto& state = *state_;
    detail::OrderedPublisher::FlushOnExit flush(state.publisher);
    std::lock_guard<std::mutex> apply(state.applyMutex);
    {
        std::lock_guard<std::mutex> lock(state.stateMutex);
        if (state.mode == ChassisMode::kParked || state.mode == ChassisMode::kEStopped)
            return {};
        if (state.moving)
            return reject<ParkResult>(ParkError::kMoving);
        state.disarm();
    }
    auto result = hook(state.publisher, [&] { return applyPark(); });
    if (!result)
        return reject<ParkResult>(result.error());
    std::lock_guard<std::mutex> lock(state.stateMutex);
    // An emergency stop from inside the hook stays.
    if (state.mode != ChassisMode::kEStopped)
        state.setMode(ChassisMode::kParked);
    return {};
}

tl::expected<void, Chassis::FailureType> ChassisServant::estop() {
    auto& state = *state_;
    detail::OrderedPublisher::FlushOnExit flush(state.publisher);
    std::lock_guard<std::mutex> apply(state.applyMutex);
    {
        std::lock_guard<std::mutex> lock(state.stateMutex);
        if (state.mode == ChassisMode::kEStopped)
            return {};
        state.disarm();
    }
    hook(state.publisher, [&] { applyEstop(); });
    std::lock_guard<std::mutex> lock(state.stateMutex);
    state.setMode(ChassisMode::kEStopped);
    return {};
}

ResetEstopResult ChassisServant::resetEstop() {
    auto& state = *state_;
    detail::OrderedPublisher::FlushOnExit flush(state.publisher);
    std::lock_guard<std::mutex> apply(state.applyMutex);
    {
        std::lock_guard<std::mutex> lock(state.stateMutex);
        if (state.mode != ChassisMode::kEStopped)
            return {};
    }
    auto result = hook(state.publisher, [&] { return applyResetEstop(); });
    if (!result)
        return reject<ResetEstopResult>(result.error());
    std::lock_guard<std::mutex> lock(state.stateMutex);
    state.setMode(ChassisMode::kParked);
    return {};
}

ResetOdometryResult ChassisServant::resetOdometry(const tl::optional<::rosa::geometry::direct::Pose>& newPose) {
    if (newPose) {
        const auto& q = newPose->orientation;
        if (!::rosa::geometry::direct::finite(*newPose) || (q.x == 0 && q.y == 0 && q.z == 0 && q.w == 0))
            return reject<ResetOdometryResult>(TransportError::kInvalidArgument);
    }
    auto& state = *state_;
    detail::OrderedPublisher::FlushOnExit flush(state.publisher);
    std::lock_guard<std::mutex> apply(state.applyMutex);
    auto result = hook(state.publisher, [&] { return applyResetOdometry(newPose); });
    if (!result)
        return reject<ResetOdometryResult>(result.error());
    return {};
}

tl::expected<ChassisStatusView, Chassis::FailureType> ChassisServant::observeStatus() {
    return state_->statusView.view();
}

tl::expected<Reader<Odometry>, Chassis::FailureType> ChassisServant::observeOdometry() {
    auto port = std::atomic_load(&state_->port);
    if (!port)
        return failure(TransportError::kUnavailable);
    return port->openOdometry();
}

tl::expected<Lease<Odometry>, Chassis::FailureType> ChassisServant::getLatestOdometry() {
    auto port = std::atomic_load(&state_->port);
    if (!port)
        return failure(TransportError::kUnavailable);
    if (!state_->odometryWritten.load(std::memory_order_acquire))
        return Lease<Odometry>{};
    return detail::readLatest<Odometry>(port->openOdometry(), detail::kLatestSampleTimeout);
}

tl::expected<Loan<Odometry>, Chassis::FailureType> ChassisServant::loanOdometry() {
    auto port = std::atomic_load(&state_->port);
    if (!port)
        return failure(TransportError::kUnavailable);
    return port->loanOdometry();
}

tl::expected<void, Chassis::FailureType> ChassisServant::writeOdometry(Loan<Odometry>&& odometry) {
    // Consumed on every outcome.
    Loan<Odometry> consumed(std::move(odometry));
    auto& state = *state_;
    auto port = std::atomic_load(&state.port);
    if (!port)
        return failure(TransportError::kUnavailable);
    auto written = port->writeOdometry(std::move(consumed));
    if (!written || state.odometryWritten.load(std::memory_order_acquire))
        return written;
    detail::OrderedPublisher::FlushOnExit flush(state.publisher);
    std::lock_guard<std::mutex> lock(state.stateMutex);
    // Only the attached port's stream holds it.
    if (std::atomic_load(&state.port) == port && !state.odometryWritten.exchange(true, std::memory_order_acq_rel))
        state.publishStatus();
    return written;
}

tl::expected<void, Chassis::FailureType> ChassisServant::writeMotion(bool moving) {
    auto& state = *state_;
    detail::OrderedPublisher::FlushOnExit flush(state.publisher);
    std::lock_guard<std::mutex> lock(state.stateMutex);
    if (state.moving != moving) {
        state.moving = moving;
        state.publishStatus();
    }
    return {};
}

tl::expected<void, Chassis::FailureType> ChassisServant::writeFault(bool fault) {
    auto& state = *state_;
    detail::OrderedPublisher::FlushOnExit flush(state.publisher);
    std::lock_guard<std::mutex> lock(state.stateMutex);
    if (state.fault != fault) {
        state.fault = fault;
        state.publishStatus();
    }
    return {};
}

tl::expected<void, Chassis::FailureType> ChassisServant::writeEstop() {
    auto& state = *state_;
    detail::OrderedPublisher::FlushOnExit flush(state.publisher);
    std::lock_guard<std::mutex> lock(state.stateMutex);
    state.disarm();
    state.setMode(ChassisMode::kEStopped);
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
    state.odometryWritten.store(false, std::memory_order_release);
    // Queued after any change still waiting, so the port ends on the latest value.
    state.publisher.enqueue([port, status = state.status()] { (void)port->writeStatus(status, false); });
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
