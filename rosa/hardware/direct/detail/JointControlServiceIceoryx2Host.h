#pragma once

#include <stdint.h>

#include <memory>
#include <string>
#include <tl/expected.hpp>

#include "rosa/ErrorHandling.h"
#include "rosa/hardware/direct/JointServant.h"
#include "rosa/remote/TransportError.h"

namespace rosa::hardware::direct::detail {

struct JointControlHostOptions {
    uint32_t maxReaders{16};
    uint32_t queueDepth{4};
    uint32_t maxLeases{2};
    uint32_t maxProxies{16};
};

class JointControlServiceIceoryx2Host final {
   public:
    using FailureType = ::rosa::ErrorInfo<::rosa::remote::TransportError>;

    JointControlServiceIceoryx2Host(std::string deviceId, std::shared_ptr<JointControlServant> servant,
                                    JointControlHostOptions options = {});
    JointControlServiceIceoryx2Host(const JointControlServiceIceoryx2Host&) = delete;
    JointControlServiceIceoryx2Host& operator=(const JointControlServiceIceoryx2Host&) = delete;
    ~JointControlServiceIceoryx2Host();

    ::tl::expected<void, FailureType> start();
    void stop() noexcept;
    bool running() const noexcept;

    std::string servicePrefix() const;

   private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace rosa::hardware::direct::detail
