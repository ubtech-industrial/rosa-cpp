#include "CameraServiceDirectAdapter.h"

#include <async++.h>

#include <algorithm>
#include <string>
#include <utility>
#include <vector>

#include "CameraCalibrationMapping.h"
#include "rosa/ActivationHandle.h"
#include "rosa/EventSink.h"
#include "rosa/hardware/detail/StatePublisher.h"

namespace rosa::hardware::detail {
namespace {

using TransportError = ::rosa::remote::TransportError;
using TransportFailure = ::rosa::ErrorInfo<TransportError>;
using OpError = ::rosa::ErrorSet<::rosa::hardware::CameraError, TransportError>;
using OpFailure = ::rosa::ErrorInfo<OpError>;

OpFailure widenTransport(const TransportFailure& failure) {
    const auto reason = failure.getIf<TransportError>();
    return OpFailure(reason ? *reason : TransportError::kUnknown, failure.code(), failure.message());
}

OpFailure mapCameraFailure(const ::rosa::hardware::direct::CameraOpFailure& failure) {
    if (const auto reason = failure.getIf<::rosa::hardware::direct::CameraError>())
        return OpFailure(static_cast<::rosa::hardware::CameraError>(*reason), failure.code(), failure.message());
    const auto transport = failure.getIf<TransportError>();
    return OpFailure(transport ? *transport : TransportError::kUnknown, failure.code(), failure.message());
}

std::vector<std::string_view> viewsOf(const std::vector<std::string>& values) {
    return {values.begin(), values.end()};
}

::rosa::hardware::StreamProfile mapProfile(const ::rosa::hardware::direct::StreamProfile& profile) {
    ::rosa::hardware::StreamProfile mapped;
    mapped.widthPx = profile.widthPx;
    mapped.heightPx = profile.heightPx;
    mapped.frameRateHz = profile.frameRateHz;
    mapped.encoding = profile.encoding;
    if (profile.depthRangeMode)
        mapped.depthRangeMode = static_cast<::rosa::hardware::DepthRangeMode>(*profile.depthRangeMode);
    return mapped;
}

::rosa::hardware::direct::StreamProfile toDirectProfile(const ::rosa::hardware::StreamProfile& profile) {
    ::rosa::hardware::direct::StreamProfile mapped;
    mapped.widthPx = profile.widthPx;
    mapped.heightPx = profile.heightPx;
    mapped.frameRateHz = profile.frameRateHz;
    mapped.encoding = profile.encoding;
    if (profile.depthRangeMode)
        mapped.depthRangeMode = static_cast<::rosa::hardware::direct::DepthRangeMode>(*profile.depthRangeMode);
    return mapped;
}

::rosa::hardware::CameraDescriptor mapDescriptor(const ::rosa::hardware::direct::CameraDescriptor& desc) {
    ::rosa::hardware::CameraDescriptor mapped;
    mapped.cameraId = desc.cameraId;
    mapped.mountingFrameId = desc.mountingFrameId;
    mapped.vendor = desc.vendor;
    mapped.model = desc.model;
    mapped.supportsHardwareSync = desc.supportsHardwareSync;
    mapped.supportedStreams.reserve(desc.supportedStreams.size());
    for (const auto& s : desc.supportedStreams) {
        ::rosa::hardware::StreamDescriptor sd;
        sd.streamId = s.streamId;
        sd.modality = static_cast<::rosa::hardware::StreamModality>(s.modality);
        sd.viewpoint = static_cast<::rosa::hardware::Viewpoint>(s.viewpoint);
        sd.opticalFrameId = s.opticalFrameId;
        sd.supportedProfiles.reserve(s.supportedProfiles.size());
        for (const auto& p : s.supportedProfiles)
            sd.supportedProfiles.push_back(mapProfile(p));
        sd.depthRanges.reserve(s.depthRanges.size());
        for (const auto& r : s.depthRanges) {
            ::rosa::hardware::DepthRange dr;
            if (r.mode)
                dr.mode = static_cast<::rosa::hardware::DepthRangeMode>(*r.mode);
            dr.minDepthMeter = r.minDepthMeter;
            dr.maxDepthMeter = r.maxDepthMeter;
            sd.depthRanges.push_back(dr);
        }
        mapped.supportedStreams.push_back(std::move(sd));
    }
    return mapped;
}

::rosa::hardware::CameraStatus mapStatus(const ::rosa::hardware::direct::CameraStatus& status) {
    ::rosa::hardware::CameraStatus mapped;
    mapped.cameraId = status.cameraId;
    mapped.sampledAt = ::rosa::Uptime(std::max<int64_t>(0, status.sampledAt.time_since_epoch().count()));
    mapped.state = static_cast<::rosa::hardware::CameraState>(status.state);
    mapped.activeStreams = status.activeStreams;
    return mapped;
}

::tl::optional<::rosa::hardware::CameraCalibration> mapOptCalibration(
    const ::tl::optional<::rosa::hardware::direct::CameraCalibration>& cal) {
    if (!cal)
        return ::tl::nullopt;
    return toDomain(*cal);
}

::rosa::hardware::CameraFrame mapFrame(const ::rosa::hardware::direct::CameraFrame& frame) {
    ::rosa::hardware::CameraFrame mapped;
    mapped.cameraId = std::string(frame.cameraId.view());
    mapped.streamId = std::string(frame.streamId.view());
    mapped.frameId = std::string(frame.frameId.view());
    mapped.sequence = frame.sequence;
    mapped.sampledAt = ::rosa::Uptime(std::max<int64_t>(0, frame.sampledAt.time_since_epoch().count()));
    mapped.calibrationRevision = frame.calibrationRevision.toOptional();
    mapped.image.widthPx = frame.widthPx;
    mapped.image.heightPx = frame.heightPx;
    mapped.image.encoding = std::string(frame.encoding.view());
    mapped.image.rowStrideBytes = frame.rowStrideBytes;
    mapped.image.data.assign(frame.data().begin(), frame.data().end());
    return mapped;
}

::rosa::hardware::CameraFrameSet mapFrameSet(const ::rosa::hardware::direct::CameraFrameSet& set) {
    ::rosa::hardware::CameraFrameSet mapped;
    mapped.hardwareSynced = set.hardwareSynced;
    mapped.frames.reserve(set.frames.size());
    for (const auto& lease : set.frames)
        mapped.frames.push_back(mapFrame(*lease));
    return mapped;
}

template <typename DirectValue, typename PublicValue, typename Mapper>
::rosa::StateView<PublicValue, OpError> mapView(
    ::tl::expected<::rosa::StateView<DirectValue, TransportError>, ::rosa::hardware::direct::CameraOpFailure>
        directView,
    Mapper map) {
    using Snapshot = ::rosa::StateSnapshot<PublicValue, OpError>;
    struct State {
        ::rosa::hardware::detail::StatePublisher<PublicValue, OpError> source;
        ::rosa::StateView<DirectValue, TransportError> direct;
        ::rosa::Subscription subscription;
    };
    auto state = std::make_shared<State>();
    if (!directView) {
        state->source.invalidate(mapCameraFailure(directView.error()));
        return state->source.view(state);
    }
    state->direct = std::move(*directView);
    state->subscription = state->direct.subscribe(
        [weak = std::weak_ptr<State>(state), map](const auto& snapshot) {
            if (auto active = weak.lock()) {
                if (snapshot.isCurrent())
                    active->source.publish(Snapshot::current(map(snapshot.current())));
                else if (snapshot.isStale())
                    active->source.publish(
                        Snapshot::stale(map(snapshot.stale().lastValue()), widenTransport(snapshot.stale().fault())));
                else
                    active->source.publish(Snapshot::faulted(widenTransport(snapshot.faulted().fault())));
            }
        },
        [weak = std::weak_ptr<State>(state)] {
            if (auto active = weak.lock())
                active->source.close();
        });
    return state->source.view(state);
}

} // namespace

CameraServiceDirectAdapter::CameraServiceDirectAdapter(
    std::vector<std::shared_ptr<::rosa::hardware::direct::CameraService>> servants)
    : servants_(std::move(servants)) {
    for (const auto& servant : servants_) {
        if (!servant)
            continue;
        auto descriptors = servant->listDescriptors();
        if (!descriptors)
            continue;
        for (const auto& desc : *descriptors)
            servantById_.emplace(desc.cameraId, servant);
    }
}

CameraServiceDirectAdapter::~CameraServiceDirectAdapter() = default;

std::shared_ptr<::rosa::hardware::direct::CameraService> CameraServiceDirectAdapter::servantFor(
    const std::string& cameraId) const {
    const auto it = servantById_.find(cameraId);
    return it == servantById_.end() ? nullptr : it->second;
}

::async::task<::tl::expected<std::vector<::rosa::hardware::CameraDescriptor>, TransportFailure>>
CameraServiceDirectAdapter::listDescriptors() const {
    using Result = ::tl::expected<std::vector<::rosa::hardware::CameraDescriptor>, TransportFailure>;
    std::vector<::rosa::hardware::CameraDescriptor> cameras;
    for (const auto& servant : servants_) {
        if (!servant)
            continue;
        auto result = servant->listDescriptors();
        if (!result)
            return ::async::make_task(Result(::tl::make_unexpected(result.error())));
        for (const auto& info : *result)
            cameras.push_back(mapDescriptor(info));
    }
    return ::async::make_task(Result(std::move(cameras)));
}

::async::task<::tl::expected<::tl::optional<::rosa::hardware::CameraDescriptor>, TransportFailure>>
CameraServiceDirectAdapter::queryDescriptor(::rosa::hardware::CameraId cameraId) const {
    using Result = ::tl::expected<::tl::optional<::rosa::hardware::CameraDescriptor>, TransportFailure>;
    const auto servant = servantFor(cameraId);
    if (!servant)
        return ::async::make_task(Result(::tl::optional<::rosa::hardware::CameraDescriptor>{}));
    auto result = servant->queryDescriptor(cameraId);
    if (!result)
        return ::async::make_task(Result(::tl::make_unexpected(result.error())));
    ::tl::optional<::rosa::hardware::CameraDescriptor> mapped;
    if (*result)
        mapped = mapDescriptor(**result);
    return ::async::make_task(Result(std::move(mapped)));
}

::rosa::StateView<::rosa::hardware::CameraStatus, OpError> CameraServiceDirectAdapter::observeStatus(
    ::rosa::hardware::CameraId cameraId) const {
    const auto servant = servantFor(cameraId);
    return mapView<::rosa::hardware::direct::CameraStatus, ::rosa::hardware::CameraStatus>(
        servant ? servant->observeStatus(cameraId)
                : ::tl::make_unexpected(::rosa::hardware::direct::CameraOpFailure(
                      ::rosa::hardware::direct::CameraError::kCameraNotFound)),
        mapStatus);
}

::rosa::StateView<::tl::optional<::rosa::hardware::CameraCalibration>, OpError>
CameraServiceDirectAdapter::observeCalibration(::rosa::hardware::CameraId cameraId) const {
    const auto servant = servantFor(cameraId);
    return mapView<::tl::optional<::rosa::hardware::direct::CameraCalibration>,
                   ::tl::optional<::rosa::hardware::CameraCalibration>>(
        servant ? servant->observeCalibration(cameraId)
                : ::tl::make_unexpected(::rosa::hardware::direct::CameraOpFailure(
                      ::rosa::hardware::direct::CameraError::kCameraNotFound)),
        mapOptCalibration);
}

::rosa::EventStream<::rosa::hardware::CameraFrameSet, OpError> CameraServiceDirectAdapter::observeFrames(
    ::rosa::hardware::CameraId cameraId, std::vector<::rosa::hardware::StreamId> streamIds) const {
    const auto servant = servantFor(cameraId);
    if (!servant) {
        return ::rosa::EventStream<::rosa::hardware::CameraFrameSet, OpError>::fromSource(
            [](::rosa::EventSink<::rosa::hardware::CameraFrameSet, OpError> sink) {
                sink.emitFault(OpFailure(::rosa::hardware::CameraError::kCameraNotFound));
                sink.complete();
                return ::rosa::ActivationHandle{};
            });
    }
    return ::rosa::EventStream<::rosa::hardware::CameraFrameSet, OpError>::fromSource(
        [servant, cameraId = std::move(cameraId),
         streamIds = std::move(streamIds)](::rosa::EventSink<::rosa::hardware::CameraFrameSet, OpError> sink) {
            auto stream = servant->observeFrames(cameraId, viewsOf(streamIds));
            if (!stream) {
                sink.emitFault(mapCameraFailure(stream.error()));
                sink.complete();
                return ::rosa::ActivationHandle{};
            }
            struct ActiveStream {
                ::rosa::hardware::direct::CameraFrameStream stream;
                ::rosa::hardware::direct::Listener listener;
                ~ActiveStream() {
                    listener.cancel();
                    stream.close();
                }
            };
            auto active = std::make_shared<ActiveStream>();
            active->stream = std::move(*stream);
            auto listened = active->stream.listen(
                [sink](::rosa::hardware::direct::CameraFrameSet set) { sink.emit(mapFrameSet(set)); },
                [sink](const TransportFailure& error) { sink.emitFault(widenTransport(error)); });
            if (!listened) {
                sink.emitFault(widenTransport(listened.error()));
                sink.complete();
                return ::rosa::ActivationHandle{};
            }
            active->listener = std::move(*listened);
            return ::rosa::ActivationHandle([active = std::move(active)]() mutable {
                active->listener.cancel();
                active->stream.close();
                active.reset();
            });
        });
}

::async::task<::tl::expected<::rosa::hardware::CameraFrameSet, OpFailure>> CameraServiceDirectAdapter::captureFrames(
    ::rosa::hardware::CameraId cameraId, std::vector<::rosa::hardware::StreamId> streamIds,
    ::tl::optional<std::chrono::nanoseconds> timeout) const {
    using Result = ::tl::expected<::rosa::hardware::CameraFrameSet, OpFailure>;
    const auto servant = servantFor(cameraId);
    if (!servant)
        return ::async::make_task(
            Result(::tl::make_unexpected(OpFailure(::rosa::hardware::CameraError::kCameraNotFound))));
    auto result = servant->captureFrames(cameraId, viewsOf(streamIds), timeout);
    if (!result)
        return ::async::make_task(Result(::tl::make_unexpected(mapCameraFailure(result.error()))));
    return ::async::make_task(Result(mapFrameSet(*result)));
}

::async::task<::tl::expected<::rosa::hardware::StreamProfile, OpFailure>>
CameraServiceDirectAdapter::queryStreamProfile(::rosa::hardware::CameraStreamKey streamKey) const {
    using Result = ::tl::expected<::rosa::hardware::StreamProfile, OpFailure>;
    const auto servant = servantFor(streamKey.cameraId);
    if (!servant)
        return ::async::make_task(
            Result(::tl::make_unexpected(OpFailure(::rosa::hardware::CameraError::kCameraNotFound))));
    auto result = servant->queryStreamProfile(streamKey.cameraId, streamKey.streamId);
    if (!result)
        return ::async::make_task(Result(::tl::make_unexpected(mapCameraFailure(result.error()))));
    return ::async::make_task(Result(mapProfile(*result)));
}

::async::task<::tl::expected<void, OpFailure>> CameraServiceDirectAdapter::setStreamProfile(
    ::rosa::hardware::CameraStreamKey streamKey, ::rosa::hardware::StreamProfile profile) {
    using Result = ::tl::expected<void, OpFailure>;
    const auto servant = servantFor(streamKey.cameraId);
    if (!servant)
        return ::async::make_task(
            Result(::tl::make_unexpected(OpFailure(::rosa::hardware::CameraError::kCameraNotFound))));
    auto result = servant->setStreamProfile(streamKey.cameraId, streamKey.streamId, toDirectProfile(profile));
    if (!result)
        return ::async::make_task(Result(::tl::make_unexpected(mapCameraFailure(result.error()))));
    return ::async::make_task(Result{});
}

} // namespace rosa::hardware::detail
