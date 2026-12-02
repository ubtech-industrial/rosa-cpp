// ts2x-generated: DO NOT EDIT.
#pragma once
#include <rosa/EventStream.h>

#include <memory>
#include <type_traits>
#include <utility>

namespace rosa {
/** Produces values, issues, discontinuities and completion for shared event streams. */
template <typename Value, typename Issue = detail::NoIssue>
class EventEmitter {
    using State = detail::EventState<Value, Issue>;

   public:
    /** Creates an open producer with no subscribers. */
    EventEmitter() : state_(new State()) {
    }
    EventEmitter(const EventEmitter&) = delete;
    EventEmitter& operator=(const EventEmitter&) = delete;
    EventEmitter(EventEmitter&& other) noexcept : state_(std::exchange(other.state_, nullptr)) {
    }
    EventEmitter& operator=(EventEmitter&& other) noexcept {
        if (this != &other) {
            close();
            release();
            state_ = std::exchange(other.state_, nullptr);
        }
        return *this;
    }
    ~EventEmitter() {
        close();
        release();
    }
    /** Returns a handle to this producer's event stream. */
    EventStream<Value, Issue> stream() const {
        return EventStream<Value, Issue>(state_);
    }
    /// The same handle, with `owner` kept alive for as long as any copy of it
    /// is.  A source that opened something for this stream hands it over here
    /// rather than holding it itself: the handle is what the caller keeps.
    EventStream<Value, Issue> stream(::std::shared_ptr<void> owner) const {
        return EventStream<Value, Issue>(state_, ::std::move(owner));
    }
    // Told how many subscriptions are live, so a source that can be opened on
    // demand knows when the first one arrives and the last one leaves.
    void onSubscribers(detail::SubscriberObserver observer) {
        if (state_ != nullptr)
            state_->onSubscribers(std::move(observer));
    }
    /** Publishes a copied value to the current subscribers. */
    void emit(const Value& value) {
        if (state_)
            state_->emit(value);
    }
    /** Publishes a moved value to the current subscribers. */
    void emit(Value&& value) {
        if (state_)
            state_->emit(std::move(value));
    }
    /** Publishes a shared immutable value to the current subscribers. */
    void emit(std::shared_ptr<const Value> value) {
        if (state_)
            state_->emit(std::move(value));
    }
    /** Completes all subscriptions; subsequent publications have no effect. */
    void close() {
        if (state_)
            state_->close();
    }
    /** Reports a gap in the event sequence without completing the stream. */
    void discontinuity() {
        if (state_)
            state_->discontinuity();
    }
    /** Publishes an issue when the stream declares an issue type. */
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
