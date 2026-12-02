#include "rosa/hardware/direct/detail/CameraServiceIceoryx2Host.h"

#include <atomic>
#include <cmath>
#include <iox2/iceoryx2.hpp>
#include <string_view>
#include <thread>
#include <utility>
#include <vector>

#include "rosa/direct/detail/HandleFactory.h"
#include "rosa/direct/detail/Iceoryx2Reader.h"
#include "rosa/direct/detail/Iceoryx2Writer.h"
#include "rosa/hardware/detail/CameraServiceGatewayProxy.h"
#include "rosa/hardware/direct/detail/CameraWire.h"
#include "rosa/hardware/direct/detail/Iceoryx2Protocol.h"
#include "rosa/hardware/direct/detail/Iceoryx2Requests.h"
#include "rosa/hardware/direct/detail/Iceoryx2Streams.h"
#include "rosa/hardware/direct/detail/ServantPort.h"

namespace rosa::hardware::direct::detail {
namespace {
using ::rosa::direct::Loan;
using ::rosa::direct::detail::HandleFactory;
using ::rosa::direct::detail::Iceoryx2Node;
using FrameWriter = ::rosa::direct::detail::Iceoryx2WriterCore<::iox2::bb::Slice<uint8_t>, FrameHeader, CameraFrame>;
using InfoStream = StateStream<CameraDeviceInfoWire>;
using StatusStream = StateStream<CameraStatusWire>;
using SettingsStream = StateStream<StreamSettingsWire>;
using CalibrationStream = StateStream<CameraCalibrationWire>;

tl::unexpected<Failure<TransportError>> failure(TransportError error) {
    return tl::make_unexpected(Failure<TransportError>(error));
}

template <class Value, class Wire>
bool fits(const Value& value) {
    Wire wire;
    return toWire(value, wire);
}

bool validStream(const CameraServant::Stream& stream) {
    const auto& descriptor = stream.descriptor;
    if (descriptor.streamId.empty() || descriptor.streamId.size() > kMaxStreamIdLength || stream.maxFrameBytes == 0 ||
        !knownEnumerator(descriptor.type) || !knownEnumerator(descriptor.viewpoint))
        return false;
    for (const auto& profile : stream.profiles)
        if (profile.streamId != descriptor.streamId || profile.type != descriptor.type ||
            profile.viewpoint != descriptor.viewpoint || !fits<StreamProfile, StreamProfileWire>(profile))
            return false;
    if (stream.profile) {
        bool listed = false;
        for (const auto& profile : stream.profiles)
            listed = listed || sameProfile(profile, *stream.profile);
        if (!listed)
            return false;
    }
    if (stream.settings.gain && !std::isfinite(*stream.settings.gain))
        return false;
    return !stream.calibration || validCalibrationData(*stream.calibration);
}

// The description fits the transport and is consistent.
bool validDescription(const CameraServant::Description& description) {
    const auto& streams = description.streams;
    if (description.cameraId.empty() || description.cameraId.size() > kMaxCameraIdLength || streams.empty() ||
        streams.size() > kMaxStreams || !knownEnumerator(description.type))
        return false;
    size_t profiles = 0;
    for (size_t i = 0; i < streams.size(); ++i) {
        if (!validStream(streams[i]))
            return false;
        profiles += streams[i].profiles.size();
        for (size_t j = 0; j < i; ++j)
            if (streams[i].descriptor.streamId == streams[j].descriptor.streamId)
                return false;
    }
    CameraDeviceInfo info;
    info.cameraId = description.cameraId;
    info.vendor = description.vendor;
    info.model = description.model;
    return profiles <= kMaxStreamProfiles && fits<CameraDeviceInfo, CameraDeviceInfoWire>(info);
}

CameraTimestamp wallClock() noexcept {
    return std::chrono::time_point_cast<CameraTimestamp::duration>(std::chrono::system_clock::now());
}

tl::expected<std::shared_ptr<FrameWriter>, Failure<TransportError>> openFrames(
    const std::shared_ptr<Iceoryx2Node>& node, const std::string& cameraId, const CameraServant::Stream& stream,
    const CameraHostOptions& options) {
    const auto name = cameraFramesName(cameraId, stream.descriptor.streamId);
    auto dataName = ::iox2::ServiceName::create(name.c_str());
    auto ready = ::iox2::ServiceName::create(readyName(name).c_str());
    if (!dataName.has_value() || !ready.has_value())
        return failure(TransportError::kInvalidArgument);
    auto service = node->service_builder(dataName.value())
                       .publish_subscribe<::iox2::bb::Slice<uint8_t>>()
                       .user_header<FrameHeader>()
                       .subscriber_max_buffer_size(options.queueDepth)
                       .subscriber_max_borrowed_samples(options.maxLeases)
                       .max_subscribers(options.maxReaders)
                       .max_publishers(1)
                       .open_or_create();
    if (!service.has_value())
        return failure(TransportError::kUnavailable);
    auto publisher = service.value()
                         .publisher_builder()
                         .initial_max_slice_len(stream.maxFrameBytes)
                         .max_loaned_samples(options.maxLoans)
                         .create();
    auto event = node->service_builder(ready.value())
                     .event()
                     .max_notifiers(1)
                     .max_listeners(options.maxReaders)
                     .open_or_create();
    if (!publisher.has_value() || !event.has_value())
        return failure(TransportError::kUnavailable);
    auto notifier = event.value().notifier_builder().create();
    if (!notifier.has_value())
        return failure(TransportError::kUnavailable);
    const StreamId streamId(stream.descriptor.streamId);
    return FrameWriter::assemble(
        node, std::move(publisher.value()), std::move(notifier.value()),
        [streamId](FrameWriter::SampleUninit& sample, CameraFrame& frame) {
            auto payload = sample.payload_mut();
            CameraFrameBinder::bind(frame, gsl::span<uint8_t>(payload.data(), payload.number_of_elements()));
            frame.streamId = streamId;
        },
        // data() is bound above and cannot be re-pointed, so only the metadata needs checking.
        [streamId](FrameWriter::SampleUninit& sample, CameraFrame& frame) {
            frame.streamId = streamId;
            if (!frame.valid())
                return false;
            if (frame.timestamp == CameraTimestamp{})
                frame.timestamp = wallClock();
            auto& header = sample.user_header_mut();
            header.streamId = frame.streamId;
            header.frameId = frame.frameId;
            header.timestamp = frame.timestamp;
            header.height = frame.height;
            header.width = frame.width;
            header.encoding = frame.encoding;
            header.isBigEndian = frame.isBigEndian ? 1 : 0;
            header.step = frame.step;
            return true;
        },
        options.maxLoans);
}

// The writers of one camera, attached to the servant while the host runs.
class CameraPort final : public CameraServantPort {
   public:
    CameraPort(std::string cameraId, std::vector<std::string> streamIds,
               std::vector<std::shared_ptr<FrameWriter>> frames, std::shared_ptr<InfoStream> info,
               std::shared_ptr<StatusStream> status, std::vector<std::shared_ptr<SettingsStream>> settings,
               std::vector<std::shared_ptr<CalibrationStream>> calibrations)
        : cameraId_(std::move(cameraId)),
          streamIds_(std::move(streamIds)),
          frames_(std::move(frames)),
          info_(std::move(info)),
          status_(std::move(status)),
          settings_(std::move(settings)),
          calibrations_(std::move(calibrations)) {
    }
    tl::expected<Loan<CameraFrame>, FailureType> loanFrame(size_t stream, uint64_t bytes) override {
        return frames_.at(stream)->loan(bytes);
    }
    tl::optional<size_t> streamOf(const Loan<CameraFrame>& frame) const override {
        for (size_t stream = 0; stream < frames_.size(); ++stream)
            if (HandleFactory::ownedBy(frame, frames_[stream]->owner()))
                return stream;
        return tl::nullopt;
    }
    tl::expected<void, FailureType> writeFrame(Loan<CameraFrame>&& frame) override {
        if (!streamOf(frame))
            return failure(TransportError::kInvalidArgument);
        return HandleFactory::write(std::move(frame));
    }
    tl::expected<::rosa::direct::Reader<CameraFrame>, FailureType> openFrames(size_t stream) override {
        return openIceoryx2CameraFrames(cameraId_, streamIds_.at(stream));
    }
    tl::expected<void, FailureType> writeStatus(const CameraStatus& status) override {
        CameraStatusWire wire;
        if (!toWire(status, wire))
            return failure(TransportError::kInvalidArgument);
        return status_->write(wire);
    }
    tl::expected<void, FailureType> writeStreamSettings(size_t stream, const StreamSettings& settings) override {
        StreamSettingsWire wire;
        if (!toWire(settings, wire))
            return failure(TransportError::kInvalidArgument);
        return settings_.at(stream)->write(wire);
    }
    tl::expected<void, FailureType> writeCalibration(size_t stream, const CameraCalibration& calibration) override {
        CameraCalibrationWire wire;
        if (!toWire(calibration, wire))
            return failure(TransportError::kInvalidArgument);
        return calibrations_.at(stream)->write(wire);
    }
    // Readers that joined since the last call get each state's latest value.
    void welcome() {
        info_->welcome();
        status_->welcome();
        for (const auto& stream : settings_)
            stream->welcome();
        for (const auto& stream : calibrations_)
            stream->welcome();
    }
    void close() noexcept {
        for (const auto& writer : frames_)
            writer->close();
        info_->close();
        status_->close();
        for (const auto& stream : settings_)
            stream->close();
        for (const auto& stream : calibrations_)
            stream->close();
    }

   private:
    const std::string cameraId_;
    const std::vector<std::string> streamIds_;
    const std::vector<std::shared_ptr<FrameWriter>> frames_;
    const std::shared_ptr<InfoStream> info_;
    const std::shared_ptr<StatusStream> status_;
    const std::vector<std::shared_ptr<SettingsStream>> settings_;
    const std::vector<std::shared_ptr<CalibrationStream>> calibrations_;
};

// Stream ids of a request as views into it; nullopt when malformed.
tl::optional<std::vector<std::string_view>> viewsOf(const StreamIds& ids) {
    if (!ids.valid())
        return tl::nullopt;
    std::vector<std::string_view> views;
    for (const auto& id : ids) {
        if (!id.valid())
            return tl::nullopt;
        views.push_back(id.view());
    }
    return views;
}

void malformed(int32_t& transportError) {
    transportError = static_cast<int32_t>(TransportError::kInvalidArgument);
}
} // namespace

struct CameraServiceIceoryx2Host::Impl {
    Impl(std::shared_ptr<CameraServant> hosted, CameraHostOptions opts) : servant(std::move(hosted)), options(opts) {
    }

    tl::expected<void, FailureType> open() {
        auto created =
            ::iox2::NodeBuilder().signal_handling_mode(::iox2::SignalHandlingMode::Disabled).create<kIceoryx2Ipc>();
        if (!created.has_value())
            return failure(TransportError::kUnavailable);
        auto node = std::make_shared<Iceoryx2Node>(std::move(created.value()));
        // A crashed predecessor's publishers would otherwise occupy the single slots.
        ::rosa::direct::detail::cleanupDeadIceoryx2Nodes(*node);
        const auto& id = servant->cameraId();
        const StreamSizing sizing{options.maxReaders, options.queueDepth, options.maxLeases};
        std::vector<std::string> streamIds;
        std::vector<std::shared_ptr<FrameWriter>> frames;
        std::vector<std::shared_ptr<SettingsStream>> settings;
        std::vector<std::shared_ptr<CalibrationStream>> calibrations;
        // The description is static: written once, before any reader can see the camera.
        auto info = InfoStream::open(node, cameraInfoName(id), sizing);
        if (!info)
            return tl::make_unexpected(info.error());
        CameraDeviceInfoWire infoWire;
        auto described = servant->getDeviceInfo(id);
        if (!described || !*described || !toWire(**described, infoWire))
            return failure(TransportError::kInvalidArgument);
        auto written = (*info)->write(infoWire);
        if (!written)
            return written;
        auto status = StatusStream::open(node, cameraStatusName(id), sizing);
        if (!status)
            return tl::make_unexpected(status.error());
        for (const auto& stream : servant->description().streams) {
            const auto& streamId = stream.descriptor.streamId;
            auto writer = openFrames(node, id, stream, options);
            if (!writer)
                return tl::make_unexpected(writer.error());
            auto streamSettings = SettingsStream::open(node, cameraSettingsName(id, streamId), sizing);
            if (!streamSettings)
                return tl::make_unexpected(streamSettings.error());
            auto calibration = CalibrationStream::open(node, cameraCalibrationName(id, streamId), sizing);
            if (!calibration)
                return tl::make_unexpected(calibration.error());
            streamIds.push_back(streamId);
            frames.push_back(std::move(*writer));
            settings.push_back(std::move(*streamSettings));
            calibrations.push_back(std::move(*calibration));
        }
        port = std::make_shared<CameraPort>(id, std::move(streamIds), std::move(frames), std::move(*info),
                                            std::move(*status), std::move(settings), std::move(calibrations));

        auto ready = responder.open(node, cameraRequestsReadyName(id), options.maxProxies,
                                    ::rosa::hardware::kCameraServiceServiceName);
        if (!ready)
            return ready;
        bool opened = open(openCamera, kCameraOpen) && open(closeCamera, kCameraClose) &&
                      open(startStreams, kCameraStartStreams) && open(stopStreams, kCameraStopStreams) &&
                      open(stopAllStreams, kCameraStopAllStreams) &&
                      open(listProfiles, kCameraListSupportedStreamProfiles) &&
                      open(getProfile, kCameraGetStreamProfile) && open(setProfile, kCameraSetStreamProfile) &&
                      open(setSettings, kCameraSetStreamSettings) && open(listCalibrations, kCameraListCalibrations) &&
                      open(setCalibration, kCameraSetCalibration);
        if (!opened)
            return failure(TransportError::kUnavailable);
        if (!ServantAccess::attach(*servant, port))
            return failure(TransportError::kFailedPrecondition);
        return {};
    }

    template <class Payload, class Response>
    bool open(std::unique_ptr<RequestServer<Payload, Response>>& server, RpcMethodDescriptor method) {
        auto opened = responder.openServer<Payload, Response>(cameraName(servant->cameraId(), method), method.name);
        if (!opened)
            return false;
        server = std::move(*opened);
        return true;
    }

    // Detached first, so new servant calls fail with kUnavailable; one already
    // holding the port fails on the closed writers.
    void close() noexcept {
        if (port) {
            ServantAccess::detach(*servant, *port);
            port->close();
            port.reset();
        }
        nextReaderCheck = {};
        openCamera.reset();
        closeCamera.reset();
        startStreams.reset();
        stopStreams.reset();
        stopAllStreams.reset();
        listProfiles.reset();
        getProfile.reset();
        setProfile.reset();
        setSettings.reset();
        listCalibrations.reset();
        setCalibration.reset();
        responder.close();
    }

    // Each handler works on a private copy of the request payload.
    void serve() {
        CameraServant& camera = *servant;
        const std::string& id = camera.cameraId();
        while (running.load(std::memory_order_acquire)) {
            bool handled = responder.drain(*openCamera, [&](auto&, Reply& reply) { answer(reply, camera.open(id)); });
            handled |= responder.drain(*closeCamera, [&](auto&, Reply& reply) { answer(reply, camera.close(id)); });
            handled |= responder.drain(*startStreams, [&](auto& request, Reply& reply) {
                const StreamIds ids = request.payload();
                if (auto views = viewsOf(ids))
                    answer(reply, camera.startStreams(id, *views));
                else
                    malformed(reply.transportError);
            });
            handled |= responder.drain(*stopStreams, [&](auto& request, Reply& reply) {
                const StreamIds ids = request.payload();
                if (auto views = viewsOf(ids))
                    answer(reply, camera.stopStreams(id, *views));
                else
                    malformed(reply.transportError);
            });
            handled |= responder.drain(*stopAllStreams,
                                       [&](auto&, Reply& reply) { answer(reply, camera.stopAllStreams(id)); });
            handled |= responder.drain(*listProfiles, [&](auto&, StreamProfilesReply& reply) {
                auto profiles = camera.listSupportedStreamProfiles(id);
                if (!profiles)
                    return failTransport(reply.transportError, profiles.error());
                for (const auto& profile : *profiles) {
                    StreamProfileWire wire;
                    if (!toWire(profile, wire) || !reply.profiles.push_back(wire))
                        return malformed(reply.transportError);
                }
            });
            handled |= responder.drain(*getProfile, [&](auto& request, StreamProfileReply& reply) {
                const StreamId streamId = request.payload();
                if (!streamId.valid())
                    return malformed(reply.transportError);
                auto profile = camera.getStreamProfile(id, streamId.view());
                if (!profile)
                    return failTransport(reply.transportError, profile.error());
                if (!*profile)
                    return;
                StreamProfileWire wire;
                if (!toWire(**profile, wire))
                    return malformed(reply.transportError);
                reply.profile = wire;
            });
            handled |= responder.drain(*setProfile, [&](auto& request, Reply& reply) {
                const StreamProfileWire wire = request.payload();
                if (auto profile = fromWire(wire))
                    answer(reply, camera.setStreamProfile(id, *profile));
                else
                    malformed(reply.transportError);
            });
            handled |= responder.drain(*setSettings, [&](auto& request, Reply& reply) {
                const StreamSettingsWire wire = request.payload();
                if (auto settings = fromWire(wire))
                    answer(reply, camera.setStreamSettings(id, *settings));
                else
                    malformed(reply.transportError);
            });
            handled |= responder.drain(*listCalibrations, [&](auto&, CameraCalibrationsReply& reply) {
                auto calibrations = camera.listCalibrations(id);
                if (!calibrations)
                    return failTransport(reply.transportError, calibrations.error());
                for (const auto& calibration : *calibrations) {
                    CameraCalibrationWire wire;
                    if (!toWire(calibration, wire) || !reply.calibrations.push_back(wire))
                        return malformed(reply.transportError);
                }
            });
            handled |= responder.drain(*setCalibration, [&](auto& request, Reply& reply) {
                const CameraCalibrationWire wire = request.payload();
                if (auto calibration = fromWire(wire))
                    answer(reply, camera.setCalibration(id, *calibration));
                else
                    malformed(reply.transportError);
            });
            welcomeStateReaders();
            if (!handled)
                responder.wait();
        }
    }

    template <class Result>
    static void answer(Reply& reply, const Result& result) {
        if (result)
            reply.accepted = 1;
        else
            ::rosa::hardware::direct::detail::fail(reply, result.error());
    }
    static void failTransport(int32_t& transportError, const Failure<TransportError>& reason) {
        transportError = static_cast<int32_t>(transportReason(reason));
    }

    // States are written rarely, so a reader that connected since the last
    // write would wait for the next one; at most once per wait, hand readers
    // that joined the latest values.
    void welcomeStateReaders() {
        const auto now = std::chrono::steady_clock::now();
        if (now < nextReaderCheck)
            return;
        nextReaderCheck = now + Iceoryx2Responder::kWait;
        port->welcome();
    }

    const std::shared_ptr<CameraServant> servant;
    const CameraHostOptions options;
    std::shared_ptr<CameraPort> port;
    Iceoryx2Responder responder;
    std::unique_ptr<RequestServer<NoArguments, Reply>> openCamera;
    std::unique_ptr<RequestServer<NoArguments, Reply>> closeCamera;
    std::unique_ptr<RequestServer<StreamIds, Reply>> startStreams;
    std::unique_ptr<RequestServer<StreamIds, Reply>> stopStreams;
    std::unique_ptr<RequestServer<NoArguments, Reply>> stopAllStreams;
    std::unique_ptr<RequestServer<NoArguments, StreamProfilesReply>> listProfiles;
    std::unique_ptr<RequestServer<StreamId, StreamProfileReply>> getProfile;
    std::unique_ptr<RequestServer<StreamProfileWire, Reply>> setProfile;
    std::unique_ptr<RequestServer<StreamSettingsWire, Reply>> setSettings;
    std::unique_ptr<RequestServer<NoArguments, CameraCalibrationsReply>> listCalibrations;
    std::unique_ptr<RequestServer<CameraCalibrationWire, Reply>> setCalibration;
    std::chrono::steady_clock::time_point nextReaderCheck{};
    std::atomic<bool> running{false};
    std::thread thread;
};

CameraServiceIceoryx2Host::CameraServiceIceoryx2Host(std::shared_ptr<CameraServant> servant, CameraHostOptions options)
    : impl_(std::make_unique<Impl>(std::move(servant), options)) {
}

CameraServiceIceoryx2Host::~CameraServiceIceoryx2Host() {
    stop();
}

tl::expected<void, CameraServiceIceoryx2Host::FailureType> CameraServiceIceoryx2Host::start() {
    if (running())
        return {};
    if (!impl_->servant || ServantAccess::attached(*impl_->servant))
        return failure(TransportError::kFailedPrecondition);
    const auto& options = impl_->options;
    if (!validDescription(impl_->servant->description()) || options.maxReaders == 0 || options.queueDepth == 0 ||
        options.maxLeases == 0 || options.maxLoans == 0 || options.maxProxies == 0)
        return failure(TransportError::kInvalidArgument);
    auto opened = impl_->open();
    if (!opened) {
        impl_->close();
        return opened;
    }
    impl_->running.store(true, std::memory_order_release);
    try {
        impl_->thread = std::thread([impl = impl_.get()] { impl->serve(); });
    } catch (...) {
        impl_->running.store(false, std::memory_order_release);
        impl_->close();
        return failure(TransportError::kResourceExhausted);
    }
    return {};
}

void CameraServiceIceoryx2Host::stop() noexcept {
    impl_->running.store(false, std::memory_order_release);
    if (impl_->thread.joinable())
        impl_->thread.join();
    impl_->close();
}

bool CameraServiceIceoryx2Host::running() const noexcept {
    return impl_->running.load(std::memory_order_acquire);
}

std::string_view CameraServiceIceoryx2Host::servicePrefix() noexcept {
    return kCameraPrefix;
}

} // namespace rosa::hardware::direct::detail
