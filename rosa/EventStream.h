// ts2x-generated: DO NOT EDIT.
#pragma once
#include <rosa/Subscription.h>
#include <rosa/detail/EventState.h>

#include <memory>
#include <type_traits>
#include <utility>

namespace rosa {
namespace detail {
template <typename V, typename I>
class RemoteEventSource;
}
/// A value stream projected from a Contract `EventStream<Value, Issue>`.
///
/// The handle is what a caller holds, so it is also what keeps whatever the
/// producer opened for it alive: a transport that owns a connection has no
/// other owner once the call that built the handle returned.  The owner is
/// opaque here -- Foundation never looks inside it -- and travels with the
/// handle through every copy, because a copy is another way to reach the same
/// stream.
template <typename Value, typename Issue = detail::NoIssue>
class EventStream {
    using State = detail::EventState<Value, Issue>;

   public:
    EventStream() noexcept = default;
    EventStream(const EventStream& other) noexcept : state_(other.state_), keepAlive_(other.keepAlive_) {
        retain();
    }
    EventStream& operator=(const EventStream& other) noexcept {
        if (this != &other) {
            reset();
            state_ = other.state_;
            keepAlive_ = other.keepAlive_;
            retain();
        }
        return *this;
    }
    EventStream(EventStream&& other) noexcept
        : state_(std::exchange(other.state_, nullptr)), keepAlive_(std::move(other.keepAlive_)) {
    }
    EventStream& operator=(EventStream&& other) noexcept {
        if (this != &other) {
            reset();
            state_ = std::exchange(other.state_, nullptr);
            keepAlive_ = std::move(other.keepAlive_);
        }
        return *this;
    }
    ~EventStream() {
        reset();
    }

    /** Subscribes to values, gaps and completion; the returned handle owns cancellation. */
    template <typename OnEvent, typename OnDiscontinuity, typename OnComplete>
    [[nodiscard]] Subscription subscribe(OnEvent onEvent, OnDiscontinuity onDiscontinuity,
                                         OnComplete onComplete) const {
        if (state_ == nullptr)
            return {};
        return state_->subscribe(std::move(onEvent), {}, std::move(onDiscontinuity), std::move(onComplete), keepAlive_);
    }
    /** Subscribes to values, issues, gaps and completion. */
    template <typename OnEvent, typename OnIssue, typename OnDiscontinuity, typename OnComplete, typename I = Issue,
              std::enable_if_t<!std::is_same_v<I, detail::NoIssue>, int> = 0>
    [[nodiscard]] Subscription subscribe(OnEvent onEvent, OnIssue onIssue, OnDiscontinuity onDiscontinuity,
                                         OnComplete onComplete) const {
        if (state_ == nullptr)
            return {};
        return state_->subscribe(std::move(onEvent), std::move(onIssue), std::move(onDiscontinuity),
                                 std::move(onComplete), keepAlive_);
    }

   private:
    template <typename V, typename I>
    friend class EventEmitter;
    template <typename V, typename I>
    friend class detail::RemoteEventSource;
    explicit EventStream(State* state, ::std::shared_ptr<void> keepAlive = {}) noexcept
        : state_(state), keepAlive_(::std::move(keepAlive)) {
        retain();
    }
    void retain() noexcept {
        if (state_ != nullptr)
            state_->retain();
    }
    void reset() noexcept {
        if (state_ != nullptr) {
            state_->release();
            state_ = nullptr;
        }
        keepAlive_.reset();
    }
    State* state_ = nullptr;
    ::std::shared_ptr<void> keepAlive_;
};
} // namespace rosa
