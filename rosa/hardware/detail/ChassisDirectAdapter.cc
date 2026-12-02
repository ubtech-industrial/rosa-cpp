#include "ChassisDirectAdapter.h"

#include <string>
#include <utility>
#include <vector>

namespace rosa::hardware::detail {
namespace {

using ::rosa::hardware::direct::ChassisKinematicType;

template <typename FailureType>
::rosa::TransportError transportOf(const FailureType& failure) {
    if (const auto reason = failure.template getIf<::rosa::TransportError>(); reason) {
        return reason->get();
    }
    return ::rosa::TransportError::kUnknown;
}

::rosa::Failure<::rosa::TransportError> mapTransportError(
    const ::rosa::hardware::direct::Chassis::FailureType& failure) {
    return ::rosa::Failure<::rosa::TransportError>{transportOf(failure), failure.code(), failure.message()};
}

template <typename DomainError, typename DirectError, typename FailureType>
::rosa::Failure<DomainError, ::rosa::TransportError> mapError(const FailureType& failure) {
    if (const auto reason = failure.template getIf<DirectError>(); reason) {
        return ::rosa::Failure<DomainError, ::rosa::TransportError>{static_cast<DomainError>(reason->get()),
                                                                    failure.code(), failure.message()};
    }
    return ::rosa::Failure<DomainError, ::rosa::TransportError>{transportOf(failure), failure.code(),
                                                                failure.message()};
}

::rosa::geometry::Pose toDomainPose(const ::rosa::geometry::direct::Pose& pose) {
    ::rosa::geometry::Pose mapped;
    mapped.position.x = pose.position.x;
    mapped.position.y = pose.position.y;
    mapped.position.z = pose.position.z;
    mapped.orientation.x = pose.orientation.x;
    mapped.orientation.y = pose.orientation.y;
    mapped.orientation.z = pose.orientation.z;
    mapped.orientation.w = pose.orientation.w;
    return mapped;
}

::rosa::geometry::direct::Pose toDirectPose(const ::rosa::geometry::Pose& pose) {
    ::rosa::geometry::direct::Pose mapped;
    mapped.position.x = pose.position.x;
    mapped.position.y = pose.position.y;
    mapped.position.z = pose.position.z;
    mapped.orientation.x = pose.orientation.x;
    mapped.orientation.y = pose.orientation.y;
    mapped.orientation.z = pose.orientation.z;
    mapped.orientation.w = pose.orientation.w;
    return mapped;
}

::rosa::geometry::Twist mapTwist(const ::rosa::geometry::direct::Twist& twist) {
    ::rosa::geometry::Twist mapped;
    mapped.linear.x = twist.linear.x;
    mapped.linear.y = twist.linear.y;
    mapped.linear.z = twist.linear.z;
    mapped.angular.x = twist.angular.x;
    mapped.angular.y = twist.angular.y;
    mapped.angular.z = twist.angular.z;
    return mapped;
}

template <typename DirectCovariance, typename DomainCovariance>
void mapCovariance(const DirectCovariance& source, DomainCovariance& destination) {
    if (!source.has_value()) {
        destination.reset();
        return;
    }
    destination = ::std::vector<double>(source->begin(), source->end());
}

} // namespace

namespace conversion {

::rosa::hardware::ChassisDeviceInfo mapDeviceInfo(const ::rosa::hardware::direct::ChassisDeviceInfo& info) {
    ::rosa::hardware::ChassisDeviceInfo mapped;
    mapped.chassisId = info.chassisId;
    mapped.kinematicType = static_cast<::rosa::hardware::ChassisKinematicType>(info.kinematicType);
    mapped.maxLinearSpeedX = info.maxLinearSpeedX;
    mapped.maxLinearSpeedY = info.maxLinearSpeedY;
    mapped.maxAngularSpeedZ = info.maxAngularSpeedZ;
    mapped.wheelBase = info.wheelBase;
    mapped.trackWidth = info.trackWidth;
    return mapped;
}

::rosa::hardware::ChassisStatus mapStatus(const ::rosa::hardware::direct::ChassisStatus& status) {
    ::rosa::hardware::ChassisStatus mapped;
    mapped.timestamp = status.timestamp;
    mapped.mode = static_cast<::rosa::hardware::ChassisMode>(status.mode);
    mapped.moving = status.moving;
    mapped.estop = status.estop;
    mapped.fault = status.fault;
    return mapped;
}

::rosa::hardware::Odometry mapOdometry(const ::rosa::hardware::direct::Odometry& odometry) {
    ::rosa::hardware::Odometry mapped;
    mapped.timestamp = odometry.timestamp;
    mapped.frameId = ::std::string(odometry.frameId.view());
    mapped.childFrameId = ::std::string(odometry.childFrameId.view());
    mapped.pose.pose = toDomainPose(odometry.pose.pose);
    mapCovariance(odometry.pose.covariance, mapped.pose.covariance);
    mapped.twist.twist = mapTwist(odometry.twist.twist);
    mapCovariance(odometry.twist.covariance, mapped.twist.covariance);
    return mapped;
}

} // namespace conversion

ChassisDirectAdapter::ChassisDirectAdapter(std::shared_ptr<::rosa::hardware::direct::Chassis> servant)
    : servant_(::std::move(servant)) {
    statusKeepAlive_ = status_.view().observe([](const auto&) {}, [] {});
    odometryKeepAlive_ = odometry_.view().observe([](const auto&) {}, [] {});
    if (!servant_) {
        status_.issue(::rosa::Issue<::rosa::TransportError>{::rosa::TransportError::kUnavailable}, status_.session());
        odometry_.issue(::rosa::Issue<::rosa::TransportError>{::rosa::TransportError::kUnavailable},
                        odometry_.session());
        return;
    }

    auto view = servant_->observeStatus();
    if (!view) {
        status_.issue(::rosa::Issue<::rosa::TransportError>{transportOf(view.error())}, status_.session());
    } else {
        directStatusView_ = ::std::move(*view);
        status_subscription_ = directStatusView_.observe(
            [this](const DirectStatusSnapshot& snapshot) { publishStatus(snapshot); }, [this] { status_.close(); });
    }
    odometry_thread_ = ::std::thread([this] { odometryLoop(); });
}

ChassisDirectAdapter::~ChassisDirectAdapter() {
    stopping_.store(true, ::std::memory_order_release);
    odometry_wake_.notify_all();
    if (odometry_thread_.joinable()) {
        odometry_thread_.join();
    }
    status_subscription_ = ::rosa::Subscription{};
    directStatusView_ = {};
    odometry_.close();
    status_.close();
}

void ChassisDirectAdapter::publishStatus(const DirectStatusSnapshot& snapshot) {
    if (snapshot.isCurrent()) {
        status_.publish(StatusSnapshot::current(conversion::mapStatus(snapshot.current())), status_.session());
        return;
    }
    if (snapshot.isStale()) {
        status_.publish(
            StatusSnapshot::stale(conversion::mapStatus(snapshot.staleValue().last()), snapshot.staleValue().issue),
            status_.session());
        return;
    }
    status_.publish(StatusSnapshot::unavailable(snapshot.unavailableValue().issue), status_.session());
}

void ChassisDirectAdapter::waitForOdometryRetry() {
    ::std::unique_lock<::std::mutex> lock(odometry_mutex_);
    odometry_wake_.wait_for(lock, ::std::chrono::seconds(1), [this] { return stopping_.load(); });
}

void ChassisDirectAdapter::odometryLoop() {
    while (!stopping_.load(::std::memory_order_acquire)) {
        auto reader = servant_->observeOdometry();
        if (!reader) {
            odometry_.issue(::rosa::Issue<::rosa::TransportError>{transportOf(reader.error())}, odometry_.session());
            waitForOdometryRetry();
            continue;
        }

        // listen() 自带线程；错误只上报一次并按需恢复，因此这里只需等停止信号。
        auto listener = reader->listen(
            [this](::rosa::direct::Lease<::rosa::hardware::direct::Odometry> lease) {
                odometry_.publish(OdometrySnapshot::current(conversion::mapOdometry(*lease)), odometry_.session());
            },
            [this](const ::rosa::Failure<::rosa::TransportError>& failure) {
                odometry_.issue(::rosa::Issue<::rosa::TransportError>{transportOf(failure)}, odometry_.session());
            });
        if (!listener) {
            odometry_.issue(::rosa::Issue<::rosa::TransportError>{transportOf(listener.error())}, odometry_.session());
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

::async::task<::tl::expected<::rosa::hardware::ChassisDeviceInfo, ::rosa::Failure<::rosa::TransportError>>>
ChassisDirectAdapter::getDeviceInfo() {
    using Result = ::tl::expected<::rosa::hardware::ChassisDeviceInfo, ::rosa::Failure<::rosa::TransportError>>;
    if (!servant_) {
        return ::async::make_task(Result(
            ::tl::make_unexpected(::rosa::Failure<::rosa::TransportError>{::rosa::TransportError::kUnavailable})));
    }
    auto result = servant_->getDeviceInfo();
    if (!result) {
        return ::async::make_task(Result(::tl::make_unexpected(mapTransportError(result.error()))));
    }
    return ::async::make_task(Result(conversion::mapDeviceInfo(*result)));
}

::async::task<::tl::expected<void, ::rosa::Failure<::rosa::hardware::DriveError, ::rosa::TransportError>>>
ChassisDirectAdapter::drive(::rosa::hardware::ChassisVelocity velocity,
                            ::tl::optional<::std::chrono::duration<int64_t, ::std::nano>> watchdogTimeout) {
    using Result = ::tl::expected<void, ::rosa::Failure<::rosa::hardware::DriveError, ::rosa::TransportError>>;
    if (!servant_) {
        return ::async::make_task(
            Result(::tl::make_unexpected(::rosa::Failure<::rosa::hardware::DriveError, ::rosa::TransportError>{
                ::rosa::TransportError::kUnavailable})));
    }
    const ::rosa::hardware::direct::ChassisVelocity direct_velocity{velocity.linearX, velocity.linearY,
                                                                    velocity.angularZ};
    auto result = servant_->drive(direct_velocity, watchdogTimeout);
    if (!result) {
        return ::async::make_task(Result(::tl::make_unexpected(
            mapError<::rosa::hardware::DriveError, ::rosa::hardware::direct::DriveError>(result.error()))));
    }
    return ::async::make_task(Result{});
}

::async::task<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>> ChassisDirectAdapter::stop() {
    using Result = ::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>;
    if (!servant_) {
        return ::async::make_task(Result(
            ::tl::make_unexpected(::rosa::Failure<::rosa::TransportError>{::rosa::TransportError::kUnavailable})));
    }
    auto result = servant_->stop();
    if (!result) {
        return ::async::make_task(Result(::tl::make_unexpected(mapTransportError(result.error()))));
    }
    return ::async::make_task(Result{});
}

::async::task<::tl::expected<void, ::rosa::Failure<::rosa::hardware::FreeDriveError, ::rosa::TransportError>>>
ChassisDirectAdapter::enterFreeDrive() {
    using Result = ::tl::expected<void, ::rosa::Failure<::rosa::hardware::FreeDriveError, ::rosa::TransportError>>;
    if (!servant_) {
        return ::async::make_task(
            Result(::tl::make_unexpected(::rosa::Failure<::rosa::hardware::FreeDriveError, ::rosa::TransportError>{
                ::rosa::TransportError::kUnavailable})));
    }
    auto result = servant_->enterFreeDrive();
    if (!result) {
        return ::async::make_task(Result(::tl::make_unexpected(
            mapError<::rosa::hardware::FreeDriveError, ::rosa::hardware::direct::FreeDriveError>(result.error()))));
    }
    return ::async::make_task(Result{});
}

::async::task<::tl::expected<void, ::rosa::Failure<::rosa::hardware::ParkError, ::rosa::TransportError>>>
ChassisDirectAdapter::park() {
    using Result = ::tl::expected<void, ::rosa::Failure<::rosa::hardware::ParkError, ::rosa::TransportError>>;
    if (!servant_) {
        return ::async::make_task(
            Result(::tl::make_unexpected(::rosa::Failure<::rosa::hardware::ParkError, ::rosa::TransportError>{
                ::rosa::TransportError::kUnavailable})));
    }
    auto result = servant_->park();
    if (!result) {
        return ::async::make_task(Result(::tl::make_unexpected(
            mapError<::rosa::hardware::ParkError, ::rosa::hardware::direct::ParkError>(result.error()))));
    }
    return ::async::make_task(Result{});
}

::async::task<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>> ChassisDirectAdapter::estop() {
    using Result = ::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>;
    if (!servant_) {
        return ::async::make_task(Result(
            ::tl::make_unexpected(::rosa::Failure<::rosa::TransportError>{::rosa::TransportError::kUnavailable})));
    }
    auto result = servant_->estop();
    if (!result) {
        return ::async::make_task(Result(::tl::make_unexpected(mapTransportError(result.error()))));
    }
    return ::async::make_task(Result{});
}

::async::task<::tl::expected<void, ::rosa::Failure<::rosa::hardware::ResetEstopError, ::rosa::TransportError>>>
ChassisDirectAdapter::resetEstop() {
    using Result = ::tl::expected<void, ::rosa::Failure<::rosa::hardware::ResetEstopError, ::rosa::TransportError>>;
    if (!servant_) {
        return ::async::make_task(
            Result(::tl::make_unexpected(::rosa::Failure<::rosa::hardware::ResetEstopError, ::rosa::TransportError>{
                ::rosa::TransportError::kUnavailable})));
    }
    auto result = servant_->resetEstop();
    if (!result) {
        return ::async::make_task(Result(::tl::make_unexpected(
            mapError<::rosa::hardware::ResetEstopError, ::rosa::hardware::direct::ResetEstopError>(result.error()))));
    }
    return ::async::make_task(Result{});
}

::async::task<::tl::expected<void, ::rosa::Failure<::rosa::hardware::ResetOdometryError, ::rosa::TransportError>>>
ChassisDirectAdapter::resetOdometry(::tl::optional<::rosa::geometry::Pose> newPose) {
    using Result = ::tl::expected<void, ::rosa::Failure<::rosa::hardware::ResetOdometryError, ::rosa::TransportError>>;
    if (!servant_) {
        return ::async::make_task(
            Result(::tl::make_unexpected(::rosa::Failure<::rosa::hardware::ResetOdometryError, ::rosa::TransportError>{
                ::rosa::TransportError::kUnavailable})));
    }
    ::tl::optional<::rosa::geometry::direct::Pose> mapped;
    if (newPose) {
        mapped = toDirectPose(*newPose);
    }
    auto result = servant_->resetOdometry(mapped);
    if (!result) {
        return ::async::make_task(Result(::tl::make_unexpected(
            mapError<::rosa::hardware::ResetOdometryError, ::rosa::hardware::direct::ResetOdometryError>(
                result.error()))));
    }
    return ::async::make_task(Result{});
}

::rosa::StateView<::rosa::hardware::ChassisStatus, ::rosa::Issue<::rosa::TransportError>>
ChassisDirectAdapter::observeStatus() {
    return status_.view();
}

::rosa::StateView<::rosa::hardware::Odometry, ::rosa::Issue<::rosa::TransportError>>
ChassisDirectAdapter::observeOdometry() {
    return odometry_.view();
}

} // namespace rosa::hardware::detail
