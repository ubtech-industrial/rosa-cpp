#include "ChassisDirectAdapter.h"

#include <algorithm>
#include <string>
#include <utility>
#include <vector>

namespace rosa::hardware::detail {
namespace {

using TransportError = ::rosa::remote::TransportError;
using TransportFailure = ::rosa::ErrorInfo<TransportError>;
using OpFailure = ::rosa::ErrorInfo<::rosa::ErrorSet<::rosa::hardware::ChassisError, TransportError>>;

template <typename FailureType>
TransportError transportOf(const FailureType& failure) {
    if (const auto reason = failure.template getIf<TransportError>(); reason)
        return *reason;
    return TransportError::kUnknown;
}

TransportFailure mapTransportError(const ::rosa::hardware::direct::Chassis::FailureType& failure) {
    return TransportFailure{transportOf(failure), failure.code(), failure.message()};
}

OpFailure mapChassisFailure(const ::rosa::hardware::direct::ChassisOpFailure& failure) {
    if (const auto reason = failure.getIf<::rosa::hardware::direct::ChassisError>())
        return OpFailure{static_cast<::rosa::hardware::ChassisError>(*reason), failure.code(), failure.message()};
    return OpFailure{transportOf(failure), failure.code(), failure.message()};
}

::rosa::spatial::Pose3 toDomainPose3(const ::rosa::spatial::direct::Pose3& pose) {
    ::rosa::spatial::Pose3 mapped;
    mapped.position = {pose.position.x, pose.position.y, pose.position.z};
    mapped.orientation = {pose.orientation.x, pose.orientation.y, pose.orientation.z, pose.orientation.w};
    return mapped;
}

::rosa::spatial::Twist3 toDomainTwist3(const ::rosa::spatial::direct::Twist3& twist) {
    ::rosa::spatial::Twist3 mapped;
    mapped.linear = {twist.linear.x, twist.linear.y, twist.linear.z};
    mapped.angular = {twist.angular.x, twist.angular.y, twist.angular.z};
    return mapped;
}

template <typename DirectCovariance, typename DomainCovariance>
void mapCovariance(const DirectCovariance& source, DomainCovariance& destination) {
    if (!source.hasValue()) {
        destination.reset();
        return;
    }
    const auto& values = source.value();
    destination = ::std::vector<double>(values.begin(), values.end());
}

} // namespace

namespace conversion {

::rosa::hardware::ChassisDescriptor mapDescriptor(const ::rosa::hardware::direct::ChassisDescriptor& info) {
    ::rosa::hardware::ChassisDescriptor mapped;
    mapped.kinematics = static_cast<::rosa::hardware::DriveKinematics>(info.kinematics);
    mapped.baseFrameId = info.baseFrameId;
    mapped.odometryFrameId = info.odometryFrameId;
    mapped.maxLinearXMeterPerSec = info.maxLinearXMeterPerSec;
    mapped.maxLinearYMeterPerSec = info.maxLinearYMeterPerSec;
    mapped.maxAngularZRadPerSec = info.maxAngularZRadPerSec;
    mapped.defaultWatchdogTimeout = info.defaultWatchdogTimeout;
    for (auto cap : info.supportedCapabilities)
        mapped.supportedCapabilities.insert(static_cast<::rosa::hardware::ChassisCapability>(cap));
    return mapped;
}

::rosa::hardware::ChassisStatus mapStatus(const ::rosa::hardware::direct::ChassisStatus& status) {
    ::rosa::hardware::ChassisStatus mapped;
    mapped.sampledAt = ::rosa::Uptime(::std::max<int64_t>(0, status.sampledAt.time_since_epoch().count()));
    mapped.state = static_cast<::rosa::hardware::ChassisState>(status.state);
    mapped.driveMode = static_cast<::rosa::hardware::ChassisDriveMode>(status.driveMode);
    mapped.moving = status.moving;
    return mapped;
}

::rosa::hardware::Odometry mapOdometry(const ::rosa::hardware::direct::Odometry& odometry) {
    ::rosa::hardware::Odometry mapped;
    mapped.sampledAt = ::rosa::Uptime(::std::max<int64_t>(0, odometry.sampledAt.time_since_epoch().count()));
    mapped.frameId = ::std::string(odometry.frameId.view());
    mapped.childFrameId = ::std::string(odometry.childFrameId.view());
    mapped.pose.pose = toDomainPose3(odometry.pose.pose);
    mapCovariance(odometry.pose.covariance, mapped.pose.covariance);
    mapped.twist.twist = toDomainTwist3(odometry.twist.twist);
    mapCovariance(odometry.twist.covariance, mapped.twist.covariance);
    return mapped;
}

} // namespace conversion

ChassisDirectAdapter::ChassisDirectAdapter(std::shared_ptr<::rosa::hardware::direct::Chassis> servant)
    : servant_(::std::move(servant)) {
    if (!servant_) {
        status_.reportFault(TransportFailure{TransportError::kDisconnected});
        odometry_.reportFault(TransportFailure{TransportError::kDisconnected});
        return;
    }

    auto view = servant_->observeStatus();
    if (!view) {
        status_.reportFault(TransportFailure{transportOf(view.error())});
    } else {
        directStatusView_ = ::std::move(*view);
        status_subscription_ = directStatusView_.subscribe(
            [this](const DirectStatusSnapshot& snapshot) { publishStatus(snapshot); }, [this] { status_.close(); });
    }
    odometry_thread_ = ::std::thread([this] { odometryLoop(); });
}

ChassisDirectAdapter::~ChassisDirectAdapter() {
    stopping_.store(true, ::std::memory_order_release);
    odometry_wake_.notify_all();
    if (odometry_thread_.joinable())
        odometry_thread_.join();
    status_subscription_ = ::rosa::Subscription{};
    directStatusView_ = {};
    odometry_.close();
    timedOdometry_.close();
    status_.close();
}

void ChassisDirectAdapter::publishStatus(const DirectStatusSnapshot& snapshot) {
    if (snapshot.isCurrent()) {
        status_.publish(StatusSnapshot::current(conversion::mapStatus(snapshot.current())));
        return;
    }
    if (snapshot.isStale()) {
        status_.publish(
            StatusSnapshot::stale(conversion::mapStatus(snapshot.stale().lastValue()), snapshot.stale().fault()));
        return;
    }
    status_.publish(StatusSnapshot::faulted(snapshot.faulted().fault()));
}

void ChassisDirectAdapter::waitForOdometryRetry() {
    ::std::unique_lock<::std::mutex> lock(odometry_mutex_);
    odometry_wake_.wait_for(lock, ::std::chrono::seconds(1), [this] { return stopping_.load(); });
}

void ChassisDirectAdapter::odometryLoop() {
    while (!stopping_.load(::std::memory_order_acquire)) {
        auto reader = servant_->observeOdometry();
        if (!reader) {
            const TransportFailure fault{transportOf(reader.error())};
            odometry_.reportFault(fault);
            timedOdometry_.emitFault(fault);
            waitForOdometryRetry();
            continue;
        }

        auto listener = reader->listen(
            [this](::rosa::direct::Lease<::rosa::hardware::direct::Odometry> lease) {
                const auto monoNs =
                    static_cast<uint64_t>(::std::max<int64_t>(0, lease->sampledAt.time_since_epoch().count()));
                TimedOdometry sample{conversion::mapOdometry(*lease), monoNs};
                odometry_.publish(OdometrySnapshot::current(sample.value));
                timedOdometry_.emit(std::move(sample));
            },
            [this](const TransportFailure& failure) {
                const TransportFailure fault{transportOf(failure)};
                odometry_.reportFault(fault);
                timedOdometry_.emitFault(fault);
            });
        if (!listener) {
            const TransportFailure fault{transportOf(listener.error())};
            odometry_.reportFault(fault);
            timedOdometry_.emitFault(fault);
            waitForOdometryRetry();
            continue;
        }

        {
            ::std::unique_lock<::std::mutex> lock(odometry_mutex_);
            odometry_wake_.wait(lock, [this] { return stopping_.load(); });
        }
        listener->cancel();
        return;
    }
}

::rosa::StateView<::rosa::hardware::ChassisStatus, ::rosa::remote::TransportError> ChassisDirectAdapter::status()
    const {
    return status_.view();
}

::rosa::StateView<::rosa::hardware::Odometry, ::rosa::remote::TransportError> ChassisDirectAdapter::odometry() const {
    return odometry_.view();
}

::async::task<::tl::expected<::rosa::hardware::ChassisDescriptor, TransportFailure>>
ChassisDirectAdapter::queryDescriptor() const {
    using Result = ::tl::expected<::rosa::hardware::ChassisDescriptor, TransportFailure>;
    if (!servant_)
        return ::async::make_task(Result(::tl::make_unexpected(TransportFailure{TransportError::kDisconnected})));
    auto result = servant_->queryDescriptor();
    if (!result)
        return ::async::make_task(Result(::tl::make_unexpected(mapTransportError(result.error()))));
    return ::async::make_task(Result(conversion::mapDescriptor(*result)));
}

::async::task<::tl::expected<void, OpFailure>> ChassisDirectAdapter::drive(
    ::rosa::spatial::Twist2 velocity, ::tl::optional<::std::chrono::nanoseconds> watchdogTimeout) {
    using Result = ::tl::expected<void, OpFailure>;
    if (!servant_)
        return ::async::make_task(Result(::tl::make_unexpected(OpFailure{TransportError::kDisconnected})));
    const ::rosa::spatial::direct::Twist2 directVel{velocity.linearXMeterPerSec, velocity.linearYMeterPerSec,
                                                    velocity.angularZRadPerSec};
    auto result = servant_->drive(directVel, watchdogTimeout);
    if (!result)
        return ::async::make_task(Result(::tl::make_unexpected(mapChassisFailure(result.error()))));
    return ::async::make_task(Result{});
}

::async::task<::tl::expected<void, OpFailure>> ChassisDirectAdapter::stopControlled() {
    using Result = ::tl::expected<void, OpFailure>;
    if (!servant_)
        return ::async::make_task(Result(::tl::make_unexpected(OpFailure{TransportError::kDisconnected})));
    auto result = servant_->stopControlled();
    if (!result)
        return ::async::make_task(Result(::tl::make_unexpected(mapChassisFailure(result.error()))));
    return ::async::make_task(Result{});
}

::async::task<::tl::expected<void, OpFailure>> ChassisDirectAdapter::setDriveMode(
    ::rosa::hardware::ChassisDriveMode mode) {
    using Result = ::tl::expected<void, OpFailure>;
    if (!servant_)
        return ::async::make_task(Result(::tl::make_unexpected(OpFailure{TransportError::kDisconnected})));
    auto result = servant_->setDriveMode(static_cast<::rosa::hardware::direct::ChassisDriveMode>(mode));
    if (!result)
        return ::async::make_task(Result(::tl::make_unexpected(mapChassisFailure(result.error()))));
    return ::async::make_task(Result{});
}

::async::task<::tl::expected<void, OpFailure>> ChassisDirectAdapter::resetOdometry(
    ::tl::optional<::rosa::spatial::Pose2> newPose) {
    using Result = ::tl::expected<void, OpFailure>;
    if (!servant_)
        return ::async::make_task(Result(::tl::make_unexpected(OpFailure{TransportError::kDisconnected})));
    ::tl::optional<::rosa::spatial::direct::Pose2> mapped;
    if (newPose)
        mapped = ::rosa::spatial::direct::Pose2{newPose->position.x, newPose->position.y, newPose->yawRad};
    auto result = servant_->resetOdometry(mapped);
    if (!result)
        return ::async::make_task(Result(::tl::make_unexpected(mapChassisFailure(result.error()))));
    return ::async::make_task(Result{});
}

} // namespace rosa::hardware::detail
