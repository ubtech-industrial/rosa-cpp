#pragma once

#include <stdint.h>

#include <memory>
#include <string_view>
#include <tl/expected.hpp>

#include "rosa/ErrorHandling.h"
#include "rosa/hardware/direct/CameraServant.h"

namespace rosa::hardware::direct::detail {

// Transport sizing, the same for every stream. Shared memory per stream is about
// maxFrameBytes * (maxReaders * (queueDepth + maxLeases) + maxLoans).
struct CameraHostOptions {
    // Concurrent readers per stream across all processes, captureFrame included.
    uint32_t maxReaders{4};
    // Frames queued per reader before the oldest is overwritten.
    uint32_t queueDepth{2};
    // Leases one reader may hold at once.
    uint32_t maxLeases{2};
    // Frames per stream the camera may hold loaned and unwritten at once.
    uint32_t maxLoans{2};
    // Proxies that may call the camera's methods at once. Only proxies that
    // call a method take a place, per method called; discovering, reading
    // states and frames take none.
    uint32_t maxProxies{16};
};

// Serves a CameraServant to other processes over iceoryx2. Each stream's frame
// writer is attached to the servant, so loanFrame() lends shared memory every
// reader, local or remote, reads in place; the device description, status,
// settings and calibration are copied into history-1 streams; every other
// method of the camera is one request-response service, answered on one
// request thread that calls the servant. A servant is served by at most one host at a time. start/stop are
// serialized by the owner.
class CameraServiceIceoryx2Host final {
   public:
    using FailureType = Failure<TransportError>;

    explicit CameraServiceIceoryx2Host(std::shared_ptr<CameraServant> servant, CameraHostOptions options = {});
    CameraServiceIceoryx2Host(const CameraServiceIceoryx2Host&) = delete;
    CameraServiceIceoryx2Host& operator=(const CameraServiceIceoryx2Host&) = delete;
    ~CameraServiceIceoryx2Host();

    // kInvalidArgument for a zero option or a description beyond the
    // transport limits or inconsistent: an empty camera id, no streams, an
    // empty or duplicate stream id, a zero maxFrameBytes, a profile of another
    // stream type or viewpoint, a start profile not among the profiles, a
    // gain that is not finite or invalid calibration data.
    // kFailedPrecondition without a servant or when another host serves it.
    ::tl::expected<void, FailureType> start();
    // Detaches from the servant; frames still loaned then fail to write.
    // Readers keep their leases; state views turn stale.
    void stop() noexcept;
    bool running() const noexcept;

    // The iceoryx2 name prefix every camera of this host is served under. The
    // publication advertises it as the endpoint locator's service name.
    static std::string_view servicePrefix() noexcept;

   private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace rosa::hardware::direct::detail
