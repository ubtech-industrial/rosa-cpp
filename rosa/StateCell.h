// ts2x-generated: DO NOT EDIT.
#pragma once
#include <rosa/StateView.h>

#include <memory>
#include <type_traits>
#include <utility>

namespace rosa {
/** Produces shared immutable state observations. */
template <typename Value, typename Issue = detail::NoIssue>
class StateCell {
    using State = detail::StateState<Value, Issue>;

   public:
    /** Creates a producer with the initial current value. */
    explicit StateCell(Value initial) : state_(new State(StateSnapshot<Value, Issue>::current(std::move(initial)))) {
    }
    StateCell(const StateCell&) = delete;
    StateCell& operator=(const StateCell&) = delete;
    StateCell(StateCell&& other) noexcept : state_(std::exchange(other.state_, nullptr)) {
    }
    StateCell& operator=(StateCell&& other) noexcept {
        if (this != &other) {
            close();
            release();
            state_ = std::exchange(other.state_, nullptr);
        }
        return *this;
    }
    ~StateCell() {
        close();
        release();
    }
    /** Returns a view of this producer's state. */
    StateView<Value, Issue> view() const {
        return StateView<Value, Issue>(state_);
    }
    /// The same view, with `owner` kept alive for as long as any copy of it
    /// is.  See [`EventEmitter::stream`].
    StateView<Value, Issue> view(::std::shared_ptr<void> owner) const {
        return StateView<Value, Issue>(state_, ::std::move(owner));
    }
    // Told how many observations are live, so a producer that only produces
    // while it is watched knows when to start.
    void onSubscribers(detail::SubscriberObserver observer) {
        if (state_ != nullptr)
            state_->onSubscribers(std::move(observer));
    }
    /** Publishes a new current value. */
    void set(Value value) {
        if (state_)
            state_->set(std::move(value));
    }
    /** Publishes a shared immutable current value. */
    void set(std::shared_ptr<const Value> value) {
        if (state_)
            state_->setSnapshot(StateSnapshot<Value, Issue>::current(std::move(value)));
    }
    /** Completes all observations; subsequent updates have no effect. */
    void close() {
        if (state_)
            state_->close();
    }
    /** Marks the last value stale with the supplied issue. */
    template <typename I = Issue, std::enable_if_t<!std::is_same_v<I, detail::NoIssue>, int> = 0>
    void issue(const I& issue) {
        if (state_)
            state_->issue(issue);
    }

   private:
    void release() noexcept {
        if (state_ != nullptr) {
            state_->release();
            state_ = nullptr;
        }
    }
    State* state_ = nullptr;
};
} // namespace rosa
