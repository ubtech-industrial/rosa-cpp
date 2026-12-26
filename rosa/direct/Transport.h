#pragma once

#include <memory>

#include "rosa/direct/Types.h"

namespace rosa::direct {
class Domain;
namespace spi {
class TransportBackend;
}
namespace detail {
struct TransportAccess;
}

class [[nodiscard]] Transport {
   public:
    Transport(const Transport&) = delete;
    Transport& operator=(const Transport&) = delete;
    Transport(Transport&&) noexcept = default;
    Transport& operator=(Transport&&) noexcept = default;
    ~Transport() = default;

   private:
    friend class Domain;
    friend struct detail::TransportAccess;
    explicit Transport(std::shared_ptr<spi::TransportBackend> backend) noexcept : backend_(std::move(backend)) {
    }
    std::shared_ptr<spi::TransportBackend> backend_;
};

namespace inproc {
[[nodiscard]] Transport makeTransport();
}
namespace posix_shm {
enum class NotificationMechanism {
    kUnixDatagram,
    kIceoryx2Event
};
[[nodiscard]] Transport makeTransport(ScopeName scope = ScopeName::defaultScope(),
                                      NotificationMechanism mechanism = NotificationMechanism::kUnixDatagram);
} // namespace posix_shm
} // namespace rosa::direct
