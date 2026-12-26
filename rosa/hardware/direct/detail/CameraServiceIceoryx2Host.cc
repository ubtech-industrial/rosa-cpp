#include "rosa/hardware/direct/detail/CameraServiceIceoryx2Host.h"

#include <atomic>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <mutex>
#include <string_view>
#include <thread>
#include <utility>
#include <vector>

#include "rosa/direct/Domain.h"
#include "rosa/direct/Payload.h"
#include "rosa/direct/Topic.h"
#include "rosa/hardware/detail/CameraServiceGatewayProxy.h"
#include "rosa/hardware/direct/DirectChannel.h"
#include "rosa/hardware/direct/detail/CameraWire.h"
#include "rosa/hardware/direct/detail/DirectDirectory.h"
#include "rosa/hardware/direct/detail/DirectRuntime.h"
#include "rosa/hardware/direct/detail/Iceoryx2Protocol.h"
#include "rosa/hardware/direct/detail/Iceoryx2Requests.h"
#include "rosa/hardware/direct/detail/Iceoryx2Streams.h"
#include "rosa/hardware/direct/detail/ServantPort.h"

namespace rosa::hardware::direct::detail {
namespace {
using ::rosa::hardware::direct::Loan;
using FramePayload = ::rosa::direct::Framed<FrameHeader, uint8_t>;
using InfoStream = StateStream<CameraDescriptorWire>;
using StatusStream = StateStream<CameraStatusWire>;
using CalibrationStream = StateStream<CameraCalibrationWire>;

using TransportError = ::rosa::remote::TransportError;
using TransportFailure = ::rosa::ErrorInfo<TransportError>;

tl::unexpected<TransportFailure> failure(TransportError error) {
    return tl::make_unexpected(TransportFailure(error));
}

template <class Value, class Wire>
bool fits(const Value& value) {
    Wire wire;
    return toWire(value, wire);
}

bool validStream(const CameraServant::Stream& stream) {
    const auto& sd = stream.descriptor;
    if (sd.streamId.empty() || sd.streamId.size() > kMaxStreamIdLength || sd.opticalFrameId.size() > kMaxTextLength ||
        stream.maxFrameBytes == 0 || !knownEnumerator(sd.modality) || !knownEnumerator(sd.viewpoint) ||
        sd.supportedProfiles.empty() || sd.supportedProfiles.size() > kMaxStreamProfilesPerStream ||
        sd.depthRanges.size() > kMaxDepthRangesPerStream)
        return false;
    bool initialListed = false;
    for (const auto& profile : sd.supportedProfiles) {
        if (profile.widthPx == 0 || profile.heightPx == 0 || !std::isfinite(profile.frameRateHz) ||
            profile.frameRateHz <= 0.0 || profile.encoding.empty() || !fits<StreamProfile, StreamProfileWire>(profile))
            return false;
        if (sameProfile(profile, stream.initialProfile))
            initialListed = true;
    }
    if (!initialListed)
        return false;
    for (const auto& range : sd.depthRanges) {
        if (range.mode && !knownEnumerator(*range.mode))
            return false;
        if (!std::isfinite(range.minDepthMeter) || !std::isfinite(range.maxDepthMeter) || range.minDepthMeter <= 0.0 ||
            range.minDepthMeter > range.maxDepthMeter)
            return false;
    }
    return true;
}

bool validDescription(const CameraServant::Description& description) {
    const auto& streams = description.streams;
    if (description.cameraId.empty() || description.cameraId.size() > kMaxCameraIdLength ||
        description.mountingFrameId.size() > kMaxTextLength || streams.empty() || streams.size() > kMaxStreams)
        return false;
    for (size_t i = 0; i < streams.size(); ++i) {
        if (!validStream(streams[i]))
            return false;
        for (size_t j = 0; j < i; ++j)
            if (streams[i].descriptor.streamId == streams[j].descriptor.streamId)
                return false;
    }
    if (description.initialCalibration && !validCalibrationData(*description.initialCalibration))
        return false;
    CameraDescriptor desc;
    desc.cameraId = description.cameraId;
    desc.mountingFrameId = description.mountingFrameId;
    desc.vendor = description.vendor;
    desc.model = description.model;
    desc.supportsHardwareSync = description.supportsHardwareSync;
    for (const auto& s : streams)
        desc.supportedStreams.push_back(s.descriptor);
    return fits<CameraDescriptor, CameraDescriptorWire>(desc);
}

class FrameWriter {
   public:
    static tl::expected<std::shared_ptr<FrameWriter>, TransportFailure> open(const std::string& cameraId,
                                                                             const CameraServant::Stream& stream,
                                                                             const CameraHostOptions& options) {
        auto domain = sharedDirectDomain();
        if (!domain)
            return tl::make_unexpected(domain.error());
        const std::string channelName = cameraFramesName(cameraId, stream.descriptor.streamId);
        auto channel = parseDirectChannel(channelName);
        if (!channel)
            return tl::make_unexpected(channel.error());
        ::rosa::direct::TopicOptions opts;
        opts.queueDepth = options.queueDepth;
        opts.historyDepth = 0;
        opts.maxSubscribers = options.maxReaders;
        opts.maxLeasesPerSubscriber = options.maxLeases;
        opts.maxLoans = options.maxLoans;
        opts.maxElements = stream.maxFrameBytes;
        opts.overflowPolicy = ::rosa::direct::OverflowPolicy::kDropOldest;
        auto pub = (*domain)->openPublisher<FramePayload>(*channel, opts);
        if (!pub)
            return tl::make_unexpected(mapDirectError(pub.error()));
        auto reg = DirectDirectory::announce(**domain, channelName);
        return std::shared_ptr<FrameWriter>(new FrameWriter(
            std::move(*domain), std::move(*pub), std::move(reg), makeInlineString<kMaxCameraIdLength>(cameraId),
            makeInlineString<kMaxStreamIdLength>(stream.descriptor.streamId)));
    }

    tl::expected<Loan<CameraFrame>, TransportFailure> loan(uint64_t bytes) {
        auto loaned = publisher_.loanForOverwrite(bytes);
        if (!loaned)
            return tl::make_unexpected(mapDirectError(loaned.error()));
        CameraFrame view;
        CameraFrameBinder::bind(view, loaned->elements());
        view.cameraId = cameraId_;
        view.streamId = streamId_;
        const CameraId cameraId = cameraId_;
        const StreamId streamId = streamId_;
        return makeFramedLoan<FrameHeader, uint8_t, CameraFrame>(
            std::move(*loaned), std::move(view), this, [cameraId, streamId](FrameHeader& header, CameraFrame& frame) {
                frame.cameraId = cameraId;
                frame.streamId = streamId;
                if (!frame.valid())
                    return false;
                header.cameraId = frame.cameraId;
                header.streamId = frame.streamId;
                header.frameId = frame.frameId;
                header.sequence = frame.sequence;
                header.sampledAt = frame.sampledAt;
                header.calibrationRevision = frame.calibrationRevision;
                header.widthPx = frame.widthPx;
                header.heightPx = frame.heightPx;
                header.encoding = frame.encoding;
                header.rowStrideBytes = frame.rowStrideBytes;
                header.syncGroupId = CameraFrameBinder::syncGroupId(frame);
                return true;
            });
    }

    const void* owner() const noexcept {
        return this;
    }

    void close() noexcept {
        directoryReg_.release();
        publisher_.close();
    }

   private:
    FrameWriter(std::shared_ptr<::rosa::direct::Domain> domain, ::rosa::direct::Publisher<FramePayload> publisher,
                DirectDirectoryRegistration directoryReg, CameraId cameraId, StreamId streamId)
        : domain_(std::move(domain)),
          publisher_(std::move(publisher)),
          directoryReg_(std::move(directoryReg)),
          cameraId_(cameraId),
          streamId_(streamId) {
    }

    std::shared_ptr<::rosa::direct::Domain> domain_;
    ::rosa::direct::Publisher<FramePayload> publisher_;
    DirectDirectoryRegistration directoryReg_;
    const CameraId cameraId_;
    const StreamId streamId_;
};

class CameraPort final : public CameraServantPort {
   public:
    CameraPort(std::string cameraId, std::vector<std::string> streamIds,
               std::vector<std::shared_ptr<FrameWriter>> frames, std::shared_ptr<InfoStream> info,
               std::shared_ptr<StatusStream> status, std::shared_ptr<CalibrationStream> calibration)
        : cameraId_(std::move(cameraId)),
          streamIds_(std::move(streamIds)),
          frames_(std::move(frames)),
          info_(std::move(info)),
          status_(std::move(status)),
          calibration_(std::move(calibration)) {
    }

    tl::expected<Loan<CameraFrame>, FailureType> loanFrame(size_t stream, uint64_t bytes) override {
        return frames_.at(stream)->loan(bytes);
    }
    tl::optional<size_t> streamOf(const Loan<CameraFrame>& frame) const override {
        for (size_t stream = 0; stream < frames_.size(); ++stream)
            if (DirectChannelAccess::ownedBy(frame, frames_[stream]->owner()))
                return stream;
        return tl::nullopt;
    }
    tl::expected<void, FailureType> writeFrame(Loan<CameraFrame>&& frame) override {
        if (!streamOf(frame))
            return failure(TransportError::kProtocol);
        return DirectChannelAccess::writeLoan(std::move(frame));
    }
    tl::expected<::rosa::hardware::direct::Reader<CameraFrame>, FailureType> openFrames(size_t stream) override {
        return openIceoryx2CameraFrames(cameraId_, streamIds_.at(stream));
    }
    tl::expected<void, FailureType> writeStatus(const CameraStatus& status) override {
        CameraStatusWire wire;
        if (!toWire(status, wire))
            return failure(TransportError::kProtocol);
        return status_->write(wire);
    }
    tl::expected<void, FailureType> writeCalibration(const tl::optional<CameraCalibration>& calibration) override {
        CameraCalibrationWire wire;
        if (!toWire(calibration, wire))
            return failure(TransportError::kProtocol);
        return calibration_->write(wire);
    }
    void close() noexcept {
        for (const auto& writer : frames_)
            writer->close();
        info_->close();
        status_->close();
        calibration_->close();
    }

   private:
    const std::string cameraId_;
    const std::vector<std::string> streamIds_;
    const std::vector<std::shared_ptr<FrameWriter>> frames_;
    const std::shared_ptr<InfoStream> info_;
    const std::shared_ptr<StatusStream> status_;
    const std::shared_ptr<CalibrationStream> calibration_;
};

tl::optional<std::vector<std::string_view>> viewsOf(const StreamIds& ids) {
    if (!ids.isValid())
        return tl::nullopt;
    std::vector<std::string_view> views;
    views.reserve(ids.size());
    for (const auto& id : ids.view()) {
        if (!id.isValid())
            return tl::nullopt;
        views.push_back(id.view());
    }
    return views;
}

template <class ReplyWithDomain>
void fillCameraFailure(ReplyWithDomain& reply, const CameraService::OpFailureType& error) {
    reply.accepted = 0;
    if (auto domain = error.getIf<CameraError>()) {
        reply.hasDomainError = 1;
        reply.domainError = static_cast<int32_t>(*domain);
    } else if (auto transport = error.getIf<TransportError>()) {
        reply.hasDomainError = 0;
        reply.transportError = static_cast<int32_t>(*transport);
    } else {
        reply.hasDomainError = 0;
        reply.transportError = static_cast<int32_t>(TransportError::kUnknown);
    }
}
} // namespace

struct CameraServiceIceoryx2Host::Impl {
    Impl(std::shared_ptr<CameraServant> hosted, CameraHostOptions opts) : servant(std::move(hosted)), options(opts) {
    }

    template <class Result>
    static void answer(Reply& reply, const Result& result) {
        if (result)
            reply.accepted = 1;
        else
            ::rosa::hardware::direct::detail::fail(reply, result.error());
    }

    tl::expected<void, FailureType> open() {
        const auto& id = servant->cameraId();
        const StreamSizing sizing{options.maxReaders, 2, options.maxLeases};
        std::vector<std::string> streamIds;
        std::vector<std::shared_ptr<FrameWriter>> frames;

        auto info = InfoStream::open(cameraInfoName(id), sizing);
        if (!info)
            return tl::make_unexpected(info.error());
        CameraDescriptorWire infoWire;
        auto described = servant->queryDescriptor(id);
        if (!described || !*described || !toWire(**described, infoWire))
            return failure(TransportError::kProtocol);
        if (auto written = (*info)->write(infoWire); !written)
            return written;

        auto status = StatusStream::open(cameraStatusName(id), sizing);
        if (!status)
            return tl::make_unexpected(status.error());
        auto calibration = CalibrationStream::open(cameraCalibrationName(id), sizing);
        if (!calibration)
            return tl::make_unexpected(calibration.error());

        for (const auto& stream : servant->description().streams) {
            const auto& streamId = stream.descriptor.streamId;
            auto writer = FrameWriter::open(id, stream, options);
            if (!writer)
                return tl::make_unexpected(writer.error());
            streamIds.push_back(streamId);
            frames.push_back(std::move(*writer));
        }

        port = std::make_shared<CameraPort>(id, std::move(streamIds), std::move(frames), std::move(*info),
                                            std::move(*status), std::move(*calibration));

        if (auto ready = responder.open(options.maxProxies, ::rosa::hardware::kCameraServiceServiceName); !ready)
            return ready;

        CameraServant* camera = servant.get();
        const std::string cameraId = id;
        const bool attached =
            static_cast<bool>(responder.attach<StreamId, StreamProfileReply>(
                cameraName(id, kCameraQueryStreamProfile), kCameraQueryStreamProfile.name,
                [camera, cameraId](const StreamId& request, StreamProfileReply& reply) {
                    const StreamId streamId = request;
                    if (!streamId.isValid()) {
                        reply.transportError = static_cast<int32_t>(TransportError::kProtocol);
                        return;
                    }
                    auto profile = camera->queryStreamProfile(cameraId, streamId.view());
                    if (!profile) {
                        fillCameraFailure(reply, profile.error());
                        return;
                    }
                    if (!toWire(*profile, reply.profile)) {
                        reply.transportError = static_cast<int32_t>(TransportError::kProtocol);
                        return;
                    }
                    reply.accepted = 1;
                })) &&
            static_cast<bool>(responder.attach<SetStreamProfileRequest, Reply>(
                cameraName(id, kCameraSetStreamProfile), kCameraSetStreamProfile.name,
                [camera, cameraId](const SetStreamProfileRequest& request, Reply& reply) {
                    const SetStreamProfileRequest local = request;
                    if (!local.streamId.isValid()) {
                        reply.transportError = static_cast<int32_t>(TransportError::kProtocol);
                        return;
                    }
                    auto profile = fromWire(local.profile);
                    if (!profile) {
                        reply.transportError = static_cast<int32_t>(TransportError::kProtocol);
                        return;
                    }
                    answer(reply, camera->setStreamProfile(cameraId, local.streamId.view(), *profile));
                })) &&
            static_cast<bool>(responder.attach<CameraLeaseRequest, CameraLeaseReply>(
                cameraName(id, kCameraUpsertLease), kCameraUpsertLease.name,
                [camera](const CameraLeaseRequest& request, CameraLeaseReply& reply) {
                    const CameraLeaseRequest local = request;
                    auto views = viewsOf(local.streamIds);
                    if (!views || local.ttlNs <= 0) {
                        reply.transportError = static_cast<int32_t>(TransportError::kProtocol);
                        return;
                    }
                    auto gen = ServantAccess::upsertCameraLease(*camera, local.clientSessionId, local.requestId, *views,
                                                                std::chrono::nanoseconds(local.ttlNs));
                    if (!gen) {
                        reply.accepted = 0;
                        reply.hasDomainError = 1;
                        reply.domainError = static_cast<int32_t>(gen.error());
                        return;
                    }
                    reply.accepted = 1;
                    reply.hostGeneration = *gen;
                }));
        if (!attached)
            return failure(TransportError::kDisconnected);
        if (!ServantAccess::attach(*servant, port))
            return failure(TransportError::kProtocol);
        if (auto started = responder.start(); !started)
            return started;

        {
            std::lock_guard<std::mutex> lock(leaseMutex);
            stoppingLeaseSweeper = false;
        }
        leaseThread = std::thread([this] { sweepLoop(); });
        return {};
    }

    void sweepLoop() {
        std::unique_lock<std::mutex> lock(leaseMutex);
        while (!stoppingLeaseSweeper) {
            leaseCv.wait_for(lock, std::chrono::milliseconds(500), [this] { return stoppingLeaseSweeper; });
            if (stoppingLeaseSweeper)
                break;
            lock.unlock();
            ServantAccess::expireCameraLeases(*servant);
            lock.lock();
        }
    }

    void close() noexcept {
        {
            std::lock_guard<std::mutex> lock(leaseMutex);
            stoppingLeaseSweeper = true;
        }
        leaseCv.notify_all();
        if (leaseThread.joinable())
            leaseThread.join();
        responder.close();
        if (port) {
            ServantAccess::detach(*servant, *port);
            port->close();
            port.reset();
        }
    }

    const std::shared_ptr<CameraServant> servant;
    const CameraHostOptions options;
    std::shared_ptr<CameraPort> port;
    Iceoryx2Responder responder;
    std::mutex leaseMutex;
    std::condition_variable leaseCv;
    bool stoppingLeaseSweeper{false};
    std::thread leaseThread;
    std::atomic<bool> running{false};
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
        return failure(TransportError::kProtocol);
    const auto& options = impl_->options;
    if (!validDescription(impl_->servant->description()) || options.maxReaders == 0 || options.queueDepth == 0 ||
        options.maxLeases == 0 || options.maxLoans == 0 || options.maxProxies == 0)
        return failure(TransportError::kProtocol);
    auto opened = impl_->open();
    if (!opened) {
        impl_->close();
        return opened;
    }
    impl_->running.store(true, std::memory_order_release);
    return {};
}

void CameraServiceIceoryx2Host::stop() noexcept {
    impl_->running.store(false, std::memory_order_release);
    impl_->close();
}

bool CameraServiceIceoryx2Host::running() const noexcept {
    return impl_->running.load(std::memory_order_acquire);
}

std::string_view CameraServiceIceoryx2Host::servicePrefix() noexcept {
    return kCameraPrefix;
}

} // namespace rosa::hardware::direct::detail
