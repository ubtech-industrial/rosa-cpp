// ts2x-generated: DO NOT EDIT.
#pragma once
#include <rosa/Subscription.h>

#include <algorithm>
#include <functional>
#include <memory>
#include <vector>
namespace rosa {
namespace detail {
template <typename Value, typename Issue>
class EventState final : public SerialState {
   public:
    using OnEvent = std::function<void(const Value&)>;
    using OnIssue = std::function<void(const Issue&)>;
    using OnDiscontinuity = std::function<void()>;
    using OnComplete = std::function<void()>;
    struct Callbacks {
        OnEvent onEvent;
        OnIssue onIssue;
        OnDiscontinuity onDiscontinuity;
        OnComplete onComplete;
        std::shared_ptr<void> owner;
    };
    using Slot = ObservationSlot<Callbacks>;
    using ValueHandle = std::shared_ptr<const Value>;
    explicit EventState(bool sessions = false) : closeTask_(makeTask([this] { completeAll(); })), sessions_(sessions) {
    }
    uint64_t session() const noexcept {
        std::lock_guard lock(mutex_);
        return session_;
    }
    void finishSession(uint64_t token) noexcept {
        TaskHandle task;
        {
            std::lock_guard lock(mutex_);
            if (!sessions_ || token != session_ || slots_.empty())
                return;
            endedSlots_->swap(slots_);
            task = endTask_;
            enqueueLocked(task);
        }
        drain();
    }
    Subscription subscribe(OnEvent onEvent, OnIssue onIssue, OnDiscontinuity onDiscontinuity, OnComplete onComplete,
                           std::shared_ptr<void> owner = {}) {
        auto callbacks =
            std::make_shared<Callbacks>(Callbacks{std::move(onEvent), std::move(onIssue), std::move(onDiscontinuity),
                                                  std::move(onComplete), std::move(owner)});
        auto slot = std::make_shared<Slot>(callbacks, lease(), [](ControlBlock* parent, Slot* target) noexcept {
            static_cast<EventState*>(parent)->cancelSlot(target);
        });
        auto retired = sessions_ ? std::make_shared<std::vector<Entry>>() : nullptr;
        auto terminal = sessions_ ? makeTask([retired] { completeEntries(*retired); }) : nullptr;
        auto joined = makeSubscriberTask();
        auto cancelled = makeSubscriberTask();
        bool closed;
        {
            std::lock_guard lock(mutex_);
            closed = closed_;
            if (!closed) {
                requireCapacityLocked();
                const bool starting = sessions_ && slots_.empty();
                if (starting && session_ == std::numeric_limits<uint64_t>::max())
                    throw std::overflow_error("remote session exhausted");
                // Vector growth is the last throwing operation before session commit.
                slots_.push_back({slot, cancelled});
                if (starting) {
                    ++session_;
                    endTask_.swap(terminal);
                    endedSlots_.swap(retired);
                }
                slot->born = sequence_;
                subscriberEdgeLocked(joined, slots_.size());
            }
        }
        if (closed)
            slot->complete([](Callbacks& c) {
                if (c.onComplete)
                    c.onComplete();
            });
        else
            drain();
        return SubscriptionAccess::make(std::move(slot));
    }
    void emit(const Value& value) {
        emit(std::make_shared<const Value>(value));
    }
    void emit(Value&& value) {
        emit(std::make_shared<const Value>(std::move(value)));
    }
    void emit(ValueHandle value, uint64_t token = 0) {
        if (!value)
            return;
        publish(
            [value = std::move(value)](Callbacks& c) {
                if (c.onEvent)
                    c.onEvent(*value);
            },
            token);
    }
    void issue(const Issue& issue, uint64_t token = 0) {
        publish(
            [issue](Callbacks& c) {
                if (c.onIssue)
                    c.onIssue(issue);
            },
            token);
    }
    void discontinuity(uint64_t token = 0) {
        publish(
            [](Callbacks& c) {
                if (c.onDiscontinuity)
                    c.onDiscontinuity();
            },
            token);
    }
    void close() noexcept {
        {
            std::lock_guard lock(mutex_);
            if (closed_)
                return;
            closed_ = true;
            enqueueLocked(closeTask_);
        }
        drain();
    }
    size_t activeCount() const noexcept {
        std::lock_guard lock(mutex_);
        return slots_.size();
    }

   private:
    struct Entry {
        std::shared_ptr<Slot> slot;
        TaskHandle cancelled;
    };
    template <typename Deliver>
    void publish(Deliver deliver, uint64_t token) {
        auto current = std::make_shared<std::vector<Entry>>();
        auto task = makeTask([current, deliver = std::move(deliver)] {
            for (auto& entry : *current)
                entry.slot->deliver(deliver);
        });
        {
            std::lock_guard lock(mutex_);
            if (closed_ || (sessions_ && (token != session_ || slots_.empty())))
                return;
            requireCapacityLocked();
            *current = slots_;
            nextSequenceLocked();
            enqueueLocked(task);
        }
        drain();
    }
    void cancelSlot(Slot* target) noexcept {
        Entry removed;
        {
            std::lock_guard lock(mutex_);
            auto found =
                std::find_if(slots_.begin(), slots_.end(), [&](const auto& e) { return e.slot.get() == target; });
            if (found != slots_.end()) {
                removed = std::move(*found);
                slots_.erase(found);
                if (!closed_)
                    subscriberEdgeLocked(removed.cancelled, slots_.size());
            }
        }
        target->retire();
        drain();
    }
    void completeAll() noexcept {
        std::vector<Entry> retired;
        {
            std::lock_guard lock(mutex_);
            retired.swap(slots_);
        }
        completeEntries(retired);
    }
    static void completeEntries(std::vector<Entry>& retired) noexcept {
        for (auto& entry : retired)
            entry.slot->complete([](Callbacks& c) {
                if (c.onComplete)
                    c.onComplete();
            });
        retired.clear();
    }
    std::vector<Entry> slots_;
    TaskHandle closeTask_;
    bool closed_ = false;
    const bool sessions_;
    TaskHandle endTask_;
    std::shared_ptr<std::vector<Entry>> endedSlots_;
};
} // namespace detail
} // namespace rosa
