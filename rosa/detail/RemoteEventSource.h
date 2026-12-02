// ts2x-generated: DO NOT EDIT.
#pragma once
#include <rosa/EventStream.h>
namespace rosa {
namespace detail {
template <typename Value, typename Issue>
class RemoteEventSource {
   public:
    RemoteEventSource() : state_(new EventState<Value, Issue>(true)) {
    }
    RemoteEventSource(const RemoteEventSource&) = delete;
    RemoteEventSource& operator=(const RemoteEventSource&) = delete;
    ~RemoteEventSource() {
        state_->close();
        state_->release();
    }
    EventStream<Value, Issue> stream(std::shared_ptr<void> owner) const {
        return EventStream<Value, Issue>(state_, std::move(owner));
    }
    void onSessionSubscribers(SessionSubscriberObserver observer) {
        state_->onSessionSubscribers(std::move(observer));
    }
    uint64_t session() const noexcept {
        return state_->session();
    }
    void finishSession(uint64_t token) noexcept {
        state_->finishSession(token);
    }
    void close() noexcept {
        state_->close();
    }
    void emit(Value value, uint64_t token) {
        state_->emit(std::make_shared<const Value>(std::move(value)), token);
    }
    void issue(const Issue& issue, uint64_t token) {
        state_->issue(issue, token);
    }
    void discontinuity(uint64_t token) {
        state_->discontinuity(token);
    }

   private:
    EventState<Value, Issue>* state_;
};
} // namespace detail
} // namespace rosa
