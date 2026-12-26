#include "Lidar2DDirectAdapter.h"

#include <async++.h>
#include <rosa/ActivationHandle.h>
#include <rosa/EventSink.h>

#include <algorithm>
#include <exception>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace rosa::hardware::detail {
namespace {

namespace direct = ::rosa::hardware::direct;
namespace hardware = ::rosa::hardware;

using TransportError = ::rosa::remote::TransportError;
using TransportFailure = ::rosa::ErrorInfo<TransportError>;
using OpError = ::rosa::ErrorSet<hardware::Lidar2DError, TransportError>;
using OpFailure = ::rosa::ErrorInfo<OpError>;
using StandardDescriptor = hardware::Lidar2DDescriptor;
using StandardScan = hardware::LaserScan;
using StandardStatus = hardware::Lidar2DStatus;
using StandardStatusSnapshot = ::rosa::StateSnapshot<StandardStatus, OpError>;
using DirectStatusSnapshot = ::rosa::StateSnapshot<direct::Lidar2DStatus, TransportError>;

OpFailure widenTransport(const TransportFailure& failure) {
    const auto reason = failure.getIf<TransportError>();
    return OpFailure(reason ? *reason : TransportError::kUnknown, failure.code(), failure.message());
}

OpFailure mapFailure(const direct::Lidar2DOpFailure& failure) {
    if (const auto reason = failure.getIf<direct::Lidar2DError>())
        return OpFailure(static_cast<hardware::Lidar2DError>(*reason), failure.code(), failure.message());
    if (const auto reason = failure.getIf<TransportError>())
        return OpFailure(*reason, failure.code(), failure.message());
    return OpFailure(TransportError::kUnknown, failure.code(), failure.message());
}

StandardDescriptor mapDescriptor(const direct::Lidar2DDescriptor& info) {
    StandardDescriptor mapped;
    mapped.lidarId = info.lidarId;
    mapped.frameId = info.frameId;
    mapped.vendor = info.vendor;
    mapped.model = info.model;
    mapped.minFrequencyHz = info.minFrequencyHz;
    mapped.maxFrequencyHz = info.maxFrequencyHz;
    mapped.minRangeMeter = info.minRangeMeter;
    mapped.maxRangeMeter = info.maxRangeMeter;
    mapped.minAngleRad = info.minAngleRad;
    mapped.maxAngleRad = info.maxAngleRad;
    for (auto cap : info.supportedCapabilities)
        mapped.supportedCapabilities.insert(static_cast<hardware::Lidar2DCapability>(cap));
    return mapped;
}

StandardScan mapScan(const direct::LaserScan& scan) {
    StandardScan mapped;
    mapped.lidarId = ::std::string(scan.lidarId.view());
    mapped.frameId = ::std::string(scan.frameId.view());
    mapped.sequence = scan.sequence;
    mapped.sampledAt = ::rosa::Uptime(::std::max<int64_t>(0, scan.sampledAt.time_since_epoch().count()));
    mapped.startAngleRad = scan.startAngleRad;
    mapped.endAngleRad = scan.endAngleRad;
    mapped.angleIncrementRad = scan.angleIncrementRad;
    mapped.rayTimeIncrement = scan.rayTimeIncrement;
    mapped.scanDuration = scan.scanDuration;
    mapped.minRangeMeter = scan.minRangeMeter;
    mapped.maxRangeMeter = scan.maxRangeMeter;
    const auto ranges = scan.rangesMeter();
    mapped.rangesMeter.assign(ranges.begin(), ranges.end());
    const auto intensities = scan.intensities();
    if (!intensities.empty())
        mapped.intensities = ::std::vector<float>(intensities.begin(), intensities.end());
    return mapped;
}

StandardStatus mapStatus(const direct::Lidar2DStatus& status) {
    StandardStatus mapped;
    mapped.lidarId = status.lidarId;
    mapped.sampledAt = ::rosa::Uptime(::std::max<int64_t>(0, status.sampledAt.time_since_epoch().count()));
    mapped.state = static_cast<hardware::Lidar2DState>(status.state);
    mapped.currentFrequencyHz = status.currentFrequencyHz;
    return mapped;
}

::rosa::EventStream<StandardScan, OpError> rejectScanStream(OpFailure fault) {
    return ::rosa::EventStream<StandardScan, OpError>::fromSource(
        [fault = ::std::move(fault)](::rosa::EventSink<StandardScan, OpError> sink) {
            sink.emitFault(fault);
            sink.complete();
            return ::rosa::ActivationHandle{};
        });
}

::rosa::StateView<StandardStatus, OpError> rejectStatusView(OpFailure fault) {
    auto rejected = ::std::make_shared<::rosa::hardware::detail::StatePublisher<StandardStatus, OpError>>();
    rejected->invalidate(::std::move(fault));
    return rejected->view(rejected);
}

} // namespace

Lidar2DDirectAdapter::Lidar2DDirectAdapter(::std::shared_ptr<direct::Lidar2DService> servant, ::std::string lidarId)
    : servant_(::std::move(servant)), lidarId_(::std::move(lidarId)) {
    status_.invalidate(OpFailure(TransportError::kDisconnected, 0, "awaiting initial lidar status"));
}

Lidar2DDirectAdapter::~Lidar2DDirectAdapter() {
    stop();
}

bool Lidar2DDirectAdapter::start() {
    ::std::lock_guard<::std::mutex> lock(lifecycleMutex_);
    if (started_.load(::std::memory_order_acquire))
        return true;
    if (!servant_)
        return false;

    const auto weak = weak_from_this();
    if (weak.expired())
        return false;

    auto reader = servant_->observeScans(lidarId_);
    if (!reader)
        return false;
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

    auto status = servant_->observeStatus(lidarId_);
    if (!status) {
        resetResources();
        return false;
    }
    directStatusView_ = ::std::move(*status);
    statusSubscription_ = directStatusView_.subscribe(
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
    timedScans_.close();
    status_.close();
}

::async::task<::tl::expected<::std::vector<StandardDescriptor>, TransportFailure>>
Lidar2DDirectAdapter::listDescriptors() const {
    using Result = ::tl::expected<::std::vector<StandardDescriptor>, TransportFailure>;
    if (!servant_)
        return ::async::make_task(Result(::tl::make_unexpected(TransportFailure(TransportError::kDisconnected))));
    auto result = servant_->listDescriptors();
    if (!result)
        return ::async::make_task(Result(::tl::make_unexpected(result.error())));
    ::std::vector<StandardDescriptor> list;
    list.reserve(result->size());
    for (const auto& info : *result)
        list.push_back(mapDescriptor(info));
    return ::async::make_task(Result(::std::move(list)));
}

::async::task<::tl::expected<::tl::optional<StandardDescriptor>, TransportFailure>>
Lidar2DDirectAdapter::queryDescriptor(hardware::Lidar2DId lidarId) const {
    using Result = ::tl::expected<::tl::optional<StandardDescriptor>, TransportFailure>;
    if (!servant_)
        return ::async::make_task(Result(::tl::make_unexpected(TransportFailure(TransportError::kDisconnected))));
    auto result = servant_->queryDescriptor(lidarId);
    if (!result)
        return ::async::make_task(Result(::tl::make_unexpected(result.error())));
    ::tl::optional<StandardDescriptor> mapped;
    if (*result)
        mapped = mapDescriptor(**result);
    return ::async::make_task(Result(::std::move(mapped)));
}

::rosa::EventStream<StandardScan, OpError> Lidar2DDirectAdapter::observeScans(hardware::Lidar2DId lidarId) const {
    if (!started_.load(::std::memory_order_acquire))
        return rejectScanStream(OpFailure(TransportError::kDisconnected, 0, "lidar standard adapter is not running"));
    if (lidarId != lidarId_)
        return rejectScanStream(OpFailure(hardware::Lidar2DError::kLidar2DNotFound, 0, "unknown lidar id"));
    return scans_.stream();
}

::rosa::StateView<StandardStatus, OpError> Lidar2DDirectAdapter::observeStatus(hardware::Lidar2DId lidarId) const {
    if (!started_.load(::std::memory_order_acquire))
        return rejectStatusView(OpFailure(TransportError::kDisconnected, 0, "lidar standard adapter is not running"));
    if (lidarId != lidarId_)
        return rejectStatusView(OpFailure(hardware::Lidar2DError::kLidar2DNotFound, 0, "unknown lidar id"));
    return status_.view();
}

::async::task<::tl::expected<void, OpFailure>> Lidar2DDirectAdapter::setScanFrequency(hardware::Lidar2DId lidarId,
                                                                                      double frequencyHz) {
    using Result = ::tl::expected<void, OpFailure>;
    if (!servant_)
        return ::async::make_task(Result(::tl::make_unexpected(OpFailure(TransportError::kDisconnected))));
    auto result = servant_->setScanFrequency(lidarId, frequencyHz);
    if (!result)
        return ::async::make_task(Result(::tl::make_unexpected(mapFailure(result.error()))));
    return ::async::make_task(Result{});
}

void Lidar2DDirectAdapter::publishScan(const direct::LaserScan& scan) {
    try {
        const auto monoNs = static_cast<uint64_t>(::std::max<int64_t>(0, scan.sampledAt.time_since_epoch().count()));
        TimedScan sample{mapScan(scan), monoNs};
        scans_.emit(sample.value);
        timedScans_.emit(::std::move(sample));
    } catch (const ::std::exception& error) {
        scans_.emitFault(OpFailure(TransportError::kOverloaded, 0, error.what()));
        timedScans_.emitFault(TransportFailure(TransportError::kOverloaded, 0, error.what()));
    }
}

void Lidar2DDirectAdapter::publishTransportIssue(const TransportFailure& failure) {
    scans_.emitFault(widenTransport(failure));
    timedScans_.emitFault(failure);
}

void Lidar2DDirectAdapter::publishStatus(const DirectStatusSnapshot& snapshot) {
    try {
        if (snapshot.isCurrent()) {
            status_.publish(StandardStatusSnapshot::current(mapStatus(snapshot.current())));
        } else if (snapshot.isStale()) {
            const auto& stale = snapshot.stale();
            status_.publish(StandardStatusSnapshot::stale(mapStatus(stale.lastValue()), widenTransport(stale.fault())));
        } else {
            status_.publish(StandardStatusSnapshot::faulted(widenTransport(snapshot.faulted().fault())));
        }
    } catch (const ::std::exception& error) {
        status_.reportFault(OpFailure(TransportError::kPeerFault, 0, error.what()));
    }
}

void Lidar2DDirectAdapter::resetResources() noexcept {
    statusSubscription_.unsubscribe();
    directStatusView_ = {};
    scanListener_.cancel();
    scanListener_ = {};
    scanReader_ = {};
}

} // namespace rosa::hardware::detail
