#pragma once

#include <stdint.h>

#include <memory>
#include <tl/expected.hpp>

#include "rosa/ErrorHandling.h"
#include "rosa/hardware/direct/Lidar2dServant.h"

namespace rosa::hardware::direct::detail {

// Transport sizing. Shared memory for scans is about
// maxBeams * 4 bytes * 2 (with intensities) * (maxReaders * (queueDepth + maxLeases) + maxLoans + 1).
struct Lidar2DHostOptions {
    // Concurrent scan readers across all processes, getLatestScan included.
    uint32_t maxReaders{8};
    // Scans queued per reader before the oldest is overwritten.
    uint32_t queueDepth{2};
    // Leases one reader may hold at once.
    uint32_t maxLeases{2};
    // Scans the scanner may hold loaned and unwritten at once.
    uint32_t maxLoans{2};
    // Proxies that may call each method at once. Only proxies that call a
    // method take a place, per method called; discovering, reading the
    // status and scans take none.
    uint32_t maxProxies{16};
};

// Serves a Lidar2DSensorServant to other processes over iceoryx2. The scan
// writer is attached to the servant, so loanScan() lends shared memory every
// reader, local or remote, reads in place; the description and status are
// copied into history-1 streams; every other method is one request-response
// service, answered on one request thread that calls the servant. A servant
// is served by at most one host at a time. start/stop are serialized by the
// owner.
class Lidar2DSensorServiceIceoryx2Host final {
   public:
    using FailureType = Failure<TransportError>;

    explicit Lidar2DSensorServiceIceoryx2Host(std::shared_ptr<Lidar2DSensorServant> servant,
                                              Lidar2DHostOptions options = {});
    Lidar2DSensorServiceIceoryx2Host(const Lidar2DSensorServiceIceoryx2Host&) = delete;
    Lidar2DSensorServiceIceoryx2Host& operator=(const Lidar2DSensorServiceIceoryx2Host&) = delete;
    ~Lidar2DSensorServiceIceoryx2Host();

    // kInvalidArgument for a zero option or a description that is not valid:
    // an empty or overlong id or text, frequencies that are not finite and
    // positive or out of order, ranges that are negative, not finite or out of
    // order, or no beams. kFailedPrecondition without a servant or when
    // another host serves it.
    ::tl::expected<void, FailureType> start();
    // Detaches from the servant; scans still loaned then fail to write.
    // Readers keep their leases; the status view turns stale.
    void stop() noexcept;
    bool running() const noexcept;

   private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace rosa::hardware::direct::detail
