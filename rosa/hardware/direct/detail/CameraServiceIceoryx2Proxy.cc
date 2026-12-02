#include "rosa/hardware/direct/detail/CameraServiceIceoryx2Proxy.h"

#include <algorithm>
#include <cmath>
#include <utility>

#include "rosa/hardware/detail/CameraServiceGatewayProxy.h"
#include "rosa/hardware/direct/detail/CameraCapture.h"
#include "rosa/hardware/direct/detail/CameraWire.h"
#include "rosa/hardware/direct/detail/Iceoryx2Devices.h"
#include "rosa/hardware/direct/detail/Iceoryx2Protocol.h"
#include "rosa/hardware/direct/detail/Iceoryx2Streams.h"

namespace rosa::hardware::direct::detail {

// Replies carrying values are converted, and so checked, after the call.
inline bool wellFormed(const StreamProfilesReply&) noexcept {
    return true;
}
inline bool wellFormed(const StreamProfileReply&) noexcept {
    return true;
}
inline bool wellFormed(const CameraCalibrationsReply&) noexcept {
    return true;
}

namespace {
using ::rosa::direct::Lease;
using ::rosa::direct::Reader;
using TransportFailure = Failure<TransportError>;

template <class Result, class Reason>
tl::unexpected<typename Result::error_type> reject(Reason reason) {
    return tl::make_unexpected(typename Result::error_type(reason));
}

using StatusFeed = StateFeed<CameraStatusWire, CameraStatus>;
using SettingsFeed = StateFeed<StreamSettingsWire, StreamSettings>;
using CalibrationFeed = StateFeed<CameraCalibrationWire, CameraCalibration>;

// The request path to one camera; see RequestLinks.
struct Link : RequestLink {
    std::unique_ptr<RequestClient<NoArguments, Reply>> open;
    std::unique_ptr<RequestClient<NoArguments, Reply>> close;
    std::unique_ptr<RequestClient<StreamIds, Reply>> startStreams;
    std::unique_ptr<RequestClient<StreamIds, Reply>> stopStreams;
    std::unique_ptr<RequestClient<NoArguments, Reply>> stopAllStreams;
    std::unique_ptr<RequestClient<NoArguments, StreamProfilesReply>> listProfiles;
    std::unique_ptr<RequestClient<StreamId, StreamProfileReply>> getProfile;
    std::unique_ptr<RequestClient<StreamProfileWire, Reply>> setProfile;
    std::unique_ptr<RequestClient<StreamSettingsWire, Reply>> setSettings;
    std::unique_ptr<RequestClient<NoArguments, CameraCalibrationsReply>> listCalibrations;
    std::unique_ptr<RequestClient<CameraCalibrationWire, Reply>> setCalibration;
};

bool validCameraId(std::string_view cameraId) noexcept {
    return !cameraId.empty() && cameraId.size() <= kMaxCameraIdLength;
}

// nullopt when an id is too long to be a stream's or there are more than a camera has.
tl::optional<StreamIds> toStreamIds(gsl::span<const std::string_view> ids) {
    StreamIds converted;
    for (const auto& id : ids) {
        StreamId value;
        if (!value.assign(id) || !converted.push_back(value))
            return tl::nullopt;
    }
    return converted;
}

// Indices of known, unique streams of the camera in request order.
tl::optional<std::vector<std::string>> knownStreams(const CameraDeviceInfo& info,
                                                    gsl::span<const std::string_view> ids) {
    std::vector<std::string> streams;
    for (const auto& id : ids) {
        const bool known = std::any_of(info.supportedStreams.begin(), info.supportedStreams.end(),
                                       [&](const StreamDescriptor& stream) { return stream.streamId == id; });
        if (!known || std::find(streams.begin(), streams.end(), id) != streams.end())
            return tl::nullopt;
        streams.emplace_back(id);
    }
    return streams;
}

bool hasStream(const CameraDeviceInfo& info, std::string_view streamId) {
    return std::any_of(info.supportedStreams.begin(), info.supportedStreams.end(),
                       [&](const StreamDescriptor& stream) { return stream.streamId == streamId; });
}

TransportError reasonOf(const TransportFailure& failure) {
    return transportReason(failure);
}
} // namespace

struct CameraServiceIceoryx2Proxy::Impl {
    explicit Impl(CameraProxyOptions opts)
        : options(opts),
          directory(kCameraPrefix, kCameraInfo, kMaxCameraIdLength),
          infos([](std::string_view id) { return openIceoryx2CameraInfo(id); },
                [](const CameraDeviceInfoWire& wire, std::string_view id) {
                    auto info = fromWire(wire);
                    return info && info->cameraId == id ? info : tl::nullopt;
                },
                opts.replyTimeout),
          links([](std::string_view id, std::string_view leaf) { return cameraName(id, leaf); }, "requests/ready",
                [this](std::string_view id) { infos.forget(id); }, ::rosa::hardware::kCameraServiceServiceName) {
    }

    template <class Payload, class Response, class OnReply>
    auto request(std::string_view cameraId, std::unique_ptr<RequestClient<Payload, Response>> Link::* client,
                 RpcMethodDescriptor method, const Payload& payload, OnReply onReply) {
        return links.request(cameraId, client, method, payload, options.replyTimeout, std::move(onReply));
    }

    void forget(std::string_view cameraId) {
        infos.forget(cameraId);
    }

    Expected<std::shared_ptr<StatusFeed>> openStatus(const std::string& id) {
        return openFeed<CameraStatusWire, CameraStatus>(
            openIceoryx2CameraStatus(id), [id](const CameraStatusWire& wire) {
                auto status = fromWire(wire);
                return status && status->cameraId == id ? status : tl::nullopt;
            });
    }

    Expected<std::shared_ptr<StatusFeed>> statusFeed(std::string_view cameraId) {
        const std::string id(cameraId);
        return statusFeeds.get(id, [&] { return openStatus(id); });
    }

    Expected<std::shared_ptr<SettingsFeed>> settingsFeed(std::string_view cameraId, std::string_view streamId) {
        const std::string stream(streamId);
        return settingsFeeds.get(std::string(cameraId) + '\0' + stream, [&] {
            return openFeed<StreamSettingsWire, StreamSettings>(
                openIceoryx2StreamSettings(cameraId, streamId), [stream](const StreamSettingsWire& wire) {
                    auto settings = fromWire(wire);
                    const bool valid =
                        settings && settings->streamId == stream && (!settings->gain || std::isfinite(*settings->gain));
                    return valid ? settings : tl::nullopt;
                });
        });
    }

    Expected<std::shared_ptr<CalibrationFeed>> calibrationFeed(std::string_view cameraId, std::string_view streamId) {
        const std::string stream(streamId);
        return calibrationFeeds.get(std::string(cameraId) + '\0' + stream, [&] {
            return openFeed<CameraCalibrationWire, CameraCalibration>(
                openIceoryx2Calibration(cameraId, streamId), [stream](const CameraCalibrationWire& wire) {
                    auto calibration = fromWire(wire);
                    const bool valid =
                        calibration && calibration->streamId == stream && validCalibrationData(*calibration);
                    return valid ? calibration : tl::nullopt;
                });
        });
    }

    // The camera's current status for captureFrame. The feed is kept for the
    // proxy's lifetime, so only the first capture waits, at most replyTimeout,
    // for the host to hand over the latest status.
    Expected<CameraStatus> currentStatus(std::string_view cameraId) {
        const std::string id(cameraId);
        auto status = statusFeeds.keep(id, [&] { return openStatus(id); });
        if (!status)
            return tl::make_unexpected(status.error());
        return currentValue((*status)->source.view(), options.replyTimeout);
    }

    const CameraProxyOptions options;
    DeviceDirectory<CameraDeviceInfoWire> directory;
    DeviceInfos<CameraDeviceInfoWire, CameraDeviceInfo> infos;
    RequestLinks<Link> links;
    SharedFeeds<StatusFeed> statusFeeds;
    SharedFeeds<SettingsFeed> settingsFeeds;
    SharedFeeds<CalibrationFeed> calibrationFeeds;
};

CameraServiceIceoryx2Proxy::CameraServiceIceoryx2Proxy(CameraProxyOptions options)
    : impl_(std::make_shared<Impl>(options)) {
}

CameraServiceIceoryx2Proxy::~CameraServiceIceoryx2Proxy() = default;

tl::expected<std::vector<CameraDeviceInfo>, CameraService::FailureType> CameraServiceIceoryx2Proxy::listCameras() {
    auto ids = impl_->directory.list();
    if (!ids)
        return tl::make_unexpected(ids.error());
    return impl_->infos.list(*ids);
}

tl::expected<std::vector<std::string>, CameraService::FailureType> CameraServiceIceoryx2Proxy::listCameraIds() {
    return impl_->directory.list();
}

tl::expected<tl::optional<CameraDeviceInfo>, CameraService::FailureType> CameraServiceIceoryx2Proxy::getDeviceInfo(
    std::string_view cameraId) {
    if (!validCameraId(cameraId))
        return transportFailure(TransportError::kInvalidArgument);
    return impl_->infos.read(cameraId);
}

CameraControlResult CameraServiceIceoryx2Proxy::open(std::string_view cameraId) {
    if (!validCameraId(cameraId))
        return reject<CameraControlResult>(TransportError::kInvalidArgument);
    auto result = impl_->request(cameraId, &Link::open, kCameraOpen, NoArguments{},
                                 [](const Reply& reply) { return resultOf<CameraControlError>(reply); });
    if (!result) {
        const auto reason = reasonOf(result.error());
        if (reason == TransportError::kUnavailable)
            return reject<CameraControlResult>(CameraControlError::kDeviceNotFound);
        return reject<CameraControlResult>(reason);
    }
    return *result;
}

tl::expected<void, CameraService::FailureType> CameraServiceIceoryx2Proxy::close(std::string_view cameraId) {
    if (!validCameraId(cameraId))
        return transportFailure(TransportError::kInvalidArgument);
    auto result = impl_->request(cameraId, &Link::close, kCameraClose, NoArguments{},
                                 [](const Reply& reply) { return resultOf(reply); });
    if (!result)
        return tl::make_unexpected(result.error());
    return *result;
}

tl::expected<CameraStatusView, CameraService::FailureType> CameraServiceIceoryx2Proxy::observeStatus(
    std::string_view cameraId) {
    if (!validCameraId(cameraId))
        return transportFailure(TransportError::kInvalidArgument);
    auto info = impl_->infos.present(cameraId);
    if (!info)
        return tl::make_unexpected(info.error());
    auto feed = impl_->statusFeed(cameraId);
    if (!feed)
        return tl::make_unexpected(feed.error());
    return (*feed)->source.view(*feed);
}

StreamControlResult CameraServiceIceoryx2Proxy::startStreams(std::string_view cameraId,
                                                             gsl::span<const std::string_view> streamIds) {
    if (!validCameraId(cameraId) || streamIds.empty())
        return reject<StreamControlResult>(TransportError::kInvalidArgument);
    auto ids = toStreamIds(streamIds);
    if (!ids)
        return reject<StreamControlResult>(StreamControlError::kStreamNotFound);
    auto result = impl_->request(cameraId, &Link::startStreams, kCameraStartStreams, *ids,
                                 [](const Reply& reply) { return resultOf<StreamControlError>(reply); });
    if (!result)
        return reject<StreamControlResult>(reasonOf(result.error()));
    return *result;
}

tl::expected<void, CameraService::FailureType> CameraServiceIceoryx2Proxy::stopStreams(
    std::string_view cameraId, gsl::span<const std::string_view> streamIds) {
    if (!validCameraId(cameraId) || streamIds.empty())
        return transportFailure(TransportError::kInvalidArgument);
    auto ids = toStreamIds(streamIds);
    if (!ids)
        return transportFailure(TransportError::kInvalidArgument);
    auto result = impl_->request(cameraId, &Link::stopStreams, kCameraStopStreams, *ids,
                                 [](const Reply& reply) { return resultOf(reply); });
    if (!result)
        return tl::make_unexpected(result.error());
    return *result;
}

tl::expected<void, CameraService::FailureType> CameraServiceIceoryx2Proxy::stopAllStreams(std::string_view cameraId) {
    if (!validCameraId(cameraId))
        return transportFailure(TransportError::kInvalidArgument);
    auto result = impl_->request(cameraId, &Link::stopAllStreams, kCameraStopAllStreams, NoArguments{},
                                 [](const Reply& reply) { return resultOf(reply); });
    if (!result)
        return tl::make_unexpected(result.error());
    return *result;
}

CaptureResult CameraServiceIceoryx2Proxy::captureFrame(std::string_view cameraId, std::string_view streamId,
                                                       std::chrono::nanoseconds timeout) {
    auto frames = captureFrames(cameraId, gsl::span<const std::string_view>(&streamId, 1), timeout);
    if (!frames)
        return tl::make_unexpected(frames.error());
    return std::move(frames->front());
}

CapturesResult CameraServiceIceoryx2Proxy::captureFrames(std::string_view cameraId,
                                                         gsl::span<const std::string_view> streamIds,
                                                         std::chrono::nanoseconds timeout) {
    if (!validCameraId(cameraId) || streamIds.empty())
        return reject<CapturesResult>(TransportError::kInvalidArgument);
    auto info = impl_->infos.present(cameraId);
    if (!info)
        return reject<CapturesResult>(reasonOf(info.error()));
    auto streams = knownStreams(*info, streamIds);
    if (!streams)
        return reject<CapturesResult>(CaptureError::kStreamNotFound);
    auto status = impl_->currentStatus(cameraId);
    if (!status) {
        if (reasonOf(status.error()) == TransportError::kUnavailable)
            impl_->forget(cameraId);
        return reject<CapturesResult>(reasonOf(status.error()));
    }
    if (status->state == CameraState::kClosed)
        return reject<CapturesResult>(CaptureError::kCameraNotOpen);
    if (status->state == CameraState::kFaulted)
        return reject<CapturesResult>(CaptureError::kHardwareFault);
    for (const auto& stream : *streams)
        if (std::find(status->activeStreams.begin(), status->activeStreams.end(), stream) ==
            status->activeStreams.end())
            return reject<CapturesResult>(CaptureError::kStreamNotActive);
    std::vector<Reader<CameraFrame>> readers;
    for (const auto& stream : *streams) {
        auto reader = openIceoryx2CameraFrames(cameraId, stream);
        if (!reader) {
            if (reasonOf(reader.error()) == TransportError::kUnavailable)
                impl_->forget(cameraId);
            return reject<CapturesResult>(reasonOf(reader.error()));
        }
        readers.push_back(std::move(*reader));
    }
    // The timeout covers waiting for frames, from the moment the readers are open.
    return readNextFrames(readers, timeout);
}

tl::expected<Reader<CameraFrame>, CameraService::FailureType> CameraServiceIceoryx2Proxy::streamFrames(
    std::string_view cameraId, std::string_view streamId) {
    if (!validCameraId(cameraId))
        return transportFailure(TransportError::kInvalidArgument);
    auto info = impl_->infos.present(cameraId);
    if (!info)
        return tl::make_unexpected(info.error());
    if (!hasStream(*info, streamId))
        return transportFailure(TransportError::kNotFound);
    return openIceoryx2CameraFrames(cameraId, streamId);
}

tl::expected<std::vector<StreamProfile>, CameraService::FailureType>
CameraServiceIceoryx2Proxy::listSupportedStreamProfiles(std::string_view cameraId) {
    if (!validCameraId(cameraId))
        return transportFailure(TransportError::kInvalidArgument);
    auto profiles = impl_->request(cameraId, &Link::listProfiles, kCameraListSupportedStreamProfiles, NoArguments{},
                                   [](const StreamProfilesReply& reply) -> Expected<std::vector<StreamProfile>> {
                                       if (reply.transportError != 0)
                                           return transportFailure(replyTransportError(reply.transportError));
                                       if (!reply.profiles.valid())
                                           return transportFailure(TransportError::kInvalidArgument);
                                       std::vector<StreamProfile> profiles;
                                       for (const auto& wire : reply.profiles) {
                                           auto profile = fromWire(wire);
                                           if (!profile)
                                               return transportFailure(TransportError::kInvalidArgument);
                                           profiles.push_back(std::move(*profile));
                                       }
                                       return profiles;
                                   });
    if (!profiles)
        return tl::make_unexpected(profiles.error());
    return std::move(*profiles);
}

tl::expected<tl::optional<StreamProfile>, CameraService::FailureType> CameraServiceIceoryx2Proxy::getStreamProfile(
    std::string_view cameraId, std::string_view streamId) {
    if (!validCameraId(cameraId))
        return transportFailure(TransportError::kInvalidArgument);
    StreamId id;
    if (!id.assign(streamId))
        return tl::optional<StreamProfile>{};
    auto profile = impl_->request(cameraId, &Link::getProfile, kCameraGetStreamProfile, id,
                                  [](const StreamProfileReply& reply) -> Expected<tl::optional<StreamProfile>> {
                                      if (reply.transportError != 0)
                                          return transportFailure(replyTransportError(reply.transportError));
                                      if (!reply.profile.valid())
                                          return transportFailure(TransportError::kInvalidArgument);
                                      if (!reply.profile)
                                          return tl::optional<StreamProfile>{};
                                      auto profile = fromWire(*reply.profile);
                                      if (!profile)
                                          return transportFailure(TransportError::kInvalidArgument);
                                      return profile;
                                  });
    if (!profile)
        return tl::make_unexpected(profile.error());
    return std::move(*profile);
}

StreamProfileResult CameraServiceIceoryx2Proxy::setStreamProfile(std::string_view cameraId,
                                                                 const StreamProfile& profile) {
    if (!validCameraId(cameraId))
        return reject<StreamProfileResult>(TransportError::kInvalidArgument);
    if (profile.streamId.size() > kMaxStreamIdLength)
        return reject<StreamProfileResult>(StreamProfileError::kStreamNotFound);
    // No supported profile is longer than the transport carries.
    StreamProfileWire wire;
    if (!toWire(profile, wire) || !knownEnumerator(profile.type) || !knownEnumerator(profile.viewpoint))
        return reject<StreamProfileResult>(StreamProfileError::kUnsupportedProfile);
    auto result = impl_->request(cameraId, &Link::setProfile, kCameraSetStreamProfile, wire,
                                 [](const Reply& reply) { return resultOf<StreamProfileError>(reply); });
    if (!result)
        return reject<StreamProfileResult>(reasonOf(result.error()));
    return *result;
}

tl::expected<StreamSettingsView, CameraService::FailureType> CameraServiceIceoryx2Proxy::observeStreamSettings(
    std::string_view cameraId, std::string_view streamId) {
    if (!validCameraId(cameraId))
        return transportFailure(TransportError::kInvalidArgument);
    auto info = impl_->infos.present(cameraId);
    if (!info)
        return tl::make_unexpected(info.error());
    if (!hasStream(*info, streamId))
        return transportFailure(TransportError::kNotFound);
    auto feed = impl_->settingsFeed(cameraId, streamId);
    if (!feed)
        return tl::make_unexpected(feed.error());
    return (*feed)->source.view(*feed);
}

StreamSettingsResult CameraServiceIceoryx2Proxy::setStreamSettings(std::string_view cameraId,
                                                                   const StreamSettings& settings) {
    if (!validCameraId(cameraId) || !anyParameter(settings))
        return reject<StreamSettingsResult>(TransportError::kInvalidArgument);
    StreamSettingsWire wire;
    if (!toWire(settings, wire))
        return reject<StreamSettingsResult>(StreamSettingsError::kStreamNotFound);
    auto result = impl_->request(cameraId, &Link::setSettings, kCameraSetStreamSettings, wire,
                                 [](const Reply& reply) { return resultOf<StreamSettingsError>(reply); });
    if (!result)
        return reject<StreamSettingsResult>(reasonOf(result.error()));
    return *result;
}

tl::expected<std::vector<CameraCalibration>, CameraService::FailureType> CameraServiceIceoryx2Proxy::listCalibrations(
    std::string_view cameraId) {
    if (!validCameraId(cameraId))
        return transportFailure(TransportError::kInvalidArgument);
    auto calibrations =
        impl_->request(cameraId, &Link::listCalibrations, kCameraListCalibrations, NoArguments{},
                       [](const CameraCalibrationsReply& reply) -> Expected<std::vector<CameraCalibration>> {
                           if (reply.transportError != 0)
                               return transportFailure(replyTransportError(reply.transportError));
                           if (!reply.calibrations.valid())
                               return transportFailure(TransportError::kInvalidArgument);
                           std::vector<CameraCalibration> calibrations;
                           for (const auto& wire : reply.calibrations) {
                               auto calibration = fromWire(wire);
                               if (!calibration || !validCalibrationData(*calibration))
                                   return transportFailure(TransportError::kInvalidArgument);
                               calibrations.push_back(std::move(*calibration));
                           }
                           return calibrations;
                       });
    if (!calibrations)
        return tl::make_unexpected(calibrations.error());
    return std::move(*calibrations);
}

tl::expected<CameraCalibrationView, CameraService::FailureType> CameraServiceIceoryx2Proxy::observeCalibration(
    std::string_view cameraId, std::string_view streamId) {
    if (!validCameraId(cameraId))
        return transportFailure(TransportError::kInvalidArgument);
    auto info = impl_->infos.present(cameraId);
    if (!info)
        return tl::make_unexpected(info.error());
    if (!hasStream(*info, streamId))
        return transportFailure(TransportError::kNotFound);
    auto feed = impl_->calibrationFeed(cameraId, streamId);
    if (!feed)
        return tl::make_unexpected(feed.error());
    return (*feed)->source.view(*feed);
}

CalibrationResult CameraServiceIceoryx2Proxy::setCalibration(std::string_view cameraId,
                                                             const CameraCalibration& calibration) {
    if (!validCameraId(cameraId))
        return reject<CalibrationResult>(TransportError::kInvalidArgument);
    if (calibration.streamId.size() > kMaxStreamIdLength)
        return reject<CalibrationResult>(CalibrationError::kStreamNotFound);
    // Data the transport cannot carry is not valid calibration data either.
    CameraCalibrationWire wire;
    if (!toWire(calibration, wire))
        return reject<CalibrationResult>(CalibrationError::kInvalidCalibrationData);
    auto result = impl_->request(cameraId, &Link::setCalibration, kCameraSetCalibration, wire,
                                 [](const Reply& reply) { return resultOf<CalibrationError>(reply); });
    if (!result)
        return reject<CalibrationResult>(reasonOf(result.error()));
    return *result;
}

} // namespace rosa::hardware::direct::detail
