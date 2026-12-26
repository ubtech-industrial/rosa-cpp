#pragma once

#include <algorithm>
#include <vector>

#include "rosa/direct/Rpc.h"

namespace rosa::direct {
class [[nodiscard]] WaitRegistration {
   public:
    WaitRegistration(WaitRegistration&&) noexcept = default;
    WaitRegistration& operator=(WaitRegistration&& other) noexcept {
        if (this != &other) {
            detach();
            backend_ = std::move(other.backend_);
            token_ = other.token_;
        }
        return *this;
    }
    ~WaitRegistration() {
        detach();
    }
    WaitToken token() const noexcept {
        return token_;
    }
    void detach() noexcept {
        if (auto backend = backend_.lock())
            backend->detach(token_);
        backend_.reset();
    }

   private:
    friend class WaitSet;
    WaitRegistration(const std::shared_ptr<spi::WaitSetBackend>& backend, WaitToken token)
        : backend_(backend), token_(token) {
    }
    std::weak_ptr<spi::WaitSetBackend> backend_;
    WaitToken token_;
};

class WaitSet {
   public:
    WaitSet(WaitSet&&) noexcept = default;
    WaitSet& operator=(WaitSet&&) noexcept = default;
    template <class P>
    [[nodiscard]] tl::expected<WaitRegistration, Error> attach(Subscriber<P>& subscriber) {
        return attachTo(subscriber.backend_);
    }
    template <class Req, class Rep>
    [[nodiscard]] tl::expected<WaitRegistration, Error> attach(Server<Req, Rep>& server) {
        return attachTo(server.backend_);
    }
    template <class Rep>
    [[nodiscard]] tl::expected<WaitRegistration, Error> attach(PendingCall<Rep>& pending) {
        return attachTo(pending.backend_);
    }
    size_t attachedCount() const noexcept {
        Expects(backend_);
        return backend_->attachedCount();
    }
    [[nodiscard]] tl::expected<size_t, Error> waitInto(gsl::span<WaitToken> ready, Duration timeout) {
        return waitInto(ready, Deadline::after(timeout));
    }
    [[nodiscard]] tl::expected<size_t, Error> waitInto(gsl::span<WaitToken> ready, Deadline deadline) {
        Expects(backend_);
        if (ready.empty())
            return detail::fail(ErrorReason::kInvalidConfiguration, "empty output");
        return backend_->waitInto(ready, deadline);
    }
    [[nodiscard]] tl::expected<size_t, Error> pollInto(gsl::span<WaitToken> ready) {
        auto count = waitInto(ready, Deadline::at(Clock::now()));
        if (!count && count.error().reason() == ErrorReason::kTimeout)
            return size_t{};
        return count;
    }
    [[nodiscard]] tl::expected<std::vector<WaitToken>, Error> poll() {
        auto ready = wait(Deadline::at(Clock::now()));
        if (!ready && ready.error().reason() == ErrorReason::kTimeout)
            return std::vector<WaitToken>{};
        return ready;
    }
    [[nodiscard]] tl::expected<std::vector<WaitToken>, Error> wait(Duration timeout) {
        return wait(Deadline::after(timeout));
    }
    [[nodiscard]] tl::expected<std::vector<WaitToken>, Error> wait(Deadline deadline) {
        Expects(backend_);
        std::vector<WaitToken> ready;
        try {
            ready.resize(std::max<size_t>(1, attachedCount()));
        } catch (const std::bad_alloc&) {
            return detail::fail(ErrorReason::kCapacityExceeded, "allocate wait result");
        }
        auto count = waitInto({ready.data(), ready.size()}, deadline);
        if (!count)
            return tl::make_unexpected(count.error());
        ready.resize(*count);
        return ready;
    }

   private:
    friend class Domain;
    friend class Dispatcher;
    explicit WaitSet(std::shared_ptr<spi::WaitSetBackend> backend) noexcept : backend_(std::move(backend)) {
    }
    tl::expected<WaitRegistration, Error> attachTo(const std::shared_ptr<spi::Waitable>& target) {
        Expects(backend_ && target && target->backendIdentity() == backend_->backendIdentity());
        auto token = backend_->attach(target);
        if (!token)
            return tl::make_unexpected(token.error());
        return WaitRegistration(backend_, *token);
    }
    std::shared_ptr<spi::WaitSetBackend> backend_;
};
} // namespace rosa::direct
