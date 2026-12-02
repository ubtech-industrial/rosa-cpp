// ts2x-generated: DO NOT EDIT.
#pragma once
#include <rosa/Subscription.h>
#include <rosa/detail/StateSnapshot.h>
#include <rosa/detail/StateState.h>

#include <memory>
#include <tl/optional.hpp>
#include <type_traits>
#include <utility>
namespace rosa {
namespace detail {
template <typename Value, typename Issue>
class RemoteStateSource;
}

/** An immutable current, stale or unavailable state observation. */
template <typename Value, typename Issue = detail::NoIssue>
using StateSnapshot = detail::StateSnapshot<Value, Issue>;
/// An observation of a Contract `StateView<Value, Issue>`.
///
/// Like an event stream's handle, it carries whatever the producer opened for
/// it: a view a method returned has no other owner once the call that made it
/// returned, and a view whose producer is gone is a view that can never be
/// observed again.
template <typename Value, typename Issue = detail::NoIssue>
class StateView {
    using State = detail::StateState<Value, Issue>;

   public:
    using Snapshot = StateSnapshot<Value, Issue>;
    StateView() noexcept = default;
    StateView(const StateView& other) noexcept : state_(other.state_), keepAlive_(other.keepAlive_) {
        retain();
    }
    StateView& operator=(const StateView& other) noexcept {
        if (this != &other) {
            reset();
            state_ = other.state_;
            keepAlive_ = other.keepAlive_;
            retain();
        }
        return *this;
    }
    StateView(StateView&& other) noexcept
        : state_(std::exchange(other.state_, nullptr)), keepAlive_(std::move(other.keepAlive_)) {
    }
    StateView& operator=(StateView&& other) noexcept {
        if (this != &other) {
            reset();
            state_ = std::exchange(other.state_, nullptr);
            keepAlive_ = std::move(other.keepAlive_);
        }
        return *this;
    }
    ~StateView() {
        reset();
    }
    /** Returns the last observation, or no value before the first observation arrives. */
    ::tl::optional<Snapshot> snapshot() const {
        return state_ == nullptr ? ::tl::nullopt : state_->snapshot();
    }
    /** Observes state snapshots and completion; the returned handle owns cancellation. */
    template <typename OnSnapshot, typename OnComplete>
    [[nodiscard]] Subscription observe(OnSnapshot onSnapshot, OnComplete onComplete) const {
        if (state_ == nullptr)
            return {};
        return state_->observe(std::move(onSnapshot), std::move(onComplete), keepAlive_);
    }

   private:
    template <typename V, typename I>
    friend class StateCell;
    template <typename V, typename I>
    friend class detail::RemoteStateSource;
    explicit StateView(State* state, ::std::shared_ptr<void> keepAlive = {}) noexcept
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
