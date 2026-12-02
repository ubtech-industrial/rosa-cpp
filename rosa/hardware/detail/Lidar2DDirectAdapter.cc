#include "Lidar2DDirectAdapter.h"

#include <async++.h>

#include <cstddef>
#include <exception>
#include <memory>
#include <string>
#include <tl/expected.hpp>
#include <tl/optional.hpp>
#include <utility>
#include <vector>

namespace rosa::hardware::detail {
namespace {

namespace direct = ::rosa::hardware::direct;
namespace hardware = ::rosa::hardware;

using TransportFailure = ::rosa::Failure<::rosa::TransportError>;
using TransportIssue = ::rosa::Issue<::rosa::TransportError>;
using StandardDeviceInfo = hardware::Lidar2DDeviceInfo;
using StandardScan = hardware::LaserScan;
using StandardStatus = hardware::Lidar2DStatus;
using StandardStatusSnapshot = ::rosa::StateSnapshot<StandardStatus, TransportIssue>;
using DirectStatusSnapshot = ::rosa::StateSnapshot<direct::Lidar2DStatus, TransportIssue>;
using StandardScanStream = ::rosa::EventStream<StandardScan, TransportIssue>;
using StandardStatusView = ::rosa::StateView<StandardStatus, TransportIssue>;

hardware::ScanControlError mapError(direct::ScanControlError error) noexcept {
    return static_cast<hardware::ScanControlError>(static_cast<int32_t>(error));
}

hardware::ScanFrequencyError mapError(direct::ScanFrequencyError error) noexcept {
    return static_cast<hardware::ScanFrequencyError>(static_cast<int32_t>(error));
}

hardware::Lidar2DState mapState(direct::Lidar2DState state) noexcept {
    return static_cast<hardware::Lidar2DState>(static_cast<int32_t>(state));
}

StandardDeviceInfo mapDeviceInfo(const direct::Lidar2DDeviceInfo& info) {
    StandardDeviceInfo mapped;
    mapped.sensorId = info.sensorId;
    mapped.vendor = info.vendor;
    mapped.model = info.model;
    mapped.minFrequency = info.minFrequency;
    mapped.maxFrequency = info.maxFrequency;
    mapped.minRange = info.minRange;
    mapped.maxRange = info.maxRange;
    mapped.supportsIntensity = info.supportsIntensity;
    return mapped;
}

StandardScan mapScan(const direct::LaserScan& scan) {
    StandardScan mapped;
    mapped.sensorId = ::std::string(scan.sensorId.view());
    mapped.frameId = ::std::string(scan.frameId.view());
    mapped.timestamp = scan.timestamp;
    mapped.angleMin = scan.angleMin;
    mapped.angleMax = scan.angleMax;
    mapped.angleIncrement = scan.angleIncrement;
    mapped.timeIncrement = scan.timeIncrement;
    mapped.scanTime = scan.scanTime;
    mapped.rangeMin = scan.rangeMin;
    mapped.rangeMax = scan.rangeMax;
    const auto ranges = scan.ranges();
    mapped.ranges.assign(ranges.begin(), ranges.end());
    const auto intensities = scan.intensities();
    mapped.intensities.assign(intensities.begin(), intensities.end());
    return mapped;
}

StandardStatus mapStatus(const direct::Lidar2DStatus& status) {
    StandardStatus mapped;
    mapped.sensorId = status.sensorId;
    mapped.timestamp = status.timestamp;
    mapped.state = mapState(status.state);
    mapped.currentFrequency = status.currentFrequency;
    mapped.motorRpm = status.motorRpm;
    return mapped;
}

TransportIssue makeIssue(const TransportFailure& failure) {
    if (const auto reason = failure.getIf<::rosa::TransportError>()) {
        return TransportIssue(reason->get(), failure.code(), failure.message());
    }
    return TransportIssue(::rosa::TransportError::kUnknown, failure.code(), failure.message());
}

::rosa::Failure<hardware::ScanControlError, ::rosa::TransportError> mapFailure(
    const ::rosa::Failure<direct::ScanControlError, ::rosa::TransportError>& failure) {
    using Mapped = ::rosa::Failure<hardware::ScanControlError, ::rosa::TransportError>;
    if (const auto reason = failure.getIf<direct::ScanControlError>()) {
        return Mapped{mapError(reason->get()), failure.code(), failure.message()};
    }
    if (const auto reason = failure.getIf<::rosa::TransportError>()) {
        return Mapped{reason->get(), failure.code(), failure.message()};
    }
    return Mapped{::rosa::TransportError::kUnknown, failure.code(), failure.message()};
}

::rosa::Failure<hardware::ScanFrequencyError, ::rosa::TransportError> mapFailure(
    const ::rosa::Failure<direct::ScanFrequencyError, ::rosa::TransportError>& failure) {
    using Mapped = ::rosa::Failure<hardware::ScanFrequencyError, ::rosa::TransportError>;
    if (const auto reason = failure.getIf<direct::ScanFrequencyError>()) {
        return Mapped{mapError(reason->get()), failure.code(), failure.message()};
    }
    if (const auto reason = failure.getIf<::rosa::TransportError>()) {
        return Mapped{reason->get(), failure.code(), failure.message()};
    }
    return Mapped{::rosa::TransportError::kUnknown, failure.code(), failure.message()};
}

StandardScanStream rejectScanStream(TransportIssue issue) {
    auto emitter = ::std::make_shared<::rosa::EventEmitter<StandardScan, TransportIssue>>();
    emitter->onSubscribers([weak = ::std::weak_ptr<::rosa::EventEmitter<StandardScan, TransportIssue>>(emitter),
                            issue = ::std::move(issue)](::std::size_t count) {
        if (count != 1)
            return;
        if (auto active = weak.lock()) {
            active->issue(issue);
            active->close();
        }
    });
    return emitter->stream(::std::move(emitter));
}

StandardStatusView rejectStatusView(TransportIssue issue) {
    struct RejectedStatus {
        ::rosa::detail::RemoteStateSource<StandardStatus, TransportIssue> source;
        ::rosa::Subscription keepAlive;
    };
    auto rejected = ::std::make_shared<RejectedStatus>();
    rejected->keepAlive = rejected->source.view().observe([](const auto&) {}, [] {});
    rejected->source.publish(StandardStatusSnapshot::unavailable(::std::move(issue)), rejected->source.session());
    return rejected->source.view(rejected);
}

} // namespace

Lidar2DDirectAdapter::Lidar2DDirectAdapter(::std::shared_ptr<direct::Lidar2DSensorService> servant,
                                           ::std::string sensorId)
    : servant_(::std::move(servant)), sensorId_(::std::move(sensorId)) {
    statusKeepAlive_ = status_.view().observe([](const auto&) {}, [] {});
    status_.publish(StandardStatusSnapshot::unavailable(
                        TransportIssue(::rosa::TransportError::kUnavailable, 0, "awaiting initial lidar status")),
                    status_.session());
}

Lidar2DDirectAdapter::~Lidar2DDirectAdapter() {
    stop();
}

bool Lidar2DDirectAdapter::start() {
    ::std::lock_guard<::std::mutex> lock(lifecycleMutex_);
    if (started_.load(::std::memory_order_acquire))
        return true;
    if (!servant_) {
        return false;
    }

    const auto weak = weak_from_this();
    if (weak.expired()) {
        return false;
    }

    auto reader = servant_->subscribeScans(sensorId_);
    if (!reader) {
        return false;
    }
    scanReader_ = ::std::move(*reader);

    auto listener = scanReader_.listen(
        [weak](::rosa::direct::Lease<direct::LaserScan> lease) {
            if (auto self = weak.lock())
                self->publishScan(*lease);
        },
        [weak](const TransportFailure& failure) {
            if (auto self = weak.lock())
                self->publishTransportIssue(failure);
        });
    if (!listener) {
        scanReader_ = {};
        return false;
    }
    scanListener_ = ::std::move(*listener);

    auto status = servant_->observeStatus(sensorId_);
    if (!status) {
        resetResources();
        return false;
    }
    directStatusView_ = ::std::move(*status);
    statusSubscription_ = directStatusView_.observe(
        [weak](const DirectStatusSnapshot& snapshot) {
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

    started_.store(true, ::std::memory_order_release);
    return true;
}

void Lidar2DDirectAdapter::stop() noexcept {
    ::std::lock_guard<::std::mutex> lock(lifecycleMutex_);
    started_.store(false, ::std::memory_order_release);
    resetResources();
    scans_.close();
    status_.close();
}

::async::task<::tl::expected<::std::vector<hardware::Lidar2DDeviceInfo>, ::rosa::Failure<::rosa::TransportError>>>
Lidar2DDirectAdapter::listSensors() {
    using Result = ::tl::expected<::std::vector<StandardDeviceInfo>, TransportFailure>;
    if (!servant_) {
        return ::async::make_task(
            Result(::tl::make_unexpected(TransportFailure(::rosa::TransportError::kUnavailable))));
    }

    auto result = servant_->listSensors();
    if (!result) {
        return ::async::make_task(Result(::tl::make_unexpected(result.error())));
    }
    ::std::vector<StandardDeviceInfo> sensors;
    sensors.reserve(result->size());
    for (const auto& info : *result)
        sensors.push_back(mapDeviceInfo(info));
    return ::async::make_task(Result(::std::move(sensors)));
}

::async::task<::tl::expected<::std::vector<::std::string>, ::rosa::Failure<::rosa::TransportError>>>
Lidar2DDirectAdapter::listSensorIds() {
    using Result = ::tl::expected<::std::vector<::std::string>, TransportFailure>;
    if (!servant_) {
        return ::async::make_task(
            Result(::tl::make_unexpected(TransportFailure(::rosa::TransportError::kUnavailable))));
    }
    auto result = servant_->listSensorIds();
    if (!result) {
        return ::async::make_task(Result(::tl::make_unexpected(result.error())));
    }
    return ::async::make_task(Result(::std::move(*result)));
}

::async::task<::tl::expected<::tl::optional<StandardDeviceInfo>, TransportFailure>> Lidar2DDirectAdapter::getDeviceInfo(
    ::std::string sensorId) {
    using Result = ::tl::expected<::tl::optional<StandardDeviceInfo>, TransportFailure>;
    if (!servant_) {
        return ::async::make_task(
            Result(::tl::make_unexpected(TransportFailure(::rosa::TransportError::kUnavailable))));
    }
    auto result = servant_->getDeviceInfo(sensorId);
    if (!result) {
        return ::async::make_task(Result(::tl::make_unexpected(result.error())));
    }
    ::tl::optional<StandardDeviceInfo> mapped;
    if (*result)
        mapped = mapDeviceInfo(**result);
    return ::async::make_task(Result(::std::move(mapped)));
}

::async::task<::tl::expected<void, ::rosa::Failure<hardware::ScanControlError, ::rosa::TransportError>>>
Lidar2DDirectAdapter::startScanning(::std::string sensorId) {
    using Result = ::tl::expected<void, ::rosa::Failure<hardware::ScanControlError, ::rosa::TransportError>>;
    if (!servant_) {
        return ::async::make_task(
            Result(::tl::make_unexpected(::rosa::Failure<hardware::ScanControlError, ::rosa::TransportError>(
                ::rosa::TransportError::kUnavailable))));
    }
    auto result = servant_->startScanning(sensorId);
    if (!result) {
        return ::async::make_task(Result(::tl::make_unexpected(mapFailure(result.error()))));
    }
    return ::async::make_task(Result{});
}

::async::task<::tl::expected<void, TransportFailure>> Lidar2DDirectAdapter::stopScanning(::std::string sensorId) {
    using Result = ::tl::expected<void, TransportFailure>;
    if (!servant_) {
        return ::async::make_task(
            Result(::tl::make_unexpected(TransportFailure(::rosa::TransportError::kUnavailable))));
    }
    auto result = servant_->stopScanning(sensorId);
    if (!result) {
        return ::async::make_task(Result(::tl::make_unexpected(result.error())));
    }
    return ::async::make_task(Result{});
}

::async::task<::tl::expected<void, ::rosa::Failure<hardware::ScanFrequencyError, ::rosa::TransportError>>>
Lidar2DDirectAdapter::setScanFrequency(::std::string sensorId, double frequencyHz) {
    using Result = ::tl::expected<void, ::rosa::Failure<hardware::ScanFrequencyError, ::rosa::TransportError>>;
    if (!servant_) {
        return ::async::make_task(
            Result(::tl::make_unexpected(::rosa::Failure<hardware::ScanFrequencyError, ::rosa::TransportError>(
                ::rosa::TransportError::kUnavailable))));
    }
    auto result = servant_->setScanFrequency(sensorId, frequencyHz);
    if (!result) {
        return ::async::make_task(Result(::tl::make_unexpected(mapFailure(result.error()))));
    }
    return ::async::make_task(Result{});
}

::async::task<::tl::expected<::tl::optional<StandardScan>, TransportFailure>> Lidar2DDirectAdapter::getLatestScan(
    ::std::string sensorId) {
    using Result = ::tl::expected<::tl::optional<StandardScan>, TransportFailure>;
    if (!servant_) {
        return ::async::make_task(
            Result(::tl::make_unexpected(TransportFailure(::rosa::TransportError::kUnavailable))));
    }
    auto result = servant_->getLatestScan(sensorId);
    if (!result) {
        return ::async::make_task(Result(::tl::make_unexpected(result.error())));
    }
    ::tl::optional<StandardScan> mapped;
    if (*result)
        mapped = mapScan(**result);
    return ::async::make_task(Result(::std::move(mapped)));
}

StandardScanStream Lidar2DDirectAdapter::subscribeScans(::std::string sensorId) {
    if (!started_.load(::std::memory_order_acquire)) {
        return rejectScanStream(
            TransportIssue(::rosa::TransportError::kUnavailable, 0, "lidar standard adapter is not running"));
    }
    if (sensorId != sensorId_) {
        return rejectScanStream(TransportIssue(::rosa::TransportError::kNotFound, 0, "unknown lidar sensor id"));
    }
    return scans_.stream();
}

StandardStatusView Lidar2DDirectAdapter::observeStatus(::std::string sensorId) {
    if (!started_.load(::std::memory_order_acquire)) {
        return rejectStatusView(
            TransportIssue(::rosa::TransportError::kUnavailable, 0, "lidar standard adapter is not running"));
    }
    if (sensorId != sensorId_) {
        return rejectStatusView(TransportIssue(::rosa::TransportError::kNotFound, 0, "unknown lidar sensor id"));
    }
    return status_.view();
}

void Lidar2DDirectAdapter::publishScan(const direct::LaserScan& scan) {
    try {
        scans_.emit(mapScan(scan));
    } catch (const ::std::exception& error) {
        scans_.issue(TransportIssue(::rosa::TransportError::kResourceExhausted, 0, error.what()));
    }
}

void Lidar2DDirectAdapter::publishTransportIssue(const TransportFailure& failure) {
    scans_.issue(makeIssue(failure));
}

void Lidar2DDirectAdapter::publishStatus(const DirectStatusSnapshot& snapshot) {
    try {
        if (snapshot.isCurrent()) {
            status_.publish(StandardStatusSnapshot::current(mapStatus(snapshot.current())), status_.session());
        } else if (snapshot.isStale()) {
            const auto& stale = snapshot.staleValue();
            status_.publish(StandardStatusSnapshot::stale(mapStatus(stale.last()), stale.issue), status_.session());
        } else {
            status_.publish(StandardStatusSnapshot::unavailable(snapshot.unavailableValue().issue), status_.session());
        }
    } catch (const ::std::exception& error) {
        status_.issue(TransportIssue(::rosa::TransportError::kInternal, 0, error.what()), status_.session());
    }
}

void Lidar2DDirectAdapter::resetResources() noexcept {
    statusSubscription_.cancel();
    directStatusView_ = {};
    scanListener_.cancel();
    scanListener_ = {};
    scanReader_ = {};
}

} // namespace rosa::hardware::detail
