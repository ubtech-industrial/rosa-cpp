#pragma once

#include <stdint.h>

#include <memory>
#include <tl/expected.hpp>

#include "rosa/ErrorHandling.h"
#include "rosa/hardware/direct/ImuServant.h"

namespace rosa::hardware::direct::detail {

struct ImuHostOptions {
    // Concurrent measurement readers across all processes,
    // getLatestMeasurement included.
    uint32_t maxReaders{8};
    // Measurements queued per reader before the oldest is overwritten; at
    // 1 kHz a reader may sleep 30 ms without losing one.
    uint32_t queueDepth{32};
    // Leases one reader may hold at once.
    uint32_t maxLeases{4};
    // Measurements the unit may hold loaned and unwritten at once.
    uint32_t maxLoans{2};
    // Proxies that may calibrate at once. Discovering, reading the status and
    // measurements take no place.
    uint32_t maxProxies{16};
};

// Serves an ImuSensorServant to other processes over iceoryx2. The
// measurement writer is attached to the servant, so loanMeasurement() lends
// shared memory every reader, local or remote, reads in place; the
// description and status are copied into history-1 streams; calibrateZeroBias
// is a request-response service whose calibration runs on a thread of its own,
// so a request arriving meanwhile is answered with kDeviceBusy at once. A
// servant is served by at most one host at a time. start/stop are serialized
// by the owner.
class ImuSensorServiceIceoryx2Host final {
   public:
    using FailureType = Failure<TransportError>;

    explicit ImuSensorServiceIceoryx2Host(std::shared_ptr<ImuSensorServant> servant, ImuHostOptions options = {});
    ImuSensorServiceIceoryx2Host(const ImuSensorServiceIceoryx2Host&) = delete;
    ImuSensorServiceIceoryx2Host& operator=(const ImuSensorServiceIceoryx2Host&) = delete;
    ~ImuSensorServiceIceoryx2Host();

    // kInvalidArgument for a zero option or a description that is not valid:
    // an empty or overlong id or text, or a nominal rate that is not finite
    // and positive. kFailedPrecondition without a servant or when another
    // host serves it.
    ::tl::expected<void, FailureType> start();
    // Waits for a calibration that runs, then detaches from the servant;
    // measurements still loaned then fail to write. Readers keep their
    // leases; the status view turns stale.
    void stop() noexcept;
    bool running() const noexcept;

   private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace rosa::hardware::direct::detail
