#pragma once

#include <stdint.h>

#include <memory>
#include <tl/expected.hpp>

#include "rosa/ErrorHandling.h"
#include "rosa/hardware/direct/ChassisServant.h"

namespace rosa::hardware::direct::detail {

struct ChassisHostOptions {
    // Concurrent readers of each stream across all processes,
    // getLatestOdometry included.
    uint32_t maxReaders{8};
    // Estimates queued per reader before the oldest is overwritten.
    uint32_t queueDepth{8};
    // Leases one reader may hold at once.
    uint32_t maxLeases{2};
    // Estimates the chassis may hold loaned and unwritten at once.
    uint32_t maxLoans{2};
    // Proxies that may call each method at once. Only proxies that call a
    // method take a place, per method called; reading the description, the
    // status and odometry take none.
    uint32_t maxProxies{16};
};

// Serves a ChassisServant to other processes over iceoryx2. The odometry
// writer is attached to the servant, so loanOdometry() lends shared memory
// every reader, local or remote, reads in place; the description and status
// are copied into history-1 streams; every other method is one
// request-response service, answered on one request thread that calls the
// servant. A servant is served by at most one host at a time, and a board by
// one chassis host. start/stop are serialized by the owner.
class ChassisIceoryx2Host final {
   public:
    using FailureType = Failure<TransportError>;

    explicit ChassisIceoryx2Host(std::shared_ptr<ChassisServant> servant, ChassisHostOptions options = {});
    ChassisIceoryx2Host(const ChassisIceoryx2Host&) = delete;
    ChassisIceoryx2Host& operator=(const ChassisIceoryx2Host&) = delete;
    ~ChassisIceoryx2Host();

    // kInvalidArgument for a zero option or a description that is not valid:
    // an empty or overlong chassis id, an unknown kinematic type, speed limits
    // that are negative or not finite (or a lateral one on a base that cannot
    // strafe), dimensions that are not positive, a watchdog that is not
    // positive or an unknown initial mode. kFailedPrecondition without a
    // servant or when another host serves it; kUnavailable when another
    // chassis host is serving.
    ::tl::expected<void, FailureType> start();
    // Detaches from the servant; estimates still loaned then fail to write.
    // Readers keep their leases; the status view turns stale.
    void stop() noexcept;
    bool running() const noexcept;

   private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace rosa::hardware::direct::detail
