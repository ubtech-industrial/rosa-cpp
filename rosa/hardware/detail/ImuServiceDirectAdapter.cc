#include "rosa/hardware/detail/ImuServiceDirectAdapter.h"

#include <async++.h>
#include <rosa/ActivationHandle.h>
#include <rosa/EventSink.h>

#include <algorithm>
#include <utility>

namespace rosa::hardware::detail {
namespace {
namespace direct = ::rosa::hardware::direct;
using TransportError = ::rosa::remote::TransportError;
using TransportFailure = ::rosa::ErrorInfo<TransportError>;
using OpError = ::rosa::ErrorSet<::rosa::hardware::ImuError, TransportError>;
using OpFailure = ::rosa::ErrorInfo<OpError>;
using Measurement = ::rosa::hardware::ImuMeasurement;
using Status = ::rosa::hardware::ImuStatus;

OpFailure widenTransport(const TransportFailure& failure) {
    const auto reason = failure.getIf<TransportError>();
    return OpFailure(reason ? *reason : TransportError::kUnknown, failure.code(), failure.message());
}

::rosa::hardware::ImuDescriptor copyDescriptor(const direct::ImuDescriptor& source) {
    ::rosa::hardware::ImuDescriptor value;
    value.imuId = source.imuId;
    value.frameId = source.frameId;
    value.vendor = source.vendor;
    value.model = source.model;
    value.nominalRateHz = source.nominalRateHz;
    for (auto cap : source.supportedCapabilities)
        value.supportedCapabilities.insert(static_cast<::rosa::hardware::ImuCapability>(cap));
    return value;
}

::rosa::spatial::Vector3 copyVector(const ::rosa::spatial::direct::Vector3& source) {
    return {source.x, source.y, source.z};
}

Measurement copyMeasurement(const direct::ImuMeasurement& source) {
    Measurement value;
    value.imuId = ::std::string(source.imuId.view());
    value.frameId = ::std::string(source.frameId.view());
    value.sequence = source.sequence;
    value.sampledAt = ::rosa::Uptime(::std::max<int64_t>(0, source.sampledAt.time_since_epoch().count()));
    value.linearAccelerationMeterPerSecSq = copyVector(source.linearAccelerationMeterPerSecSq);
    value.angularVelocityRadPerSec = copyVector(source.angularVelocityRadPerSec);
    if (source.orientation.hasValue()) {
        const auto& q = source.orientation.value();
        value.orientation = ::rosa::spatial::Quaternion{q.x, q.y, q.z, q.w};
    }
    if (source.magneticFieldTesla.hasValue())
        value.magneticFieldTesla = copyVector(source.magneticFieldTesla.value());
    return value;
}

Status copyStatus(const direct::ImuStatus& source) {
    return {source.imuId, ::rosa::Uptime(::std::max<int64_t>(0, source.sampledAt.time_since_epoch().count())),
            static_cast<::rosa::hardware::ImuState>(source.state)};
}

::rosa::EventStream<Measurement, OpError> unavailableStream(OpFailure error) {
    return ::rosa::EventStream<Measurement, OpError>::fromSource(
        [error = ::std::move(error)](::rosa::EventSink<Measurement, OpError> sink) {
            sink.emitFault(error);
            sink.complete();
            return ::rosa::ActivationHandle{};
        });
}

::rosa::StateView<Status, OpError> unavailableStatus(OpFailure error) {
    auto source = ::std::make_shared<::rosa::hardware::detail::StatePublisher<Status, OpError>>();
    source->invalidate(::std::move(error));
    return source->view(source);
}
} // namespace

ImuServiceDirectAdapter::ImuServiceDirectAdapter(::std::shared_ptr<direct::ImuService> direct, ::std::string imuId)
    : direct_(::std::move(direct)), imuId_(::std::move(imuId)) {
}

ImuServiceDirectAdapter::~ImuServiceDirectAdapter() {
    stop();
}

bool ImuServiceDirectAdapter::start() {
    ::std::lock_guard<::std::mutex> lock(mutex_);
    if (started_.load())
        return true;
    if (!direct_)
        return false;
    auto weak = weak_from_this();
    auto reader = direct_->observeMeasurements(imuId_);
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
                self->measurements_.emitFault(widenTransport(failure));
        });
    if (!listener) {
        reader_ = {};
        return false;
    }
    listener_ = ::std::move(*listener);
    auto status = direct_->observeStatus(imuId_);
    if (!status) {
        resetResources();
        return false;
    }
    directStatus_ = ::std::move(*status);
    statusSubscription_ = directStatus_.subscribe(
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
    if (const auto snapshot = directStatus_.snapshot())
        publishStatus(*snapshot);
    started_.store(true);
    return true;
}

void ImuServiceDirectAdapter::stop() noexcept {
    ::std::lock_guard<::std::mutex> lock(mutex_);
    started_.store(false);
    resetResources();
    measurements_.close();
    status_.close();
}

void ImuServiceDirectAdapter::resetResources() noexcept {
    statusSubscription_.unsubscribe();
    directStatus_ = {};
    listener_.cancel();
    listener_ = {};
    reader_ = {};
}

void ImuServiceDirectAdapter::publishStatus(const DirectStatus& snapshot) {
    if (snapshot.isCurrent())
        status_.publish(::rosa::StateSnapshot<Status, OpError>::current(copyStatus(snapshot.current())));
    else if (snapshot.isStale())
        status_.publish(::rosa::StateSnapshot<Status, OpError>::stale(copyStatus(snapshot.stale().lastValue()),
                                                                      widenTransport(snapshot.stale().fault())));
    else
        status_.publish(::rosa::StateSnapshot<Status, OpError>::faulted(widenTransport(snapshot.faulted().fault())));
}

::async::task<::tl::expected<::std::vector<::rosa::hardware::ImuDescriptor>, TransportFailure>>
ImuServiceDirectAdapter::listDescriptors() const {
    using Result = ::tl::expected<::std::vector<::rosa::hardware::ImuDescriptor>, TransportFailure>;
    if (!direct_)
        return ::async::make_task(Result(::tl::make_unexpected(TransportFailure(TransportError::kDisconnected))));
    auto result = direct_->listDescriptors();
    if (!result)
        return ::async::make_task(Result(::tl::make_unexpected(result.error())));
    ::std::vector<::rosa::hardware::ImuDescriptor> values;
    values.reserve(result->size());
    for (const auto& info : *result)
        values.push_back(copyDescriptor(info));
    return ::async::make_task(Result(::std::move(values)));
}

::async::task<::tl::expected<::tl::optional<::rosa::hardware::ImuDescriptor>, TransportFailure>>
ImuServiceDirectAdapter::queryDescriptor(::rosa::hardware::ImuId imuId) const {
    using Result = ::tl::expected<::tl::optional<::rosa::hardware::ImuDescriptor>, TransportFailure>;
    if (!direct_)
        return ::async::make_task(Result(::tl::make_unexpected(TransportFailure(TransportError::kDisconnected))));
    auto result = direct_->queryDescriptor(imuId);
    if (!result)
        return ::async::make_task(Result(::tl::make_unexpected(result.error())));
    ::tl::optional<::rosa::hardware::ImuDescriptor> value;
    if (*result)
        value = copyDescriptor(**result);
    return ::async::make_task(Result(::std::move(value)));
}

::rosa::EventStream<Measurement, OpError> ImuServiceDirectAdapter::observeMeasurements(
    ::rosa::hardware::ImuId imuId) const {
    if (!started_.load())
        return unavailableStream(OpFailure(TransportError::kDisconnected));
    if (imuId != imuId_)
        return unavailableStream(OpFailure(::rosa::hardware::ImuError::kImuNotFound));
    return measurements_.stream();
}

::rosa::StateView<Status, OpError> ImuServiceDirectAdapter::observeStatus(::rosa::hardware::ImuId imuId) const {
    if (!started_.load())
        return unavailableStatus(OpFailure(TransportError::kDisconnected));
    if (imuId != imuId_)
        return unavailableStatus(OpFailure(::rosa::hardware::ImuError::kImuNotFound));
    return status_.view();
}

} // namespace rosa::hardware::detail
