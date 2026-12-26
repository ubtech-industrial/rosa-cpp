#pragma once
#include <atomic>
#include <thread>

#include "rosa/direct/spi/ChannelBackend.h"

namespace rosa::direct {
class CancellationToken;
class [[nodiscard]] CancellationRegistration {
   public:
    CancellationRegistration(CancellationRegistration&&) noexcept = default;
    CancellationRegistration& operator=(CancellationRegistration&& other) noexcept {
        if (this != &other) {
            detach();
            stop_ = std::move(other.stop_);
            worker_ = std::move(other.worker_);
        }
        return *this;
    }
    ~CancellationRegistration() {
        detach();
    }
    void detach() noexcept {
        if (!worker_.joinable())
            return;
        stop_->store(true);
        if (worker_.get_id() == std::this_thread::get_id())
            worker_.detach();
        else
            worker_.join();
    }

   private:
    friend class CancellationToken;
    std::shared_ptr<std::atomic<bool>> stop_ = std::make_shared<std::atomic<bool>>(false);
    std::thread worker_;
    CancellationRegistration() = default;
};

class CancellationToken {
   public:
    tl::optional<ErrorReason> reason() const noexcept {
        auto call = call_.lock();
        return call ? call->cancellationReason() : tl::nullopt;
    }
    bool isCanceled() const noexcept {
        return bool(reason());
    }
    template <class F>
    [[nodiscard]] tl::expected<CancellationRegistration, Error> onCancel(F&& notify) const {
        try {
            CancellationRegistration registration;
            registration.worker_ =
                std::thread([weak = call_, stop = registration.stop_, fn = std::forward<F>(notify)]() mutable {
                    while (!stop->load()) {
                        auto call = weak.lock();
                        if (!call)
                            break;
                        if (call->cancellationReason()) {
                            if (!stop->load()) {
                                try {
                                    std::invoke(fn);
                                } catch (...) {
                                }
                            }
                            break;
                        }
                        call.reset();
                        std::this_thread::sleep_for(std::chrono::milliseconds(1));
                    }
                });
            return registration;
        } catch (...) {
            return detail::fail(ErrorReason::kCapacityExceeded, "cancellation observer");
        }
    }

   private:
    friend class CallContext;
    explicit CancellationToken(std::weak_ptr<spi::IncomingCallBackend> call) : call_(std::move(call)) {
    }
    std::weak_ptr<spi::IncomingCallBackend> call_;
};

class CallContext {
   public:
    PeerInfo peer() const noexcept {
        return {source_.pid};
    }
    tl::optional<Principal> principal() const noexcept {
        return source_.principal();
    }
    Deadline deadline() const noexcept {
        return deadline_;
    }
    CancellationToken cancellation() const noexcept {
        return CancellationToken(call_);
    }
    Association association() const {
        if (auto call = call_.lock())
            return call->association();
        return Association(source_.id, {});
    }

   private:
    template <class, class>
    friend class IncomingCall;
    explicit CallContext(const std::shared_ptr<spi::IncomingCallBackend>& call)
        : source_(call->identityInfo()), deadline_(call->deadline()), call_(call) {
    }
    detail::Identity source_;
    Deadline deadline_;
    std::weak_ptr<spi::IncomingCallBackend> call_;
};
} // namespace rosa::direct
