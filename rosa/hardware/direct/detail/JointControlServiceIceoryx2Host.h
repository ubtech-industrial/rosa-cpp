#pragma once

#include <stdint.h>

#include <memory>
#include <string>
#include <tl/expected.hpp>

#include "rosa/ErrorHandling.h"
#include "rosa/hardware/direct/JointServant.h"

namespace rosa::hardware::direct::detail {

struct JointControlHostOptions {
    // Concurrent state readers across all processes.
    uint32_t maxReaders{16};
    // States queued per reader before the oldest is overwritten.
    uint32_t queueDepth{4};
    // Leases one reader may hold at once.
    uint32_t maxLeases{2};
    // Concurrent proxies sending targets.
    uint32_t maxProxies{16};
};

// Serves a JointControlServant to other processes over iceoryx2. Starting it
// creates the device's state and target services and attaches the state
// writer to the servant, so the driver's loanStates() lends shared memory that
// every reader, local or remote, reads in place. setTargets, enable and
// disable are copied once out of request memory (which the client can still
// write), validated, skipped past their deadline, and handed in arrival order
// to the servant's applyTargets/applyEnable/applyDisable on a dedicated apply
// thread, so a driver whose enable or disable legitimately takes a while does
// not hold up getJointIds or the other two methods; the three hooks still
// never run concurrently with each other or with a local call, since they
// share the servant's own lock either way. Each call is answered once its
// hook returns. A servant is served by at most one host at a time. start/stop
// are serialized by the owner.
class JointControlServiceIceoryx2Host final {
   public:
    using FailureType = Failure<TransportError>;

    JointControlServiceIceoryx2Host(std::string deviceId, std::shared_ptr<JointControlServant> servant,
                                    JointControlHostOptions options = {});
    JointControlServiceIceoryx2Host(const JointControlServiceIceoryx2Host&) = delete;
    JointControlServiceIceoryx2Host& operator=(const JointControlServiceIceoryx2Host&) = delete;
    ~JointControlServiceIceoryx2Host();

    // kInvalidArgument for an empty device id or an empty, oversized or
    // duplicate joint list; kFailedPrecondition without a servant or when
    // another host serves it.
    ::tl::expected<void, FailureType> start();
    // Detaches from the servant and joins the request thread; state loans
    // still held then fail to write. Readers keep their leases.
    void stop() noexcept;
    bool running() const noexcept;

    // Locator for this host's data plane, including its transport device ID.
    std::string servicePrefix() const;

   private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace rosa::hardware::direct::detail
