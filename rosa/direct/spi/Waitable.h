#pragma once

#include <gsl/span>
#include <memory>

#include "rosa/direct/Types.h"

namespace rosa::direct::spi {
class Waitable {
   public:
    virtual ~Waitable() = default;
    virtual const void* backendIdentity() const noexcept = 0;
    virtual bool isReady() = 0;
    virtual const Waitable& notificationTarget() const noexcept {
        return *this;
    }
    virtual void maintain() noexcept {
    }
    virtual Deadline readinessDeadline() const noexcept {
        return Deadline::at(Clock::time_point::max());
    }
};
class WaitSetBackend {
   public:
    virtual ~WaitSetBackend() = default;
    virtual const void* backendIdentity() const noexcept = 0;
    virtual tl::expected<WaitToken, Error> attach(std::weak_ptr<Waitable> target) = 0;
    virtual void detach(WaitToken token) noexcept = 0;
    virtual tl::expected<size_t, Error> waitInto(gsl::span<WaitToken> readyOut, Deadline deadline) = 0;
    virtual size_t capacity() const noexcept = 0;
    virtual size_t attachedCount() const noexcept = 0;
    virtual void interrupt() noexcept = 0;
};
} // namespace rosa::direct::spi
