#pragma once

#include <stdint.h>

#include <memory>
#include <string_view>
#include <tl/expected.hpp>

#include "rosa/ErrorHandling.h"
#include "rosa/hardware/direct/Lidar2dServant.h"

namespace rosa::hardware::direct::detail {

struct Lidar2DHostOptions {
    uint32_t maxReaders{4};
    uint32_t queueDepth{2};
    uint32_t maxLeases{2};
    uint32_t maxLoans{2};
    uint32_t maxProxies{16};
};

class Lidar2DServiceIceoryx2Host final {
   public:
    using FailureType = ::rosa::ErrorInfo<::rosa::remote::TransportError>;

    explicit Lidar2DServiceIceoryx2Host(std::shared_ptr<Lidar2DServant> servant, Lidar2DHostOptions options = {});
    Lidar2DServiceIceoryx2Host(const Lidar2DServiceIceoryx2Host&) = delete;
    Lidar2DServiceIceoryx2Host& operator=(const Lidar2DServiceIceoryx2Host&) = delete;
    ~Lidar2DServiceIceoryx2Host();

    ::tl::expected<void, FailureType> start();
    void stop() noexcept;
    bool running() const noexcept;

    static std::string_view servicePrefix() noexcept;

   private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace rosa::hardware::direct::detail
