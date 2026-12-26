#pragma once

#include <stdint.h>

#include <memory>
#include <string_view>
#include <tl/expected.hpp>

#include "rosa/ErrorHandling.h"
#include "rosa/hardware/direct/ChassisServant.h"

namespace rosa::hardware::direct::detail {

struct ChassisHostOptions {
    uint32_t maxReaders{8};
    uint32_t queueDepth{8};
    uint32_t maxLeases{4};
    uint32_t maxLoans{2};
    uint32_t maxProxies{16};
};

class ChassisIceoryx2Host final {
   public:
    using FailureType = ::rosa::ErrorInfo<::rosa::remote::TransportError>;

    explicit ChassisIceoryx2Host(std::shared_ptr<ChassisServant> servant, ChassisHostOptions options = {});
    ChassisIceoryx2Host(const ChassisIceoryx2Host&) = delete;
    ChassisIceoryx2Host& operator=(const ChassisIceoryx2Host&) = delete;
    ~ChassisIceoryx2Host();

    ::tl::expected<void, FailureType> start();
    void stop() noexcept;
    bool running() const noexcept;

    static std::string_view servicePrefix() noexcept;

   private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace rosa::hardware::direct::detail
