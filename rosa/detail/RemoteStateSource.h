// ts2x-generated: DO NOT EDIT.
#pragma once
#include <rosa/StateView.h>
#include <rosa/detail/StateState.h>

#include <memory>
#include <utility>
namespace rosa {
namespace detail {
template <typename Value, typename Issue>
class RemoteStateSource {
   public:
    RemoteStateSource() : state_(new StateState<Value, Issue>(::tl::nullopt, true)) {
    }
    RemoteStateSource(const RemoteStateSource&) = delete;
    RemoteStateSource& operator=(const RemoteStateSource&) = delete;
    RemoteStateSource(RemoteStateSource&& other) noexcept : state_(std::exchange(other.state_, nullptr)) {
    }
    RemoteStateSource& operator=(RemoteStateSource&& other) noexcept {
        if (this != &other) {
            close();
            release();
            state_ = std::exchange(other.state_, nullptr);
        }
        return *this;
    }
    ~RemoteStateSource() {
        close();
        release();
    }

    StateView<Value, Issue> view() const {
        return StateView<Value, Issue>(state_);
    }
    /// The same view, with `owner` kept alive for as long as any copy of it
    /// is.  See [`EventEmitter::stream`].
    StateView<Value, Issue> view(::std::shared_ptr<void> owner) const {
        return StateView<Value, Issue>(state_, ::std::move(owner));
    }
    // Told how many observations are live, so a source that can be opened on
    // demand knows when the first one arrives and the last one leaves.
    void onSubscribers(SubscriberObserver observer) {
        if (state_ != nullptr)
            state_->onSubscribers(std::move(observer));
    }
    void onSessionSubscribers(SessionSubscriberObserver observer) {
        if (state_)
            state_->onSessionSubscribers(std::move(observer));
    }
    uint64_t session() const noexcept {
        return state_ ? state_->session() : 0;
    }
    void finishSession(uint64_t token) noexcept {
        if (state_)
            state_->finishSession(token);
    }
    void publish(StateSnapshot<Value, Issue> snapshot, uint64_t token) {
        if (state_ != nullptr)
            state_->setSnapshot(std::move(snapshot), token);
    }
    // Reports that the adapter can no longer vouch for what it published.  The
    // snapshot that follows keeps the last value the adapter did confirm, and
    // drops it only when it never confirmed one: a subscriber is better served
    // by a value it is told not to trust than by no value at all.
    void issue(const Issue& issue, uint64_t token) {
        if (state_ != nullptr)
            state_->issue(issue, token);
    }
    void close() {
        if (state_ != nullptr)
            state_->close();
    }

   private:
    void release() noexcept {
        if (state_ != nullptr) {
            state_->release();
            state_ = nullptr;
        }
    }
    StateState<Value, Issue>* state_ = nullptr;
};

} // namespace detail
} // namespace rosa
