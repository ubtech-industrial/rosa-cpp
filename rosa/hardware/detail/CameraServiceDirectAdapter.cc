#include "CameraServiceDirectAdapter.h"

#include <async++.h>

#include <string>
#include <type_traits>
#include <unordered_set>
#include <utility>
#include <vector>

#include "CameraCalibrationMapping.h"

namespace rosa::hardware::detail {
namespace {

rosa::TransportError transportError(const rosa::Failure<rosa::TransportError>& failure) {
    if (const auto value = failure.getIf<rosa::TransportError>()) {
        return value->get();
    }
    return rosa::TransportError::kUnknown;
}

std::vector<std::string_view> viewsOf(const std::vector<std::string>& values) {
    return {values.begin(), values.end()};
}

rosa::hardware::CameraDeviceInfo mapDeviceInfo(const rosa::hardware::direct::CameraDeviceInfo& info) {
    rosa::hardware::CameraDeviceInfo mapped;
    mapped.cameraId = info.cameraId;
    mapped.type = static_cast<rosa::hardware::CameraType>(info.type);
    if (info.vendor) {
        mapped.vendor = *info.vendor;
    }
    if (info.model) {
        mapped.model = *info.model;
    }
    for (const auto& stream : info.supportedStreams) {
        mapped.supportedStreams.push_back({stream.streamId, static_cast<rosa::hardware::StreamType>(stream.type),
                                           static_cast<rosa::hardware::Viewpoint>(stream.viewpoint)});
    }
    return mapped;
}

rosa::hardware::CameraFrame mapFrame(const rosa::hardware::direct::CameraFrame& frame) {
    rosa::hardware::CameraFrame mapped;
    mapped.streamId = frame.streamId.view();
    mapped.frameId = frame.frameId.view();
    mapped.timestamp = frame.timestamp;
    mapped.height = frame.height;
    mapped.width = frame.width;
    mapped.encoding = frame.encoding.view();
    mapped.isBigEndian = frame.isBigEndian;
    mapped.step = frame.step;
    mapped.data.assign(frame.data().begin(), frame.data().end());
    return mapped;
}

rosa::hardware::StreamProfile mapProfile(const rosa::hardware::direct::StreamProfile& profile) {
    rosa::hardware::StreamProfile mapped;
    mapped.streamId = profile.streamId;
    mapped.type = static_cast<rosa::hardware::StreamType>(profile.type);
    mapped.viewpoint = static_cast<rosa::hardware::Viewpoint>(profile.viewpoint);
    mapped.width = profile.width;
    mapped.height = profile.height;
    mapped.frameRate = profile.frameRate;
    mapped.encoding = profile.encoding;
    return mapped;
}

rosa::hardware::StreamSettings mapSettings(const rosa::hardware::direct::StreamSettings& settings) {
    rosa::hardware::StreamSettings mapped;
    mapped.streamId = settings.streamId;
    mapped.autoExposure = settings.autoExposure;
    mapped.exposureTimeUs = settings.exposureTimeUs;
    mapped.gain = settings.gain;
    mapped.autoWhiteBalance = settings.autoWhiteBalance;
    mapped.whiteBalanceTemperature = settings.whiteBalanceTemperature;
    return mapped;
}

rosa::hardware::CameraStatus mapStatus(const rosa::hardware::direct::CameraStatus& status) {
    rosa::hardware::CameraStatus mapped;
    mapped.cameraId = status.cameraId;
    mapped.timestamp = status.timestamp;
    mapped.state = static_cast<rosa::hardware::CameraState>(status.state);
    mapped.activeStreams = status.activeStreams;
    return mapped;
}

rosa::hardware::CameraCalibration mapCalibration(const rosa::hardware::direct::CameraCalibration& calibration) {
    return toDomain(calibration);
}

rosa::hardware::direct::StreamProfile toDirect(const rosa::hardware::StreamProfile& profile) {
    return {profile.streamId,
            static_cast<rosa::hardware::direct::StreamType>(profile.type),
            static_cast<rosa::hardware::direct::Viewpoint>(profile.viewpoint),
            profile.width,
            profile.height,
            profile.frameRate,
            profile.encoding};
}

rosa::hardware::direct::StreamSettings toDirect(const rosa::hardware::StreamSettings& settings) {
    return {settings.streamId, settings.autoExposure,     settings.exposureTimeUs,
            settings.gain,     settings.autoWhiteBalance, settings.whiteBalanceTemperature};
}

template <typename DomainReason, typename DirectReason>
rosa::Failure<DomainReason, rosa::TransportError> mapFailure(
    const rosa::Failure<DirectReason, rosa::TransportError>& failure) {
    if (const auto reason = failure.template getIf<DirectReason>())
        return rosa::Failure<DomainReason, rosa::TransportError>(static_cast<DomainReason>(reason->get()),
                                                                 failure.code(), failure.message());
    const auto transport = failure.template getIf<rosa::TransportError>();
    return rosa::Failure<DomainReason, rosa::TransportError>(
        transport ? transport->get() : rosa::TransportError::kUnknown, failure.code(), failure.message());
}

template <typename DirectValue, typename PublicValue, typename Mapper>
rosa::StateView<PublicValue, rosa::Issue<rosa::TransportError>> mapView(
    ::tl::expected<rosa::StateView<DirectValue, rosa::Issue<rosa::TransportError>>, rosa::Failure<rosa::TransportError>>
        directView,
    Mapper map) {
    using Issue = rosa::Issue<rosa::TransportError>;
    using Snapshot = rosa::StateSnapshot<PublicValue, Issue>;
    struct State {
        rosa::detail::RemoteStateSource<PublicValue, Issue> source;
        rosa::StateView<DirectValue, Issue> direct;
        rosa::Subscription subscription;
    };
    auto state = ::std::make_shared<State>();
    if (!directView) {
        const auto reason = directView.error().template getIf<rosa::TransportError>();
        state->source.publish(Snapshot::unavailable(Issue(reason ? reason->get() : rosa::TransportError::kUnknown,
                                                          directView.error().code(), directView.error().message())),
                              state->source.session());
        return state->source.view(state);
    }
    state->direct = ::std::move(*directView);
    state->subscription = state->direct.observe(
        [weak = ::std::weak_ptr<State>(state), map](const auto& snapshot) {
            if (auto active = weak.lock()) {
                if (snapshot.isCurrent())
                    active->source.publish(Snapshot::current(map(snapshot.current())), active->source.session());
                else if (snapshot.isStale())
                    active->source.publish(
                        Snapshot::stale(map(snapshot.staleValue().last()), snapshot.staleValue().issue),
                        active->source.session());
                else
                    active->source.publish(Snapshot::unavailable(snapshot.unavailableValue().issue),
                                           active->source.session());
            }
        },
        [weak = ::std::weak_ptr<State>(state)] {
            if (auto active = weak.lock())
                active->source.close();
        });
    return state->source.view(state);
}

} // namespace

CameraServiceDirectAdapter::CameraServiceDirectAdapter(
    std::vector<std::shared_ptr<rosa::hardware::direct::CameraService>> servants)
    : servants_(std::move(servants)) {
    for (const auto& servant : servants_) {
        if (!servant) {
            continue;
        }
        auto ids = servant->listCameraIds();
        if (!ids)
            continue;
        for (const auto& id : *ids) {
            servantById_.emplace(id, servant);
        }
    }
}

CameraServiceDirectAdapter::~CameraServiceDirectAdapter() = default;

std::shared_ptr<rosa::hardware::direct::CameraService> CameraServiceDirectAdapter::servantFor(
    const std::string& cameraId) const {
    const auto it = servantById_.find(cameraId);
    return it == servantById_.end() ? nullptr : it->second;
}

::async::task<::tl::expected<std::vector<rosa::hardware::CameraDeviceInfo>, rosa::Failure<rosa::TransportError>>>
CameraServiceDirectAdapter::listCameras() {
    std::vector<rosa::hardware::CameraDeviceInfo> cameras;
    for (const auto& servant : servants_) {
        if (!servant) {
            continue;
        }
        auto result = servant->listCameras();
        if (!result) {
            return ::async::make_task(
                ::tl::expected<std::vector<rosa::hardware::CameraDeviceInfo>, rosa::Failure<rosa::TransportError>>(
                    tl::unexpected(rosa::Failure<rosa::TransportError>{transportError(result.error())})));
        }
        for (const auto& info : *result) {
            cameras.push_back(mapDeviceInfo(info));
        }
    }
    return ::async::make_task(
        ::tl::expected<std::vector<rosa::hardware::CameraDeviceInfo>, rosa::Failure<rosa::TransportError>>(
            std::move(cameras)));
}

::async::task<::tl::expected<std::vector<std::string>, rosa::Failure<rosa::TransportError>>>
CameraServiceDirectAdapter::listCameraIds() {
    std::vector<std::string> ids;
    for (const auto& servant : servants_) {
        if (servant) {
            auto listed = servant->listCameraIds();
            if (!listed)
                return ::async::make_task(::tl::expected<std::vector<std::string>, rosa::Failure<rosa::TransportError>>(
                    ::tl::make_unexpected(listed.error())));
            ids.insert(ids.end(), listed->begin(), listed->end());
        }
    }
    return ::async::make_task(
        ::tl::expected<std::vector<std::string>, rosa::Failure<rosa::TransportError>>(std::move(ids)));
}

::async::task<::tl::expected<::tl::optional<rosa::hardware::CameraDeviceInfo>, rosa::Failure<rosa::TransportError>>>
CameraServiceDirectAdapter::getDeviceInfo(std::string cameraId) {
    const auto servant = servantFor(cameraId);
    if (!servant) {
        return ::async::make_task(
            ::tl::expected<::tl::optional<rosa::hardware::CameraDeviceInfo>, rosa::Failure<rosa::TransportError>>{});
    }
    auto result = servant->getDeviceInfo(cameraId);
    if (!result) {
        return ::async::make_task(
            ::tl::expected<::tl::optional<rosa::hardware::CameraDeviceInfo>, rosa::Failure<rosa::TransportError>>(
                tl::unexpected(rosa::Failure<rosa::TransportError>{transportError(result.error())})));
    }
    ::tl::optional<rosa::hardware::CameraDeviceInfo> mapped;
    if (*result) {
        mapped = mapDeviceInfo(**result);
    }
    return ::async::make_task(
        ::tl::expected<::tl::optional<rosa::hardware::CameraDeviceInfo>, rosa::Failure<rosa::TransportError>>(
            std::move(mapped)));
}

::async::task<::tl::expected<void, rosa::Failure<rosa::hardware::CameraControlError, rosa::TransportError>>>
CameraServiceDirectAdapter::open(std::string cameraId) {
    const auto servant = servantFor(cameraId);
    if (!servant) {
        return ::async::make_task(
            ::tl::expected<void, rosa::Failure<rosa::hardware::CameraControlError, rosa::TransportError>>(
                tl::unexpected(rosa::Failure<rosa::hardware::CameraControlError, rosa::TransportError>{
                    rosa::hardware::CameraControlError::kDeviceNotFound})));
    }
    auto result = servant->open(cameraId);
    if (!result) {
        return ::async::make_task(
            ::tl::expected<void, rosa::Failure<rosa::hardware::CameraControlError, rosa::TransportError>>(
                tl::unexpected(
                    mapFailure<rosa::hardware::CameraControlError, rosa::hardware::direct::CameraControlError>(
                        result.error()))));
    }
    return ::async::make_task(
        ::tl::expected<void, rosa::Failure<rosa::hardware::CameraControlError, rosa::TransportError>>{});
}

::async::task<::tl::expected<void, rosa::Failure<rosa::TransportError>>> CameraServiceDirectAdapter::close(
    std::string cameraId) {
    const auto servant = servantFor(cameraId);
    if (!servant) {
        return ::async::make_task(::tl::expected<void, rosa::Failure<rosa::TransportError>>{});
    }
    auto result = servant->close(cameraId);
    if (!result) {
        return ::async::make_task(::tl::expected<void, rosa::Failure<rosa::TransportError>>(
            tl::unexpected(rosa::Failure<rosa::TransportError>{transportError(result.error())})));
    }
    return ::async::make_task(::tl::expected<void, rosa::Failure<rosa::TransportError>>{});
}

rosa::StateView<rosa::hardware::CameraStatus, rosa::Issue<rosa::TransportError>>
CameraServiceDirectAdapter::observeStatus(std::string cameraId) {
    const auto servant = servantFor(cameraId);
    return mapView<rosa::hardware::direct::CameraStatus, rosa::hardware::CameraStatus>(
        servant ? servant->observeStatus(cameraId)
                : ::tl::make_unexpected(rosa::Failure<rosa::TransportError>(rosa::TransportError::kNotFound)),
        mapStatus);
}

::async::task<::tl::expected<void, rosa::Failure<rosa::hardware::StreamControlError, rosa::TransportError>>>
CameraServiceDirectAdapter::startStreams(std::string cameraId, std::vector<std::string> streamIds) {
    const auto servant = servantFor(cameraId);
    if (!servant) {
        return ::async::make_task(
            ::tl::expected<void, rosa::Failure<rosa::hardware::StreamControlError, rosa::TransportError>>(
                tl::unexpected(rosa::Failure<rosa::hardware::StreamControlError, rosa::TransportError>{
                    rosa::hardware::StreamControlError::kCameraNotOpen})));
    }
    auto result = servant->startStreams(cameraId, viewsOf(streamIds));
    if (!result) {
        // auto-open 已经启动过该流时，gRPC 客户端的 open + startStreams
        // 组合应视为幂等成功，而不是把 kStreamAlreadyActive 报给调用方。
        if (const auto reason = result.error().getIf<rosa::hardware::direct::StreamControlError>();
            reason && reason->get() == rosa::hardware::direct::StreamControlError::kStreamAlreadyActive) {
            return ::async::make_task(
                ::tl::expected<void, rosa::Failure<rosa::hardware::StreamControlError, rosa::TransportError>>{});
        }
        return ::async::make_task(
            ::tl::expected<void, rosa::Failure<rosa::hardware::StreamControlError, rosa::TransportError>>(
                tl::unexpected(
                    mapFailure<rosa::hardware::StreamControlError, rosa::hardware::direct::StreamControlError>(
                        result.error()))));
    }
    return ::async::make_task(
        ::tl::expected<void, rosa::Failure<rosa::hardware::StreamControlError, rosa::TransportError>>{});
}

::async::task<::tl::expected<void, rosa::Failure<rosa::TransportError>>> CameraServiceDirectAdapter::stopStreams(
    std::string cameraId, std::vector<std::string> streamIds) {
    const auto servant = servantFor(cameraId);
    if (!servant) {
        return ::async::make_task(::tl::expected<void, rosa::Failure<rosa::TransportError>>{});
    }
    auto result = servant->stopStreams(cameraId, viewsOf(streamIds));
    if (!result) {
        return ::async::make_task(::tl::expected<void, rosa::Failure<rosa::TransportError>>(
            tl::unexpected(rosa::Failure<rosa::TransportError>{transportError(result.error())})));
    }
    return ::async::make_task(::tl::expected<void, rosa::Failure<rosa::TransportError>>{});
}

::async::task<::tl::expected<void, rosa::Failure<rosa::TransportError>>> CameraServiceDirectAdapter::stopAllStreams(
    std::string cameraId) {
    const auto servant = servantFor(cameraId);
    if (!servant) {
        return ::async::make_task(::tl::expected<void, rosa::Failure<rosa::TransportError>>{});
    }
    auto result = servant->stopAllStreams(cameraId);
    if (!result) {
        return ::async::make_task(::tl::expected<void, rosa::Failure<rosa::TransportError>>(
            tl::unexpected(rosa::Failure<rosa::TransportError>{transportError(result.error())})));
    }
    return ::async::make_task(::tl::expected<void, rosa::Failure<rosa::TransportError>>{});
}

::async::task<
    ::tl::expected<rosa::hardware::CameraFrame, rosa::Failure<rosa::hardware::CaptureError, rosa::TransportError>>>
CameraServiceDirectAdapter::captureFrame(std::string cameraId, std::string streamId) {
    using Result =
        ::tl::expected<rosa::hardware::CameraFrame, rosa::Failure<rosa::hardware::CaptureError, rosa::TransportError>>;
    const auto servant = servantFor(cameraId);
    if (!servant) {
        return ::async::make_task(
            Result(tl::unexpected(rosa::Failure<rosa::hardware::CaptureError, rosa::TransportError>{
                rosa::hardware::CaptureError::kCameraNotOpen})));
    }
    const std::string_view streams[] = {streamId};
    auto result = servant->captureFrames(cameraId, streams);
    if (!result) {
        return ::async::make_task(Result(tl::unexpected(
            mapFailure<rosa::hardware::CaptureError, rosa::hardware::direct::CaptureError>(result.error()))));
    }
    if (result->empty()) {
        return ::async::make_task(
            Result(tl::unexpected(rosa::Failure<rosa::hardware::CaptureError, rosa::TransportError>{
                rosa::hardware::CaptureError::kTimeout})));
    }
    return ::async::make_task(Result(mapFrame(*result->front())));
}

::async::task<::tl::expected<std::vector<rosa::hardware::CameraFrame>,
                             rosa::Failure<rosa::hardware::CaptureError, rosa::TransportError>>>
CameraServiceDirectAdapter::captureFrames(std::string cameraId, std::vector<std::string> streamIds) {
    const auto servant = servantFor(cameraId);
    if (!servant) {
        return ::async::make_task(::tl::expected<std::vector<rosa::hardware::CameraFrame>,
                                                 rosa::Failure<rosa::hardware::CaptureError, rosa::TransportError>>(
            tl::unexpected(rosa::Failure<rosa::hardware::CaptureError, rosa::TransportError>{
                rosa::hardware::CaptureError::kCameraNotOpen})));
    }
    auto result = servant->captureFrames(cameraId, viewsOf(streamIds));
    if (!result) {
        return ::async::make_task(
            ::tl::expected<std::vector<rosa::hardware::CameraFrame>,
                           rosa::Failure<rosa::hardware::CaptureError, rosa::TransportError>>(tl::unexpected(
                mapFailure<rosa::hardware::CaptureError, rosa::hardware::direct::CaptureError>(result.error()))));
    }
    std::vector<rosa::hardware::CameraFrame> frames;
    frames.reserve(result->size());
    for (const auto& lease : *result) {
        frames.push_back(mapFrame(*lease));
    }
    return ::async::make_task(
        ::tl::expected<std::vector<rosa::hardware::CameraFrame>,
                       rosa::Failure<rosa::hardware::CaptureError, rosa::TransportError>>(std::move(frames)));
}

rosa::EventStream<rosa::hardware::CameraFrame, rosa::Issue<rosa::TransportError>>
CameraServiceDirectAdapter::streamFrames(std::string cameraId, std::string streamId) {
    using Frame = rosa::hardware::CameraFrame;
    using Issue = rosa::Issue<rosa::TransportError>;
    struct State {
        rosa::EventEmitter<Frame, Issue> emitter;
        rosa::direct::Reader<rosa::hardware::direct::CameraFrame> reader;
        rosa::direct::Listener listener;
        ~State() {
            listener.cancel();
        }
    };
    auto state = ::std::make_shared<State>();
    const auto servant = servantFor(cameraId);
    auto reader = servant ? servant->streamFrames(cameraId, streamId)
                          : ::tl::expected<rosa::direct::Reader<rosa::hardware::direct::CameraFrame>,
                                           rosa::Failure<rosa::TransportError>>(::tl::make_unexpected(
                                rosa::Failure<rosa::TransportError>(rosa::TransportError::kNotFound)));
    if (!reader) {
        const auto reason = reader.error().getIf<rosa::TransportError>();
        const Issue error(reason ? reason->get() : rosa::TransportError::kUnknown, reader.error().code(),
                          reader.error().message());
        state->emitter.onSubscribers([weak = ::std::weak_ptr<State>(state), error](::std::size_t count) {
            if (count == 1) {
                if (auto active = weak.lock()) {
                    active->emitter.issue(error);
                    active->emitter.close();
                }
            }
        });
        return state->emitter.stream(state);
    }
    state->reader = ::std::move(*reader);
    auto listener = state->reader.listen(
        [weak = ::std::weak_ptr<State>(state)](rosa::direct::Lease<rosa::hardware::direct::CameraFrame> frame) {
            if (auto active = weak.lock())
                active->emitter.emit(mapFrame(*frame));
        },
        [weak = ::std::weak_ptr<State>(state)](const rosa::Failure<rosa::TransportError>& error) {
            if (auto active = weak.lock()) {
                const auto reason = error.getIf<rosa::TransportError>();
                active->emitter.issue(
                    Issue(reason ? reason->get() : rosa::TransportError::kUnknown, error.code(), error.message()));
            }
        });
    if (listener)
        state->listener = ::std::move(*listener);
    else
        state->emitter.issue(Issue(rosa::TransportError::kUnavailable));
    return state->emitter.stream(state);
}

::async::task<::tl::expected<std::vector<rosa::hardware::StreamProfile>, rosa::Failure<rosa::TransportError>>>
CameraServiceDirectAdapter::listSupportedStreamProfiles(std::string cameraId) {
    const auto servant = servantFor(cameraId);
    if (!servant) {
        return ::async::make_task(
            ::tl::expected<std::vector<rosa::hardware::StreamProfile>, rosa::Failure<rosa::TransportError>>{});
    }
    auto result = servant->listSupportedStreamProfiles(cameraId);
    if (!result) {
        return ::async::make_task(
            ::tl::expected<std::vector<rosa::hardware::StreamProfile>, rosa::Failure<rosa::TransportError>>(
                tl::unexpected(rosa::Failure<rosa::TransportError>{transportError(result.error())})));
    }
    std::vector<rosa::hardware::StreamProfile> profiles;
    for (const auto& profile : *result) {
        profiles.push_back(mapProfile(profile));
    }
    return ::async::make_task(
        ::tl::expected<std::vector<rosa::hardware::StreamProfile>, rosa::Failure<rosa::TransportError>>(
            std::move(profiles)));
}

::async::task<::tl::expected<::tl::optional<rosa::hardware::StreamProfile>, rosa::Failure<rosa::TransportError>>>
CameraServiceDirectAdapter::getStreamProfile(std::string cameraId, std::string streamId) {
    const auto servant = servantFor(cameraId);
    if (!servant) {
        return ::async::make_task(
            ::tl::expected<::tl::optional<rosa::hardware::StreamProfile>, rosa::Failure<rosa::TransportError>>{});
    }
    auto result = servant->getStreamProfile(cameraId, streamId);
    if (!result) {
        return ::async::make_task(
            ::tl::expected<::tl::optional<rosa::hardware::StreamProfile>, rosa::Failure<rosa::TransportError>>(
                tl::unexpected(rosa::Failure<rosa::TransportError>{transportError(result.error())})));
    }
    ::tl::optional<rosa::hardware::StreamProfile> mapped;
    if (*result) {
        mapped = mapProfile(**result);
    }
    return ::async::make_task(
        ::tl::expected<::tl::optional<rosa::hardware::StreamProfile>, rosa::Failure<rosa::TransportError>>(
            std::move(mapped)));
}

::async::task<::tl::expected<void, rosa::Failure<rosa::hardware::StreamProfileError, rosa::TransportError>>>
CameraServiceDirectAdapter::setStreamProfile(std::string cameraId, rosa::hardware::StreamProfile profile) {
    using Failure = rosa::Failure<rosa::hardware::StreamProfileError, rosa::TransportError>;
    using Result = ::tl::expected<void, Failure>;
    const auto servant = servantFor(cameraId);
    if (!servant)
        return ::async::make_task(Result(::tl::make_unexpected(Failure(rosa::TransportError::kNotFound))));
    auto result = servant->setStreamProfile(cameraId, toDirect(profile));
    if (!result)
        return ::async::make_task(Result(::tl::make_unexpected(
            mapFailure<rosa::hardware::StreamProfileError, rosa::hardware::direct::StreamProfileError>(
                result.error()))));
    return ::async::make_task(Result{});
}

rosa::StateView<rosa::hardware::StreamSettings, rosa::Issue<rosa::TransportError>>
CameraServiceDirectAdapter::observeStreamSettings(std::string cameraId, std::string streamId) {
    const auto servant = servantFor(cameraId);
    return mapView<rosa::hardware::direct::StreamSettings, rosa::hardware::StreamSettings>(
        servant ? servant->observeStreamSettings(cameraId, streamId)
                : ::tl::make_unexpected(rosa::Failure<rosa::TransportError>(rosa::TransportError::kNotFound)),
        mapSettings);
}

::async::task<::tl::expected<void, rosa::Failure<rosa::hardware::StreamSettingsError, rosa::TransportError>>>
CameraServiceDirectAdapter::setStreamSettings(std::string cameraId, rosa::hardware::StreamSettings settings) {
    using Failure = rosa::Failure<rosa::hardware::StreamSettingsError, rosa::TransportError>;
    using Result = ::tl::expected<void, Failure>;
    const auto servant = servantFor(cameraId);
    if (!servant)
        return ::async::make_task(Result(::tl::make_unexpected(Failure(rosa::TransportError::kNotFound))));
    auto result = servant->setStreamSettings(cameraId, toDirect(settings));
    if (!result)
        return ::async::make_task(Result(::tl::make_unexpected(
            mapFailure<rosa::hardware::StreamSettingsError, rosa::hardware::direct::StreamSettingsError>(
                result.error()))));
    return ::async::make_task(Result{});
}

::async::task<::tl::expected<std::vector<rosa::hardware::CameraCalibration>, rosa::Failure<rosa::TransportError>>>
CameraServiceDirectAdapter::listCalibrations(std::string cameraId) {
    using Result = ::tl::expected<std::vector<rosa::hardware::CameraCalibration>, rosa::Failure<rosa::TransportError>>;
    const auto servant = servantFor(cameraId);
    if (!servant)
        return ::async::make_task(
            Result(::tl::make_unexpected(rosa::Failure<rosa::TransportError>(rosa::TransportError::kNotFound))));
    auto result = servant->listCalibrations(cameraId);
    if (!result)
        return ::async::make_task(Result(::tl::make_unexpected(result.error())));
    std::vector<rosa::hardware::CameraCalibration> values;
    values.reserve(result->size());
    for (const auto& calibration : *result)
        values.push_back(mapCalibration(calibration));
    return ::async::make_task(Result(::std::move(values)));
}

rosa::StateView<rosa::hardware::CameraCalibration, rosa::Issue<rosa::TransportError>>
CameraServiceDirectAdapter::observeCalibration(std::string cameraId, std::string streamId) {
    const auto servant = servantFor(cameraId);
    return mapView<rosa::hardware::direct::CameraCalibration, rosa::hardware::CameraCalibration>(
        servant ? servant->observeCalibration(cameraId, streamId)
                : ::tl::make_unexpected(rosa::Failure<rosa::TransportError>(rosa::TransportError::kNotFound)),
        mapCalibration);
}

::async::task<::tl::expected<void, rosa::Failure<rosa::hardware::CalibrationError, rosa::TransportError>>>
CameraServiceDirectAdapter::setCalibration(std::string cameraId, rosa::hardware::CameraCalibration calibration) {
    using Failure = rosa::Failure<rosa::hardware::CalibrationError, rosa::TransportError>;
    using Result = ::tl::expected<void, Failure>;
    const auto servant = servantFor(cameraId);
    if (!servant)
        return ::async::make_task(Result(::tl::make_unexpected(Failure(rosa::TransportError::kNotFound))));
    auto result = servant->setCalibration(cameraId, ::rosa::hardware::detail::toDirect(calibration));
    if (!result)
        return ::async::make_task(Result(::tl::make_unexpected(
            mapFailure<rosa::hardware::CalibrationError, rosa::hardware::direct::CalibrationError>(result.error()))));
    return ::async::make_task(Result{});
}

} // namespace rosa::hardware::detail
