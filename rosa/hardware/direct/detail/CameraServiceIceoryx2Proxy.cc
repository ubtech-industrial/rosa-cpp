#include "rosa/hardware/direct/detail/CameraServiceIceoryx2Proxy.h"

#include <unistd.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <condition_variable>
#include <map>
#include <mutex>
#include <set>
#include <thread>
#include <utility>

#include "rosa/hardware/detail/CameraServiceGatewayProxy.h"
#include "rosa/hardware/direct/detail/CameraCapture.h"
#include "rosa/hardware/direct/detail/CameraWire.h"
#include "rosa/hardware/direct/detail/Iceoryx2Devices.h"
#include "rosa/hardware/direct/detail/Iceoryx2Protocol.h"
#include "rosa/hardware/direct/detail/Iceoryx2Streams.h"

namespace rosa::hardware::direct::detail {

inline bool wellFormed(const StreamProfileReply& reply) noexcept {
    return reply.accepted <= 1 && reply.hasDomainError <= 1;
}
inline bool wellFormed(const CameraLeaseReply& reply) noexcept {
    return reply.accepted <= 1 && reply.hasDomainError <= 1;
}

namespace {
using ::rosa::hardware::direct::Reader;
using TransportError = ::rosa::remote::TransportError;
using TransportFailure = ::rosa::ErrorInfo<TransportError>;

using StatusFeed = StateFeed<CameraStatusWire, CameraStatus>;
using CalibrationFeed = StateFeed<CameraCalibrationWire, tl::optional<CameraCalibration>>;

struct Link : RequestLink {
    std::unique_ptr<RequestClient<StreamId, StreamProfileReply>> queryProfile;
    std::unique_ptr<RequestClient<SetStreamProfileRequest, Reply>> setProfile;
    std::unique_ptr<RequestClient<CameraLeaseRequest, CameraLeaseReply>> upsertLease;
};

bool validCameraId(std::string_view cameraId) noexcept {
    return !cameraId.empty() && cameraId.size() <= kMaxCameraIdLength;
}

CameraService::OpFailureType mapLookupFailure(const TransportFailure& error) {
    const auto reason = transportReason(error);
    if (reason == TransportError::kDisconnected)
        return CameraService::OpFailureType(CameraError::kCameraNotFound);
    return CameraService::OpFailureType(reason, error.code(), error.message());
}

CameraService::OpFailureType mapTransportOnly(const TransportFailure& error) {
    return CameraService::OpFailureType(transportReason(error), error.code(), error.message());
}

tl::expected<std::vector<std::string>, CameraError> validateStreams(const CameraDescriptor& desc,
                                                                    gsl::span<const std::string_view> ids) {
    if (ids.empty())
        return tl::make_unexpected(CameraError::kInvalidParameters);
    std::vector<std::string> out;
    out.reserve(ids.size());
    for (const auto& id : ids) {
        if (id.empty())
            return tl::make_unexpected(CameraError::kInvalidParameters);
        const bool known = std::any_of(desc.supportedStreams.begin(), desc.supportedStreams.end(),
                                       [&](const StreamDescriptor& s) { return s.streamId == id; });
        if (!known)
            return tl::make_unexpected(CameraError::kStreamNotFound);
        if (std::find(out.begin(), out.end(), id) != out.end())
            return tl::make_unexpected(CameraError::kInvalidParameters);
        out.emplace_back(id);
    }
    return out;
}

uint64_t nextClientSessionId() noexcept {
    static std::atomic<uint64_t> counter{1};
    const uint64_t pid = static_cast<uint64_t>(::getpid()) & 0xFFFFFFFFULL;
    uint64_t seq = counter.fetch_add(1, std::memory_order_relaxed) & 0xFFFFFFFFULL;
    if (seq == 0)
        seq = counter.fetch_add(1, std::memory_order_relaxed) & 0xFFFFFFFFULL;
    const uint64_t id = (pid << 32) | seq;
    return id != 0 ? id : 1ULL;
}

struct CameraLeaseBucket {
    std::map<uint64_t, std::vector<std::string>> tickets;
    bool dirtyRelease{false};
};
} // namespace

struct CameraServiceIceoryx2Proxy::Impl : std::enable_shared_from_this<CameraServiceIceoryx2Proxy::Impl> {
    explicit Impl(CameraProxyOptions opts)
        : options(opts),
          clientSessionId(nextClientSessionId()),
          directory(kCameraPrefix, kCameraInfo, kMaxCameraIdLength),
          infos([](std::string_view id) { return openIceoryx2CameraInfo(id); },
                [](const CameraDescriptorWire& wire, std::string_view id) {
                    auto info = fromWire(wire);
                    return info && info->cameraId == id ? info : tl::nullopt;
                },
                opts.replyTimeout),
          links([](std::string_view id, std::string_view leaf) { return cameraName(id, leaf); },
                [this](std::string_view id) { infos.forget(id); }, ::rosa::hardware::kCameraServiceServiceName) {
    }

    ~Impl() {
        {
            std::lock_guard<std::mutex> lock(leaseMutex);
            stoppingLeaseThread = true;
        }
        leaseCv.notify_all();
        if (leaseThread.joinable())
            leaseThread.join();
    }

    template <class Payload, class Response, class OnReply>
    auto request(std::string_view cameraId, std::unique_ptr<RequestClient<Payload, Response>> Link::* client,
                 RpcMethodDescriptor method, const Payload& payload, OnReply onReply) {
        return links.request(cameraId, client, method, payload, options.replyTimeout, std::move(onReply));
    }

    Expected<std::shared_ptr<StatusFeed>> statusFeed(std::string_view cameraId) {
        const std::string id(cameraId);
        return statusFeeds.get(id, [id] {
            return openFeed<CameraStatusWire, CameraStatus>(
                openIceoryx2CameraStatus(id), [id](const CameraStatusWire& wire) {
                    auto status = fromWire(wire);
                    return status && status->cameraId == id ? status : tl::nullopt;
                });
        });
    }

    Expected<std::shared_ptr<CalibrationFeed>> calibrationFeed(std::string_view cameraId) {
        const std::string id(cameraId);
        return calibrationFeeds.get(id, [id] {
            return openFeed<CameraCalibrationWire, tl::optional<CameraCalibration>>(
                openIceoryx2CameraCalibration(id), [](const CameraCalibrationWire& wire) { return fromWire(wire); });
        });
    }

    CameraResult sendLeaseRpc(std::string_view cameraId, uint64_t requestId, const std::set<std::string>& streamSet) {
        CameraLeaseRequest req;
        req.clientSessionId = clientSessionId;
        req.requestId = requestId;
        req.ttlNs = std::chrono::duration_cast<std::chrono::nanoseconds>(options.leaseTtl).count();
        for (const auto& s : streamSet) {
            StreamId id;
            if (!id.tryAssign(s) || !req.streamIds.tryPushBack(id))
                return tl::make_unexpected(OpFailureType(CameraError::kInvalidParameters));
        }
        auto result = request(
            cameraId, &Link::upsertLease, kCameraUpsertLease, req, [](const CameraLeaseReply& reply) -> CameraResult {
                if (reply.accepted)
                    return {};
                if (reply.hasDomainError) {
                    if (!knownDomain<CameraError>(reply.domainError))
                        return tl::make_unexpected(OpFailureType(TransportError::kProtocol));
                    return tl::make_unexpected(OpFailureType(static_cast<CameraError>(reply.domainError)));
                }
                return tl::make_unexpected(OpFailureType(replyTransportError(reply.transportError)));
            });
        if (!result)
            return tl::make_unexpected(mapLookupFailure(result.error()));
        return *result;
    }

    void ensureLeaseThreadLocked() {
        if (!leaseThreadStarted && !stoppingLeaseThread) {
            leaseThreadStarted = true;
            leaseThread = std::thread([this] { leaseLoop(); });
        }
    }

    void leaseLoop() {
        const auto renewPeriod = std::max(std::chrono::milliseconds(200), options.leaseTtl / 3);
        for (;;) {
            std::vector<std::string> cameras;
            bool done = false;
            {
                std::unique_lock<std::mutex> lock(leaseMutex);
                if (!stoppingLeaseThread) {
                    leaseCv.wait_for(lock, renewPeriod, [this] {
                        if (stoppingLeaseThread)
                            return true;
                        for (const auto& [cam, bucket] : leaseBuckets)
                            if (bucket.dirtyRelease)
                                return true;
                        return false;
                    });
                }
                done = stoppingLeaseThread;
                cameras.reserve(leaseBuckets.size());
                for (const auto& [cam, bucket] : leaseBuckets)
                    cameras.push_back(cam);
            }

            for (const auto& cam : cameras) {
                std::lock_guard<std::mutex> rpcLock(leaseRpcMutex);
                std::set<std::string> unionSet;
                uint64_t reqId = 0;
                bool shouldSend = false;
                {
                    std::lock_guard<std::mutex> lock(leaseMutex);
                    auto it = leaseBuckets.find(cam);
                    if (it == leaseBuckets.end())
                        continue;
                    if (!stoppingLeaseThread) {
                        for (const auto& [token, streams] : it->second.tickets)
                            unionSet.insert(streams.begin(), streams.end());
                    }
                    if (unionSet.empty()) {
                        if (it->second.dirtyRelease || stoppingLeaseThread) {
                            reqId = nextRequestId.fetch_add(1, std::memory_order_relaxed);
                            shouldSend = true;
                        }
                        leaseBuckets.erase(it);
                    } else {
                        it->second.dirtyRelease = false;
                        reqId = nextRequestId.fetch_add(1, std::memory_order_relaxed);
                        shouldSend = true;
                    }
                }
                if (shouldSend)
                    (void)sendLeaseRpc(cam, reqId, unionSet);
            }
            if (done)
                break;
        }
    }

    tl::expected<std::shared_ptr<void>, OpFailureType> acquireRemoteLease(const std::string& cameraId,
                                                                          const std::vector<std::string>& streams) {
        std::lock_guard<std::mutex> rpcLock(leaseRpcMutex);
        uint64_t token = 0;
        uint64_t reqId = 0;
        std::set<std::string> unionSet;
        {
            std::lock_guard<std::mutex> lock(leaseMutex);
            token = ++nextTicketToken;
            auto& bucket = leaseBuckets[cameraId];
            bucket.tickets.emplace(token, streams);
            bucket.dirtyRelease = false;
            for (const auto& [t, list] : bucket.tickets)
                unionSet.insert(list.begin(), list.end());
            reqId = nextRequestId.fetch_add(1, std::memory_order_relaxed);
            ensureLeaseThreadLocked();
        }
        auto res = sendLeaseRpc(cameraId, reqId, unionSet);
        if (!res) {
            std::lock_guard<std::mutex> lock(leaseMutex);
            auto it = leaseBuckets.find(cameraId);
            if (it != leaseBuckets.end()) {
                it->second.tickets.erase(token);
                if (it->second.tickets.empty())
                    leaseBuckets.erase(it);
            }
            return tl::make_unexpected(res.error());
        }
        auto owner = shared_from_this();
        struct Guard {
            Guard(std::shared_ptr<Impl> i, std::string cam, uint64_t tok)
                : impl(std::move(i)), cameraId(std::move(cam)), token(tok) {
            }
            Guard(const Guard&) = delete;
            Guard& operator=(const Guard&) = delete;
            ~Guard() {
                if (impl)
                    impl->releaseRemoteLease(cameraId, token);
            }
            std::shared_ptr<Impl> impl;
            std::string cameraId;
            uint64_t token;
        };
        return std::make_shared<Guard>(std::move(owner), cameraId, token);
    }

    void releaseRemoteLease(const std::string& cameraId, uint64_t token) noexcept {
        // Synchronously push the updated/empty lease before returning from close() so
        // callers invoking setStreamProfile() or re-opening streams immediately after
        // CameraFrameStream::close() do not race with an async background release.
        std::lock_guard<std::mutex> rpcLock(leaseRpcMutex);
        std::set<std::string> unionSet;
        uint64_t reqId = 0;
        bool shouldSend = false;
        {
            std::lock_guard<std::mutex> lock(leaseMutex);
            auto it = leaseBuckets.find(cameraId);
            if (it == leaseBuckets.end())
                return;
            it->second.tickets.erase(token);
            if (stoppingLeaseThread) {
                it->second.dirtyRelease = true;
                return;
            }
            for (const auto& [t, list] : it->second.tickets)
                unionSet.insert(list.begin(), list.end());
            reqId = nextRequestId.fetch_add(1, std::memory_order_relaxed);
            shouldSend = true;
            if (unionSet.empty())
                leaseBuckets.erase(it);
            else
                it->second.dirtyRelease = false;
        }
        if (shouldSend) {
            auto res = sendLeaseRpc(cameraId, reqId, unionSet);
            if (!res) {
                std::lock_guard<std::mutex> lock(leaseMutex);
                if (!stoppingLeaseThread) {
                    auto& bucket = leaseBuckets[cameraId];
                    bucket.dirtyRelease = true;
                }
                leaseCv.notify_all();
            }
        }
    }

    const CameraProxyOptions options;
    const uint64_t clientSessionId;
    std::atomic<uint64_t> nextRequestId{1};
    DeviceDirectory<CameraDescriptorWire> directory;
    DeviceInfos<CameraDescriptorWire, CameraDescriptor> infos;
    RequestLinks<Link> links;
    SharedFeeds<StatusFeed> statusFeeds;
    SharedFeeds<CalibrationFeed> calibrationFeeds;

    // Lock order: leaseRpcMutex (outer) -> leaseMutex (inner).
    std::mutex leaseRpcMutex;
    std::mutex leaseMutex;
    std::condition_variable leaseCv;
    uint64_t nextTicketToken{0};
    std::map<std::string, CameraLeaseBucket> leaseBuckets;
    bool leaseThreadStarted{false};
    bool stoppingLeaseThread{false};
    std::thread leaseThread;
};

CameraServiceIceoryx2Proxy::CameraServiceIceoryx2Proxy(CameraProxyOptions options)
    : impl_(std::make_shared<Impl>(options)) {
}

CameraServiceIceoryx2Proxy::~CameraServiceIceoryx2Proxy() = default;

tl::expected<std::vector<CameraDescriptor>, CameraService::FailureType> CameraServiceIceoryx2Proxy::listDescriptors()
    const {
    auto ids = impl_->directory.list();
    if (!ids)
        return tl::make_unexpected(ids.error());
    return impl_->infos.list(*ids);
}

tl::expected<tl::optional<CameraDescriptor>, CameraService::FailureType> CameraServiceIceoryx2Proxy::queryDescriptor(
    std::string_view cameraId) const {
    if (!validCameraId(cameraId))
        return transportFailure(TransportError::kProtocol);
    return impl_->infos.read(cameraId);
}

tl::expected<CameraStatusView, CameraService::OpFailureType> CameraServiceIceoryx2Proxy::observeStatus(
    std::string_view cameraId) const {
    if (!validCameraId(cameraId))
        return tl::make_unexpected(OpFailureType(TransportError::kProtocol));
    auto info = impl_->infos.present(cameraId);
    if (!info)
        return tl::make_unexpected(mapLookupFailure(info.error()));
    auto feed = impl_->statusFeed(cameraId);
    if (!feed) {
        if (transportReason(feed.error()) == TransportError::kDisconnected)
            impl_->infos.forget(cameraId);
        return tl::make_unexpected(mapLookupFailure(feed.error()));
    }
    return (*feed)->source.view(*feed);
}

tl::expected<CameraCalibrationView, CameraService::OpFailureType> CameraServiceIceoryx2Proxy::observeCalibration(
    std::string_view cameraId) const {
    if (!validCameraId(cameraId))
        return tl::make_unexpected(OpFailureType(TransportError::kProtocol));
    auto info = impl_->infos.present(cameraId);
    if (!info)
        return tl::make_unexpected(mapLookupFailure(info.error()));
    auto feed = impl_->calibrationFeed(cameraId);
    if (!feed) {
        if (transportReason(feed.error()) == TransportError::kDisconnected)
            impl_->infos.forget(cameraId);
        return tl::make_unexpected(mapLookupFailure(feed.error()));
    }
    return (*feed)->source.view(*feed);
}

tl::expected<CameraFrameStream, CameraService::OpFailureType> CameraServiceIceoryx2Proxy::observeFrames(
    std::string_view cameraId, gsl::span<const std::string_view> streamIds) const {
    if (!validCameraId(cameraId))
        return tl::make_unexpected(OpFailureType(TransportError::kProtocol));
    auto info = impl_->infos.present(cameraId);
    if (!info)
        return tl::make_unexpected(mapLookupFailure(info.error()));
    auto streams = validateStreams(*info, streamIds);
    if (!streams)
        return tl::make_unexpected(OpFailureType(streams.error()));

    std::vector<Reader<CameraFrame>> readers;
    readers.reserve(streams->size());
    for (const auto& streamId : *streams) {
        auto reader = openIceoryx2CameraFrames(cameraId, streamId);
        if (!reader) {
            if (transportReason(reader.error()) == TransportError::kDisconnected)
                impl_->infos.forget(cameraId);
            return tl::make_unexpected(mapLookupFailure(reader.error()));
        }
        readers.push_back(std::move(*reader));
    }

    auto guard = impl_->acquireRemoteLease(std::string(cameraId), *streams);
    if (!guard)
        return tl::make_unexpected(guard.error());

    auto stream = CameraFrameStreamAccess::make(std::move(readers), std::move(*guard));
    if (!stream)
        return tl::make_unexpected(mapTransportOnly(stream.error()));
    return std::move(*stream);
}

tl::expected<CameraFrameSet, CameraService::OpFailureType> CameraServiceIceoryx2Proxy::captureFrames(
    std::string_view cameraId, gsl::span<const std::string_view> streamIds,
    tl::optional<std::chrono::nanoseconds> timeout) const {
    if (timeout && *timeout <= std::chrono::nanoseconds::zero())
        return tl::make_unexpected(OpFailureType(CameraError::kInvalidParameters));
    const auto effectiveTimeout = timeout ? *timeout : kDefaultCaptureTimeout;
    const auto deadline = std::chrono::steady_clock::now() + effectiveTimeout;
    auto stream = observeFrames(cameraId, streamIds);
    if (!stream)
        return tl::make_unexpected(stream.error());
    const auto remaining = deadline - std::chrono::steady_clock::now();
    if (remaining <= std::chrono::nanoseconds::zero())
        return tl::make_unexpected(OpFailureType(CameraError::kTimeout));
    auto frameSet = stream->read(remaining);
    if (!frameSet) {
        const auto reason = transportReason(frameSet.error());
        if (reason == TransportError::kTimeout)
            return tl::make_unexpected(OpFailureType(CameraError::kTimeout));
        return tl::make_unexpected(mapTransportOnly(frameSet.error()));
    }
    return std::move(*frameSet);
}

tl::expected<StreamProfile, CameraService::OpFailureType> CameraServiceIceoryx2Proxy::queryStreamProfile(
    std::string_view cameraId, std::string_view streamId) const {
    if (!validCameraId(cameraId))
        return tl::make_unexpected(OpFailureType(TransportError::kProtocol));
    StreamId id;
    if (streamId.empty() || !id.tryAssign(streamId))
        return tl::make_unexpected(OpFailureType(CameraError::kStreamNotFound));
    auto result =
        impl_->request(cameraId, &Link::queryProfile, kCameraQueryStreamProfile, id,
                       [](const StreamProfileReply& reply) -> tl::expected<StreamProfile, OpFailureType> {
                           if (reply.accepted) {
                               auto profile = fromWire(reply.profile);
                               if (!profile)
                                   return tl::make_unexpected(OpFailureType(TransportError::kProtocol));
                               return std::move(*profile);
                           }
                           if (reply.hasDomainError) {
                               if (!knownDomain<CameraError>(reply.domainError))
                                   return tl::make_unexpected(OpFailureType(TransportError::kProtocol));
                               return tl::make_unexpected(OpFailureType(static_cast<CameraError>(reply.domainError)));
                           }
                           return tl::make_unexpected(OpFailureType(replyTransportError(reply.transportError)));
                       });
    if (!result)
        return tl::make_unexpected(mapLookupFailure(result.error()));
    return std::move(*result);
}

CameraResult CameraServiceIceoryx2Proxy::setStreamProfile(std::string_view cameraId, std::string_view streamId,
                                                          const StreamProfile& profile) {
    if (!validCameraId(cameraId))
        return tl::make_unexpected(OpFailureType(TransportError::kProtocol));
    if (profile.widthPx == 0 || profile.heightPx == 0 || !std::isfinite(profile.frameRateHz) ||
        profile.frameRateHz <= 0.0 || profile.encoding.empty())
        return tl::make_unexpected(OpFailureType(CameraError::kInvalidParameters));
    SetStreamProfileRequest req;
    if (streamId.empty() || !req.streamId.tryAssign(streamId))
        return tl::make_unexpected(OpFailureType(CameraError::kStreamNotFound));
    if (!toWire(profile, req.profile))
        return tl::make_unexpected(OpFailureType(CameraError::kUnsupportedProfile));
    auto result = impl_->request(cameraId, &Link::setProfile, kCameraSetStreamProfile, req,
                                 [](const Reply& reply) { return resultOf<CameraError>(reply); });
    if (!result)
        return tl::make_unexpected(mapLookupFailure(result.error()));
    return *result;
}

} // namespace rosa::hardware::direct::detail
