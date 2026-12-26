#pragma once

#include <functional>

#include "rosa/direct/spi/TransportBackend.h"

namespace rosa::direct::backend {
enum class TransportMode : uint8_t {
    InProcess,
    CrossProcess
};

class WaitDriver {
   public:
    virtual ~WaitDriver() = default;
    virtual void arm() noexcept {
    }
    virtual void disarm() noexcept {
    }
    virtual int nativeFd() const noexcept = 0;
    virtual tl::expected<void, Error> drain() = 0;
    virtual tl::expected<void, Error> wait(Deadline deadline) = 0;
};
class WakeSource {
   public:
    virtual ~WakeSource() = default;
    virtual void notify() noexcept = 0;
    virtual tl::expected<std::unique_ptr<WaitDriver>, Error> createWaiter() = 0;
};
using WakeFactory = std::function<tl::expected<std::shared_ptr<WakeSource>, Error>(const std::string&)>;
tl::expected<bool, Error> waitForFd(int fd, Deadline deadline);

std::string namespaceKey(std::string_view name);
std::shared_ptr<spi::TransportBackend> makeBackend(std::string_view backendName, std::string scope, WakeFactory factory,
                                                   TransportMode mode);
} // namespace rosa::direct::backend
