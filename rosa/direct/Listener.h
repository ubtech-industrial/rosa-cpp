#pragma once

#include <memory>
#include <utility>

#include "rosa/direct/detail/ListenWorker.h"

namespace rosa::direct {

template <class T>
class Reader;

// A running Reader::listen. Move-only; destroying it cancels. cancel() waits for
// an in-flight callback unless it is called from that callback, and repeated
// cancellation has no effect. active() turns false once listening ends for any
// reason: cancel(), the Reader's destruction or a throwing callback.
class [[nodiscard]] Listener {
   public:
    Listener() noexcept = default;
    Listener(const Listener&) = delete;
    Listener& operator=(const Listener&) = delete;
    Listener(Listener&&) noexcept = default;
    Listener& operator=(Listener&& other) noexcept {
        if (this != &other) {
            cancel();
            worker_ = std::move(other.worker_);
        }
        return *this;
    }
    ~Listener() {
        cancel();
    }

    explicit operator bool() const noexcept {
        return worker_ != nullptr;
    }
    bool active() const noexcept {
        return worker_ && worker_->active();
    }
    void cancel() noexcept {
        if (worker_)
            worker_->cancel();
    }

   private:
    template <class T>
    friend class Reader;
    explicit Listener(std::shared_ptr<detail::ListenWorker> worker) noexcept : worker_(std::move(worker)) {
    }
    std::shared_ptr<detail::ListenWorker> worker_;
};

} // namespace rosa::direct
