#pragma once

#include <stdint.h>

#include <memory>
#include <string_view>
#include <tl/expected.hpp>

#include "rosa/ErrorHandling.h"
#include "rosa/hardware/direct/CameraServant.h"

namespace rosa::hardware::direct::detail {

struct CameraHostOptions {
    uint32_t maxReaders{4};
    uint32_t queueDepth{2};
    uint32_t maxLeases{2};
    uint32_t maxLoans{2};
    uint32_t maxProxies{16};
};

class CameraServiceIceoryx2Host final {
   public:
    using FailureType = ::rosa::ErrorInfo<::rosa::remote::TransportError>;

    explicit CameraServiceIceoryx2Host(std::shared_ptr<CameraServant> servant, CameraHostOptions options = {});
    CameraServiceIceoryx2Host(const CameraServiceIceoryx2Host&) = delete;
    CameraServiceIceoryx2Host& operator=(const CameraServiceIceoryx2Host&) = delete;
    ~CameraServiceIceoryx2Host();

    ::tl::expected<void, FailureType> start();
    void stop() noexcept;
    bool running() const noexcept;

    static std::string_view servicePrefix() noexcept;

   private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace rosa::hardware::direct::detail
