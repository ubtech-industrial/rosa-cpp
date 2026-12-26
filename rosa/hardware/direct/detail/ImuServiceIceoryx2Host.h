#pragma once

#include <stdint.h>

#include <memory>
#include <string_view>
#include <tl/expected.hpp>

#include "rosa/ErrorHandling.h"
#include "rosa/hardware/direct/ImuServant.h"

namespace rosa::hardware::direct::detail {

struct ImuHostOptions {
    uint32_t maxReaders{8};
    uint32_t queueDepth{32};
    uint32_t maxLeases{4};
    uint32_t maxLoans{2};
};

// Serves an ImuServant to other processes over iceoryx2 (pure pub-sub: info,
// status, and zero-copy measurements; no RPC channels).
class ImuServiceIceoryx2Host final {
   public:
    using FailureType = ::rosa::ErrorInfo<::rosa::remote::TransportError>;

    explicit ImuServiceIceoryx2Host(std::shared_ptr<ImuServant> servant, ImuHostOptions options = {});
    ImuServiceIceoryx2Host(const ImuServiceIceoryx2Host&) = delete;
    ImuServiceIceoryx2Host& operator=(const ImuServiceIceoryx2Host&) = delete;
    ~ImuServiceIceoryx2Host();

    ::tl::expected<void, FailureType> start();
    void stop() noexcept;
    bool running() const noexcept;

    static std::string_view servicePrefix() noexcept;

   private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace rosa::hardware::direct::detail
