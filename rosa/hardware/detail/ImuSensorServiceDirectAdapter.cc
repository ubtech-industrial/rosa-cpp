#include "rosa/hardware/detail/ImuSensorServiceDirectAdapter.h"

#include <async++.h>

#include <utility>

namespace rosa::hardware::detail {
namespace {
namespace direct = ::rosa::hardware::direct;
using TransportFailure = ::rosa::Failure<::rosa::TransportError>;
using TransportIssue = ::rosa::Issue<::rosa::TransportError>;
using Measurement = ::rosa::hardware::ImuMeasurement;
using Status = ::rosa::hardware::ImuSensorStatus;

::rosa::hardware::ImuDeviceInfo copyInfo(const direct::ImuDeviceInfo& source) {
    ::rosa::hardware::ImuDeviceInfo value;
    value.sensorId = source.sensorId;
    value.vendor = source.vendor;
    value.model = source.model;
    value.nominalRateHz = source.nominalRateHz;
    value.supportsOrientation = source.supportsOrientation;
    value.supportsMagnetometer = source.supportsMagnetometer;
    value.supportsTemperature = source.supportsTemperature;
    return value;
}

::rosa::geometry::Vector3 copyVector(const ::rosa::geometry::direct::Vector3& source) {
    return {source.x, source.y, source.z};
}

template <typename T>
void copyCovariance(const T& source, ::tl::optional<::std::vector<double>>& target) {
    if (source)
        target = ::std::vector<double>(source->begin(), source->end());
}

Measurement copyMeasurement(const direct::ImuMeasurement& source) {
    Measurement value;
    value.sensorId = ::std::string(source.sensorId.view());
    value.frameId = ::std::string(source.frameId.view());
    value.timestamp = source.timestamp;
    value.linearAcceleration = copyVector(source.linearAcceleration);
    copyCovariance(source.linearAccelerationCovariance, value.linearAccelerationCovariance);
    value.angularVelocity = copyVector(source.angularVelocity);
    copyCovariance(source.angularVelocityCovariance, value.angularVelocityCovariance);
    if (source.orientation)
        value.orientation = ::rosa::geometry::Quaternion{source.orientation->x, source.orientation->y,
                                                         source.orientation->z, source.orientation->w};
    copyCovariance(source.orientationCovariance, value.orientationCovariance);
    if (source.magneticField)
        value.magneticField = copyVector(*source.magneticField);
    copyCovariance(source.magneticFieldCovariance, value.magneticFieldCovariance);
    value.temperature = source.temperature.toOptional();
    return value;
}

Status copyStatus(const direct::ImuSensorStatus& source) {
    return {source.sensorId, source.timestamp, static_cast<::rosa::hardware::ImuSensorState>(source.state)};
}

TransportIssue issue(const TransportFailure& failure) {
    const auto reason = failure.getIf<::rosa::TransportError>();
    return TransportIssue(reason ? reason->get() : ::rosa::TransportError::kUnknown, failure.code(), failure.message());
}

::rosa::EventStream<Measurement, TransportIssue> unavailableStream(TransportIssue error) {
    auto emitter = ::std::make_shared<::rosa::EventEmitter<Measurement, TransportIssue>>();
    emitter->onSubscribers([weak = ::std::weak_ptr<::rosa::EventEmitter<Measurement, TransportIssue>>(emitter),
                            error = ::std::move(error)](::std::size_t count) {
        if (count == 1) {
            if (auto active = weak.lock()) {
                active->issue(error);
                active->close();
            }
        }
    });
    return emitter->stream(::std::move(emitter));
}

::rosa::StateView<Status, TransportIssue> unavailableStatus(TransportIssue error) {
    auto source = ::std::make_shared<::rosa::detail::RemoteStateSource<Status, TransportIssue>>();
    source->publish(::rosa::StateSnapshot<Status, TransportIssue>::unavailable(::std::move(error)), source->session());
    return source->view(::std::move(source));
}
} // namespace

ImuSensorServiceDirectAdapter::ImuSensorServiceDirectAdapter(
    ::std::shared_ptr<::rosa::hardware::direct::ImuSensorService> direct, ::std::string sensorId)
    : direct_(::std::move(direct)), sensorId_(::std::move(sensorId)) {
}

ImuSensorServiceDirectAdapter::~ImuSensorServiceDirectAdapter() {
    stop();
}

bool ImuSensorServiceDirectAdapter::start() {
    ::std::lock_guard<::std::mutex> lock(mutex_);
    if (started_.load())
        return true;
    if (!direct_)
        return false;
    auto weak = weak_from_this();
    auto reader = direct_->subscribeMeasurements(sensorId_);
    if (!reader)
        return false;
    reader_ = ::std::move(*reader);
    auto listener = reader_.listen(
        [weak](::rosa::direct::Lease<direct::ImuMeasurement> lease) {
            if (auto self = weak.lock())
                self->measurements_.emit(copyMeasurement(*lease));
        },
        [weak](const TransportFailure& failure) {
            if (auto self = weak.lock())
                self->measurements_.issue(issue(failure));
        });
    if (!listener) {
        reader_ = {};
        return false;
    }
    listener_ = ::std::move(*listener);
    auto status = direct_->observeStatus(sensorId_);
    if (!status) {
        resetResources();
        return false;
    }
    directStatus_ = ::std::move(*status);
    statusSubscription_ = directStatus_.observe(
        [weak](const DirectStatus& snapshot) {
            if (auto self = weak.lock())
                self->publishStatus(snapshot);
        },
        [weak] {
            if (auto self = weak.lock())
                self->status_.close();
        });
    if (!statusSubscription_.active()) {
        resetResources();
        return false;
    }
    // RemoteStateSource drops publishes while no observer is attached, and the status is
    // normally published only once at start-up; without a resident subscription a late RPC
    // consumer would never read the current state.
    statusKeepAlive_ = status_.view().observe([](const auto&) {}, [] {});
    if (!statusKeepAlive_.active()) {
        resetResources();
        return false;
    }
    if (const auto snapshot = directStatus_.snapshot())
        publishStatus(*snapshot);
    started_.store(true);
    return true;
}

void ImuSensorServiceDirectAdapter::stop() noexcept {
    ::std::lock_guard<::std::mutex> lock(mutex_);
    started_.store(false);
    resetResources();
    measurements_.close();
    status_.close();
}

void ImuSensorServiceDirectAdapter::resetResources() noexcept {
    statusKeepAlive_.cancel();
    statusKeepAlive_ = {};
    statusSubscription_.cancel();
    directStatus_ = {};
    listener_.cancel();
    listener_ = {};
    reader_ = {};
}

void ImuSensorServiceDirectAdapter::publishStatus(const DirectStatus& snapshot) {
    if (snapshot.isCurrent())
        status_.publish(::rosa::StateSnapshot<Status, TransportIssue>::current(copyStatus(snapshot.current())),
                        status_.session());
    else if (snapshot.isStale())
        status_.publish(::rosa::StateSnapshot<Status, TransportIssue>::stale(copyStatus(snapshot.staleValue().last()),
                                                                             snapshot.staleValue().issue),
                        status_.session());
    else
        status_.publish(::rosa::StateSnapshot<Status, TransportIssue>::unavailable(snapshot.unavailableValue().issue),
                        status_.session());
}

::async::task<::tl::expected<::std::vector<::rosa::hardware::ImuDeviceInfo>, TransportFailure>>
ImuSensorServiceDirectAdapter::listSensors() {
    using Result = ::tl::expected<::std::vector<::rosa::hardware::ImuDeviceInfo>, TransportFailure>;
    auto result = direct_->listSensors();
    if (!result)
        return ::async::make_task(Result(::tl::make_unexpected(result.error())));
    ::std::vector<::rosa::hardware::ImuDeviceInfo> values;
    values.reserve(result->size());
    for (const auto& info : *result)
        values.push_back(copyInfo(info));
    return ::async::make_task(Result(::std::move(values)));
}

::async::task<::tl::expected<::std::vector<::std::string>, TransportFailure>>
ImuSensorServiceDirectAdapter::listSensorIds() {
    return ::async::make_task(direct_->listSensorIds());
}

::async::task<::tl::expected<::tl::optional<::rosa::hardware::ImuDeviceInfo>, TransportFailure>>
ImuSensorServiceDirectAdapter::getDeviceInfo(::std::string sensorId) {
    using Result = ::tl::expected<::tl::optional<::rosa::hardware::ImuDeviceInfo>, TransportFailure>;
    auto result = direct_->getDeviceInfo(sensorId);
    if (!result)
        return ::async::make_task(Result(::tl::make_unexpected(result.error())));
    ::tl::optional<::rosa::hardware::ImuDeviceInfo> value;
    if (*result)
        value = copyInfo(**result);
    return ::async::make_task(Result(::std::move(value)));
}

::rosa::EventStream<Measurement, TransportIssue> ImuSensorServiceDirectAdapter::subscribeMeasurements(
    ::std::string sensorId) {
    if (!started_.load())
        return unavailableStream(TransportIssue(::rosa::TransportError::kUnavailable));
    if (sensorId != sensorId_)
        return unavailableStream(TransportIssue(::rosa::TransportError::kNotFound));
    return measurements_.stream();
}

::async::task<::tl::expected<::tl::optional<Measurement>, TransportFailure>>
ImuSensorServiceDirectAdapter::getLatestMeasurement(::std::string sensorId) {
    using Result = ::tl::expected<::tl::optional<Measurement>, TransportFailure>;
    auto result = direct_->getLatestMeasurement(sensorId);
    if (!result)
        return ::async::make_task(Result(::tl::make_unexpected(result.error())));
    ::tl::optional<Measurement> value;
    if (*result)
        value = copyMeasurement(**result);
    return ::async::make_task(Result(::std::move(value)));
}

::rosa::StateView<Status, TransportIssue> ImuSensorServiceDirectAdapter::observeStatus(::std::string sensorId) {
    if (!started_.load())
        return unavailableStatus(TransportIssue(::rosa::TransportError::kUnavailable));
    if (sensorId != sensorId_)
        return unavailableStatus(TransportIssue(::rosa::TransportError::kNotFound));
    return status_.view();
}

::async::task<::tl::expected<void, ::rosa::Failure<::rosa::hardware::ImuCalibrationError, ::rosa::TransportError>>>
ImuSensorServiceDirectAdapter::calibrateZeroBias(::std::string sensorId, ::std::chrono::nanoseconds duration) {
    using Failure = ::rosa::Failure<::rosa::hardware::ImuCalibrationError, ::rosa::TransportError>;
    using Result = ::tl::expected<void, Failure>;
    auto result = direct_->calibrateZeroBias(sensorId, duration);
    if (!result) {
        const auto& error = result.error();
        if (auto reason = error.getIf<direct::ImuCalibrationError>())
            return ::async::make_task(Result(::tl::make_unexpected(Failure(
                static_cast<::rosa::hardware::ImuCalibrationError>(reason->get()), error.code(), error.message()))));
        auto transport = error.getIf<::rosa::TransportError>();
        return ::async::make_task(Result(::tl::make_unexpected(
            Failure(transport ? transport->get() : ::rosa::TransportError::kUnknown, error.code(), error.message()))));
    }
    return ::async::make_task(Result{});
}

} // namespace rosa::hardware::detail
