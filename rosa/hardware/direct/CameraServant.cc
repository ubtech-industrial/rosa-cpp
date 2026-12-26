#include "rosa/hardware/direct/CameraServant.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <mutex>
#include <unordered_map>
#include <utility>

#include "rosa/hardware/detail/StatePublisher.h"
#include "rosa/hardware/direct/Common.h"
#include "rosa/hardware/direct/detail/CameraCapture.h"
#include "rosa/hardware/direct/detail/CameraWire.h"
#include "rosa/hardware/direct/detail/OrderedPublisher.h"
#include "rosa/hardware/direct/detail/ServantPort.h"

namespace rosa::hardware::direct {
namespace {
using ::rosa::hardware::direct::Loan;
using ::rosa::hardware::direct::Reader;
using TransportError = ::rosa::remote::TransportError;
using TransportFailure = ::rosa::ErrorInfo<TransportError>;
template <class Value>
using Source = ::rosa::hardware::detail::StatePublisher<Value, TransportError>;
template <class Value>
using Snapshot = ::rosa::StateSnapshot<Value, TransportError>;

tl::unexpected<TransportFailure> failure(TransportError error) {
    return tl::make_unexpected(TransportFailure(error));
}

template <class Result, class Reason>
tl::unexpected<typename Result::error_type> reject(Reason reason) {
    return tl::make_unexpected(typename Result::error_type(reason));
}

tl::optional<CameraService::OpFailureType> checkCameraId(std::string_view requested, const std::string& own) {
    if (requested.empty() || requested.size() > kMaxCameraIdLength)
        return CameraService::OpFailureType(TransportError::kProtocol);
    if (requested != own)
        return CameraService::OpFailureType(CameraError::kCameraNotFound);
    return tl::nullopt;
}

uint32_t bit(size_t stream) noexcept {
    return 1u << stream;
}

template <class Call>
auto hook(detail::OrderedPublisher& publisher, Call call) {
    detail::OrderedPublisher::Hold hold(publisher);
    return call();
}

struct RemoteLease {
    uint64_t lastRequestId{0};
    uint32_t mask{0};
    std::chrono::steady_clock::time_point expiresAt{};
};
} // namespace

struct CameraServant::State : std::enable_shared_from_this<CameraServant::State> {
    State(Description described, CameraServant* ownerPtr)
        : description(std::move(described)),
          owner(ownerPtr),
          hostGeneration(static_cast<uint64_t>(std::chrono::steady_clock::now().time_since_epoch().count()) | 1ULL),
          cameraIdInline(makeInlineString<kMaxCameraIdLength>(description.cameraId)) {
        descriptor.cameraId = description.cameraId;
        descriptor.mountingFrameId = description.mountingFrameId;
        descriptor.vendor = description.vendor;
        descriptor.model = description.model;
        descriptor.supportsHardwareSync = description.supportsHardwareSync;

        const size_t count = std::min(description.streams.size(), kMaxStreams);
        for (size_t i = 0; i < count; ++i) {
            const auto& stream = description.streams[i];
            descriptor.supportedStreams.push_back(stream.descriptor);
            profiles.push_back(stream.initialProfile);
            streamIdsInline.push_back(makeInlineString<kMaxStreamIdLength>(stream.descriptor.streamId));
            frameIdsInline.push_back(makeInlineString<kMaxTextLength>(stream.descriptor.opticalFrameId));
            nextSequences[i].store(1, std::memory_order_relaxed);
        }
        // Compute per-stream coupling masks.
        for (size_t i = 0; i < count; ++i) {
            uint32_t mask = bit(i);
            const auto& group = description.streams[i].couplingGroup;
            if (!group.empty()) {
                for (size_t j = 0; j < count; ++j)
                    if (description.streams[j].couplingGroup == group)
                        mask |= bit(j);
            }
            couplingMasks[i] = mask;
        }
        calibration = description.initialCalibration;
        if (calibration) {
            if (calibration->revision == 0)
                calibration->revision = nextCalibrationRevision++;
            else
                nextCalibrationRevision = std::max(nextCalibrationRevision, calibration->revision + 1);
            activeCalibrationRevision.store(calibration->revision, std::memory_order_release);
        }
        statusView.publish(Snapshot<CameraStatus>::current(status()));
        calibrationView.publish(Snapshot<tl::optional<CameraCalibration>>::current(calibration));
    }

    size_t streamCount() const noexcept {
        return profiles.size();
    }
    const std::string& streamId(size_t stream) const noexcept {
        return description.streams[stream].descriptor.streamId;
    }
    size_t indexOf(std::string_view id) const noexcept {
        for (size_t i = 0; i < streamCount(); ++i)
            if (streamId(i) == id)
                return i;
        return streamCount();
    }

    // Validates non-empty, unique, known streamIds; returns indices in request order.
    tl::expected<std::vector<size_t>, CameraError> resolveStreams(gsl::span<const std::string_view> ids) const {
        if (ids.empty())
            return tl::make_unexpected(CameraError::kInvalidParameters);
        std::vector<size_t> indices;
        indices.reserve(ids.size());
        uint32_t seen = 0;
        for (const auto& id : ids) {
            if (id.empty())
                return tl::make_unexpected(CameraError::kInvalidParameters);
            const size_t idx = indexOf(id);
            if (idx == streamCount())
                return tl::make_unexpected(CameraError::kStreamNotFound);
            if ((seen & bit(idx)) != 0)
                return tl::make_unexpected(CameraError::kInvalidParameters);
            seen |= bit(idx);
            indices.push_back(idx);
        }
        return indices;
    }

    std::vector<StreamId> idsForMask(uint32_t mask) const {
        std::vector<StreamId> ids;
        for (size_t i = 0; i < streamCount(); ++i)
            if ((mask & bit(i)) != 0)
                ids.push_back(streamIdsInline[i]);
        return ids;
    }

    // Caller holds stateMutex.
    uint32_t desiredMaskLocked(std::chrono::steady_clock::time_point now) const noexcept {
        uint32_t mask = 0;
        for (size_t i = 0; i < streamCount(); ++i)
            if (localRefCount[i] > 0)
                mask |= bit(i);
        for (const auto& [sessionId, lease] : remoteLeases) {
            if (lease.expiresAt > now)
                mask |= lease.mask;
        }
        return mask;
    }

    CameraStatus status() const {
        CameraStatus value;
        value.cameraId = description.cameraId;
        value.sampledAt = uptimeNow();
        value.state = state;
        for (size_t i = 0; i < streamCount(); ++i)
            if ((active & bit(i)) != 0)
                value.activeStreams.insert(streamId(i));
        return value;
    }

    void publishStatus() {
        publisher.enqueue([this, value = status()] {
            statusView.publish(Snapshot<CameraStatus>::current(value));
            if (auto attached = std::atomic_load(&port))
                (void)attached->writeStatus(value);
        });
    }

    void publishCalibration() {
        publisher.enqueue([this, value = calibration] {
            calibrationView.publish(Snapshot<tl::optional<CameraCalibration>>::current(value));
            if (auto attached = std::atomic_load(&port))
                (void)attached->writeCalibration(value);
        });
    }

    // Reconciles active streams with desired mask. Caller holds applyMutex and FlushOnExit.
    // Returns error only on expansion failure; shrinking failures transition to kFaulted.
    tl::expected<void, CameraError> reconcileLocked(bool isRelease) {
        uint32_t current = 0;
        uint32_t target = 0;
        bool faultTeardown = false;
        {
            std::lock_guard<std::mutex> lock(stateMutex);
            if (destroyed)
                return {};
            target = desiredMaskLocked(std::chrono::steady_clock::now());
            if (state == CameraState::kFaulted) {
                if (!isRelease)
                    return tl::make_unexpected(CameraError::kHardwareFault);
                if (target != 0 || hwActive == 0)
                    return {};
                // Last consumer released while faulted: tear down hardware cleanly.
                current = hwActive;
                faultTeardown = true;
            } else {
                current = active;
                if (current == target && hwActive == target)
                    return {};
                // Stop accepting frames for streams being deactivated before calling the driver hook.
                const uint32_t remaining = current & target;
                framesAccepted.store(remaining, std::memory_order_release);
            }
        }
        const auto currentIds = idsForMask(current);
        const auto targetIds = idsForMask(target);
        auto res = hook(publisher, [&] { return owner->applyActiveStreams(currentIds, targetIds); });
        std::lock_guard<std::mutex> lock(stateMutex);
        if (faultTeardown) {
            if (res)
                hwActive = 0;
            return {};
        }
        if (!res) {
            if (isRelease) {
                // Never swallow stop failure: transition to Faulted.
                state = CameraState::kFaulted;
                active = 0;
                framesAccepted.store(0, std::memory_order_release);
                publishStatus();
                return {};
            }
            // Restore framesAccepted for streams that remained active.
            framesAccepted.store(active, std::memory_order_release);
            return tl::make_unexpected(res.error());
        }
        if (state == CameraState::kFaulted) {
            active = 0;
            framesAccepted.store(0, std::memory_order_release);
            return isRelease ? tl::expected<void, CameraError>{} : tl::make_unexpected(CameraError::kHardwareFault);
        }
        active = target;
        hwActive = target;
        framesAccepted.store(active, std::memory_order_release);
        state = (active != 0) ? CameraState::kActive : CameraState::kStandby;
        publishStatus();
        return {};
    }

    tl::expected<std::shared_ptr<void>, CameraError> acquireLocal(const std::vector<size_t>& indices) {
        detail::OrderedPublisher::FlushOnExit flush(publisher);
        std::lock_guard<std::mutex> apply(applyMutex);
        {
            std::lock_guard<std::mutex> lock(stateMutex);
            if (destroyed)
                return tl::make_unexpected(CameraError::kHardwareFault);
            if (state == CameraState::kFaulted)
                return tl::make_unexpected(CameraError::kHardwareFault);
            for (size_t idx : indices)
                ++localRefCount[idx];
        }
        if (auto ok = reconcileLocked(false); !ok) {
            std::lock_guard<std::mutex> lock(stateMutex);
            for (size_t idx : indices)
                if (localRefCount[idx] > 0)
                    --localRefCount[idx];
            return tl::make_unexpected(ok.error());
        }
        auto weak = weak_from_this();
        struct Guard {
            Guard(std::weak_ptr<State> s, std::vector<size_t> idx) : state(std::move(s)), indices(std::move(idx)) {
            }
            Guard(const Guard&) = delete;
            Guard& operator=(const Guard&) = delete;
            ~Guard() {
                if (auto locked = state.lock())
                    locked->releaseLocal(indices);
            }
            std::weak_ptr<State> state;
            std::vector<size_t> indices;
        };
        return std::make_shared<Guard>(std::move(weak), indices);
    }

    void releaseLocal(const std::vector<size_t>& indices) noexcept {
        detail::OrderedPublisher::FlushOnExit flush(publisher);
        std::lock_guard<std::mutex> apply(applyMutex);
        {
            std::lock_guard<std::mutex> lock(stateMutex);
            for (size_t idx : indices)
                if (localRefCount[idx] > 0)
                    --localRefCount[idx];
            if (destroyed)
                return;
        }
        (void)reconcileLocked(true);
    }

    tl::expected<uint64_t, CameraError> upsertRemoteLease(uint64_t clientSessionId, uint64_t requestId,
                                                          gsl::span<const std::string_view> streamIds,
                                                          std::chrono::nanoseconds ttl) {
        if (clientSessionId == 0 || ttl <= std::chrono::nanoseconds::zero())
            return tl::make_unexpected(CameraError::kInvalidParameters);
        uint32_t newMask = 0;
        if (!streamIds.empty()) {
            auto indices = resolveStreams(streamIds);
            if (!indices)
                return tl::make_unexpected(indices.error());
            for (size_t idx : *indices)
                newMask |= bit(idx);
        }
        detail::OrderedPublisher::FlushOnExit flush(publisher);
        std::lock_guard<std::mutex> apply(applyMutex);
        tl::optional<RemoteLease> prev;
        bool hadPrev = false;
        const auto now = std::chrono::steady_clock::now();
        {
            std::lock_guard<std::mutex> lock(stateMutex);
            if (destroyed)
                return tl::make_unexpected(CameraError::kHardwareFault);
            auto it = remoteLeases.find(clientSessionId);
            if (it != remoteLeases.end()) {
                if (requestId < it->second.lastRequestId)
                    return hostGeneration; // Stale out-of-order request; ignore idempotently.
                prev = it->second;
                hadPrev = true;
            }
            if (newMask == 0) {
                remoteLeases.erase(clientSessionId);
            } else {
                remoteLeases[clientSessionId] = RemoteLease{requestId, newMask, now + ttl};
            }
        }
        const bool isRelease = (newMask == 0);
        if (auto ok = reconcileLocked(isRelease); !ok) {
            std::lock_guard<std::mutex> lock(stateMutex);
            if (hadPrev)
                remoteLeases[clientSessionId] = *prev;
            else
                remoteLeases.erase(clientSessionId);
            return tl::make_unexpected(ok.error());
        }
        return hostGeneration;
    }

    void expireRemoteLeases() noexcept {
        const auto now = std::chrono::steady_clock::now();
        bool anyExpired = false;
        {
            std::lock_guard<std::mutex> lock(stateMutex);
            if (destroyed)
                return;
            for (auto it = remoteLeases.begin(); it != remoteLeases.end();) {
                if (it->second.expiresAt <= now) {
                    it = remoteLeases.erase(it);
                    anyExpired = true;
                } else {
                    ++it;
                }
            }
        }
        if (!anyExpired)
            return;
        detail::OrderedPublisher::FlushOnExit flush(publisher);
        std::lock_guard<std::mutex> apply(applyMutex);
        (void)reconcileLocked(true);
    }

    const Description description;
    CameraServant* const owner;
    const uint64_t hostGeneration;
    const CameraId cameraIdInline;
    CameraDescriptor descriptor;
    std::vector<StreamId> streamIdsInline;
    std::vector<FrameId> frameIdsInline;
    std::array<uint32_t, kMaxStreams> couplingMasks{};
    std::array<uint32_t, kMaxStreams> localRefCount{};
    std::unordered_map<uint64_t, RemoteLease> remoteLeases;
    std::mutex applyMutex;
    std::mutex stateMutex;
    detail::OrderedPublisher publisher;
    bool destroyed{false};
    CameraState state{CameraState::kStandby};
    uint32_t active{0};
    uint32_t hwActive{0};
    std::atomic<uint32_t> framesAccepted{0};
    std::array<std::atomic<uint64_t>, kMaxStreams> nextSequences{};
    std::vector<StreamProfile> profiles;
    tl::optional<CameraCalibration> calibration;
    uint64_t nextCalibrationRevision{1};
    std::atomic<uint64_t> activeCalibrationRevision{0};
    Source<CameraStatus> statusView;
    Source<tl::optional<CameraCalibration>> calibrationView;
    std::shared_ptr<detail::CameraServantPort> port;
};

CameraServant::CameraServant(Description description) : state_(std::make_shared<State>(std::move(description), this)) {
}

CameraServant::~CameraServant() {
    std::lock_guard<std::mutex> apply(state_->applyMutex);
    std::lock_guard<std::mutex> lock(state_->stateMutex);
    state_->destroyed = true;
    state_->framesAccepted.store(0, std::memory_order_release);
}

const std::string& CameraServant::cameraId() const noexcept {
    return state_->description.cameraId;
}

const CameraServant::Description& CameraServant::description() const noexcept {
    return state_->description;
}

tl::expected<std::vector<CameraDescriptor>, CameraService::FailureType> CameraServant::listDescriptors() const {
    return std::vector<CameraDescriptor>{state_->descriptor};
}

tl::expected<tl::optional<CameraDescriptor>, CameraService::FailureType> CameraServant::queryDescriptor(
    std::string_view cameraId) const {
    if (cameraId.empty() || cameraId.size() > kMaxCameraIdLength)
        return failure(TransportError::kProtocol);
    if (cameraId != this->cameraId())
        return tl::optional<CameraDescriptor>{};
    return tl::optional<CameraDescriptor>(state_->descriptor);
}

tl::expected<CameraStatusView, CameraService::OpFailureType> CameraServant::observeStatus(
    std::string_view cameraId) const {
    if (auto problem = checkCameraId(cameraId, this->cameraId()))
        return tl::make_unexpected(*problem);
    return state_->statusView.view();
}

tl::expected<CameraCalibrationView, CameraService::OpFailureType> CameraServant::observeCalibration(
    std::string_view cameraId) const {
    if (auto problem = checkCameraId(cameraId, this->cameraId()))
        return tl::make_unexpected(*problem);
    return state_->calibrationView.view();
}

tl::expected<CameraFrameStream, CameraService::OpFailureType> CameraServant::observeFrames(
    std::string_view cameraId, gsl::span<const std::string_view> streamIds) const {
    if (auto problem = checkCameraId(cameraId, this->cameraId()))
        return tl::make_unexpected(*problem);
    auto indices = state_->resolveStreams(streamIds);
    if (!indices)
        return reject<tl::expected<CameraFrameStream, OpFailureType>>(indices.error());
    auto port = std::atomic_load(&state_->port);
    if (!port)
        return reject<tl::expected<CameraFrameStream, OpFailureType>>(TransportError::kDisconnected);

    // Open readers BEFORE activating demand so we don't miss the first frames.
    std::vector<Reader<CameraFrame>> readers;
    readers.reserve(indices->size());
    for (size_t idx : *indices) {
        auto reader = port->openFrames(idx);
        if (!reader) {
            auto reason = reader.error().getIf<TransportError>();
            return tl::make_unexpected(OpFailureType(reason ? *reason : TransportError::kUnknown, reader.error().code(),
                                                     reader.error().message()));
        }
        readers.push_back(std::move(*reader));
    }

    auto guard = state_->acquireLocal(*indices);
    if (!guard)
        return reject<tl::expected<CameraFrameStream, OpFailureType>>(guard.error());

    auto stream = detail::CameraFrameStreamAccess::make(std::move(readers), std::move(*guard));
    if (!stream) {
        auto reason = stream.error().getIf<TransportError>();
        return tl::make_unexpected(OpFailureType(reason ? *reason : TransportError::kUnknown, stream.error().code(),
                                                 stream.error().message()));
    }
    return std::move(*stream);
}

tl::expected<CameraFrameSet, CameraService::OpFailureType> CameraServant::captureFrames(
    std::string_view cameraId, gsl::span<const std::string_view> streamIds,
    tl::optional<std::chrono::nanoseconds> timeout) const {
    if (timeout && *timeout <= std::chrono::nanoseconds::zero())
        return reject<tl::expected<CameraFrameSet, OpFailureType>>(CameraError::kInvalidParameters);
    const auto effectiveTimeout = timeout ? *timeout : kDefaultCaptureTimeout;
    const auto deadline = std::chrono::steady_clock::now() + effectiveTimeout;
    auto stream = observeFrames(cameraId, streamIds);
    if (!stream)
        return tl::make_unexpected(stream.error());
    const auto remaining = deadline - std::chrono::steady_clock::now();
    if (remaining <= std::chrono::nanoseconds::zero())
        return reject<tl::expected<CameraFrameSet, OpFailureType>>(CameraError::kTimeout);
    auto frameSet = stream->read(remaining);
    if (!frameSet) {
        auto reason = frameSet.error().getIf<TransportError>();
        if (reason && *reason == TransportError::kTimeout)
            return reject<tl::expected<CameraFrameSet, OpFailureType>>(CameraError::kTimeout);
        return tl::make_unexpected(OpFailureType(reason ? *reason : TransportError::kUnknown, frameSet.error().code(),
                                                 frameSet.error().message()));
    }
    return std::move(*frameSet);
}

tl::expected<StreamProfile, CameraService::OpFailureType> CameraServant::queryStreamProfile(
    std::string_view cameraId, std::string_view streamId) const {
    if (auto problem = checkCameraId(cameraId, this->cameraId()))
        return tl::make_unexpected(*problem);
    const size_t stream = state_->indexOf(streamId);
    if (stream == state_->streamCount())
        return reject<tl::expected<StreamProfile, OpFailureType>>(CameraError::kStreamNotFound);
    std::lock_guard<std::mutex> lock(state_->stateMutex);
    return state_->profiles[stream];
}

CameraResult CameraServant::setStreamProfile(std::string_view cameraId, std::string_view streamId,
                                             const StreamProfile& profile) {
    if (auto problem = checkCameraId(cameraId, this->cameraId()))
        return tl::make_unexpected(*problem);
    if (profile.widthPx == 0 || profile.heightPx == 0 || !std::isfinite(profile.frameRateHz) ||
        profile.frameRateHz <= 0.0 || profile.encoding.empty())
        return reject<CameraResult>(CameraError::kInvalidParameters);
    auto& state = *state_;
    const size_t stream = state.indexOf(streamId);
    if (stream == state.streamCount())
        return reject<CameraResult>(CameraError::kStreamNotFound);

    bool supported = false;
    for (const auto& candidate : state.description.streams[stream].descriptor.supportedProfiles) {
        if (detail::sameProfile(candidate, profile)) {
            supported = true;
            break;
        }
    }
    if (!supported)
        return reject<CameraResult>(CameraError::kUnsupportedProfile);

    detail::OrderedPublisher::FlushOnExit flush(state.publisher);
    std::lock_guard<std::mutex> apply(state.applyMutex);
    {
        std::lock_guard<std::mutex> lock(state.stateMutex);
        if (state.state == CameraState::kFaulted)
            return reject<CameraResult>(CameraError::kHardwareFault);
        if ((state.active & state.couplingMasks[stream]) != 0)
            return reject<CameraResult>(CameraError::kStreamInUse);
    }
    auto result = hook(state.publisher, [&] { return applyStreamProfile(state.streamIdsInline[stream], profile); });
    if (!result)
        return reject<CameraResult>(result.error());
    std::lock_guard<std::mutex> lock(state.stateMutex);
    state.profiles[stream] = profile;
    return {};
}

tl::expected<Loan<CameraFrame>, CameraService::FailureType> CameraServant::loanFrame(std::string_view streamId,
                                                                                     uint64_t bytes) {
    auto& state = *state_;
    const size_t stream = state.indexOf(streamId);
    if (stream == state.streamCount())
        return failure(TransportError::kPeerFault);
    if (bytes == 0 || bytes > state.description.streams[stream].maxFrameBytes)
        return failure(TransportError::kProtocol);
    if ((state.framesAccepted.load(std::memory_order_acquire) & bit(stream)) == 0)
        return failure(TransportError::kProtocol);
    auto port = std::atomic_load(&state.port);
    if (!port)
        return failure(TransportError::kDisconnected);
    auto loan = port->loanFrame(stream, bytes);
    if (!loan)
        return tl::make_unexpected(loan.error());
    const uint64_t rev = state.activeCalibrationRevision.load(std::memory_order_acquire);
    if (rev > 0)
        (*loan)->calibrationRevision = rev;
    else
        (*loan)->calibrationRevision.reset();
    return loan;
}

tl::expected<void, CameraService::FailureType> CameraServant::writeFrame(Loan<CameraFrame>&& frame,
                                                                         uint64_t hardwareSyncGroup) {
    Loan<CameraFrame> consumed(std::move(frame));
    auto port = std::atomic_load(&state_->port);
    if (!port)
        return failure(TransportError::kDisconnected);
    const auto stream = port->streamOf(consumed);
    if (!stream)
        return failure(TransportError::kProtocol);
    if ((state_->framesAccepted.load(std::memory_order_acquire) & bit(*stream)) == 0)
        return failure(TransportError::kProtocol);
    consumed->cameraId = state_->cameraIdInline;
    consumed->streamId = state_->streamIdsInline[*stream];
    if (consumed->frameId.empty())
        consumed->frameId = state_->frameIdsInline[*stream];
    if (consumed->sequence == 0)
        consumed->sequence = state_->nextSequences[*stream].fetch_add(1, std::memory_order_relaxed);
    if (consumed->sampledAt == Uptime{})
        consumed->sampledAt = uptimeNow();
    detail::CameraFrameBinder::setSyncGroupId(*consumed, hardwareSyncGroup);
    if (!consumed->valid())
        return failure(TransportError::kProtocol);
    return port->writeFrame(std::move(consumed));
}

tl::expected<void, CameraService::FailureType> CameraServant::writeFault() {
    auto& state = *state_;
    detail::OrderedPublisher::FlushOnExit flush(state.publisher);
    std::lock_guard<std::mutex> lock(state.stateMutex);
    state.state = CameraState::kFaulted;
    state.active = 0;
    state.framesAccepted.store(0, std::memory_order_release);
    state.publishStatus();
    return {};
}

tl::expected<void, CameraService::FailureType> CameraServant::writeRecovered() {
    auto& state = *state_;
    detail::OrderedPublisher::FlushOnExit flush(state.publisher);
    std::lock_guard<std::mutex> apply(state.applyMutex);
    uint32_t desired = 0;
    {
        std::lock_guard<std::mutex> lock(state.stateMutex);
        if (state.state != CameraState::kFaulted)
            return {};
        state.state = CameraState::kStandby;
        state.active = 0;
        state.framesAccepted.store(0, std::memory_order_release);
        desired = state.desiredMaskLocked(std::chrono::steady_clock::now());
        if (desired == 0) {
            state.publishStatus();
            return {};
        }
    }
    if (auto ok = state.reconcileLocked(false); !ok) {
        std::lock_guard<std::mutex> lock(state.stateMutex);
        state.state = CameraState::kFaulted;
        state.active = 0;
        state.framesAccepted.store(0, std::memory_order_release);
        state.publishStatus();
    }
    return {};
}

tl::expected<void, CameraService::FailureType> CameraServant::writeCalibration(
    tl::optional<CameraCalibration> calibration) {
    if (calibration) {
        if (!detail::validCalibrationData(*calibration))
            return failure(TransportError::kProtocol);
        if (calibration->calibratedAt == WallTimestamp{})
            calibration->calibratedAt = wallClockNow();
    }
    auto& state = *state_;
    detail::OrderedPublisher::FlushOnExit flush(state.publisher);
    std::lock_guard<std::mutex> lock(state.stateMutex);
    if (calibration) {
        if (calibration->revision == 0)
            calibration->revision = state.nextCalibrationRevision++;
        else
            state.nextCalibrationRevision = std::max(state.nextCalibrationRevision, calibration->revision + 1);
        state.activeCalibrationRevision.store(calibration->revision, std::memory_order_release);
    } else {
        state.activeCalibrationRevision.store(0, std::memory_order_release);
    }
    state.calibration = std::move(calibration);
    state.publishCalibration();
    return {};
}

namespace detail {

bool ServantAccess::attached(const CameraServant& servant) noexcept {
    return std::atomic_load(&servant.state_->port) != nullptr;
}

bool ServantAccess::attach(CameraServant& servant, std::shared_ptr<CameraServantPort> port) {
    auto& state = *servant.state_;
    OrderedPublisher::FlushOnExit flush(state.publisher);
    std::lock_guard<std::mutex> lock(state.stateMutex);
    std::shared_ptr<CameraServantPort> none;
    if (!std::atomic_compare_exchange_strong(&state.port, &none, port))
        return false;
    state.publisher.enqueue([port, status = state.status(), calibration = state.calibration] {
        (void)port->writeStatus(status);
        (void)port->writeCalibration(calibration);
    });
    return true;
}

void ServantAccess::detach(CameraServant& servant, const CameraServantPort& port) noexcept {
    auto& state = *servant.state_;
    std::lock_guard<std::mutex> lock(state.stateMutex);
    auto current = std::atomic_load(&state.port);
    if (current.get() == &port)
        (void)std::atomic_compare_exchange_strong(&state.port, &current, std::shared_ptr<CameraServantPort>{});
}

tl::expected<uint64_t, CameraError> ServantAccess::upsertCameraLease(CameraServant& servant, uint64_t clientSessionId,
                                                                     uint64_t requestId,
                                                                     gsl::span<const std::string_view> streamIds,
                                                                     std::chrono::nanoseconds ttl) {
    return servant.state_->upsertRemoteLease(clientSessionId, requestId, streamIds, ttl);
}

void ServantAccess::expireCameraLeases(CameraServant& servant) noexcept {
    servant.state_->expireRemoteLeases();
}

} // namespace detail
} // namespace rosa::hardware::direct
