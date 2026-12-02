// ts2x-generated: DO NOT EDIT.
#pragma once
#include <rosa/Subscription.h>
#include <rosa/detail/StateSnapshot.h>

#include <algorithm>
#include <functional>
#include <memory>
#include <vector>
namespace rosa {
namespace detail {
template <typename Value, typename Issue>
class StateState final : public SerialState {
   public:
    using Snapshot = StateSnapshot<Value, Issue>;
    using SnapshotHandle = std::shared_ptr<const Snapshot>;
    using OnSnapshot = std::function<void(const Snapshot&)>;
    using OnComplete = std::function<void()>;
    struct Callbacks {
        OnSnapshot onSnapshot;
        OnComplete onComplete;
        std::shared_ptr<void> owner;
    };
    using Slot = ObservationSlot<Callbacks>;
    explicit StateState(::tl::optional<Snapshot> initial, bool sessions = false)
        : cache_(initial ? std::make_shared<const Snapshot>(*initial) : nullptr),
          closeTask_(makeTask([this] { completeAll(); })),
          sessions_(sessions) {
    }
    uint64_t session() const noexcept {
        std::lock_guard lock(mutex_);
        return session_;
    }
    void finishSession(uint64_t token) noexcept {
        TaskHandle task;
        SnapshotHandle old;
        {
            std::lock_guard lock(mutex_);
            if (!sessions_ || token != session_ || slots_.empty())
                return;
            endedSlots_->swap(slots_);
            old.swap(cache_);
            lastUpdate_.reset();
            task = endTask_;
            enqueueLocked(task);
        }
        drain();
    }
    ::tl::optional<Snapshot> snapshot() const {
        std::lock_guard lock(mutex_);
        return cache_ ? ::tl::optional<Snapshot>(*cache_) : ::tl::nullopt;
    }
    Subscription observe(OnSnapshot onSnapshot, OnComplete onComplete, std::shared_ptr<void> owner = {}) {
        auto callbacks =
            std::make_shared<Callbacks>(Callbacks{std::move(onSnapshot), std::move(onComplete), std::move(owner)});
        auto slot = std::make_shared<Slot>(callbacks, lease(), [](ControlBlock* parent, Slot* target) noexcept {
            static_cast<StateState*>(parent)->cancelSlot(target);
        });
        auto retired = sessions_ ? std::make_shared<std::vector<Entry>>() : nullptr;
        auto terminal = sessions_ ? makeTask([retired] { completeEntries(*retired); }) : nullptr;
        SnapshotHandle old;
        auto joined = makeSubscriberTask();
        auto cancelled = makeSubscriberTask();
        auto seed = std::make_shared<SnapshotHandle>();
        auto replay = makeTask([slot, seed] {
            slot->deliver([&](Callbacks& c) {
                if (c.onSnapshot)
                    c.onSnapshot(**seed);
            });
        });
        bool closed;
        {
            std::lock_guard lock(mutex_);
            closed = closed_;
            if (!closed) {
                requireCapacityLocked(cache_ ? 2 : 1);
                const bool starting = sessions_ && slots_.empty();
                if (starting && session_ == std::numeric_limits<uint64_t>::max())
                    throw std::overflow_error("remote session exhausted");
                // Vector growth is the last throwing operation before session commit.
                slots_.push_back({slot, cancelled});
                if (starting) {
                    ++session_;
                    old.swap(cache_);
                    lastUpdate_.reset();
                    endTask_.swap(terminal);
                    endedSlots_.swap(retired);
                }
                slot->born = sequence_;
                *seed = cache_;
                if (*seed)
                    enqueueLocked(replay);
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
    void set(Value value) {
        setSnapshot(Snapshot::current(std::move(value)));
    }
    void issue(const Issue& issue, uint64_t token = 0) {
        update(
            [&] {
                if (cache_) {
                    const auto value = cache_->valueHandle();
                    if (value && *value)
                        return Snapshot::stale(*value, issue);
                }
                return Snapshot::unavailable(issue);
            },
            token);
    }
    void setSnapshot(Snapshot snapshot, uint64_t token = 0) {
        update([&] { return std::move(snapshot); }, token);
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
    struct Update {
        SnapshotHandle snapshot;
        uint64_t sequence = 0;
        std::weak_ptr<Task> task;
        std::vector<Entry> subscribers;
    };
    template <typename Create>
    void update(Create create, uint64_t token) {
        auto item = std::make_shared<Update>();
        auto task = makeTask([item] {
            for (auto& entry : item->subscribers)
                entry.slot->deliver([&](Callbacks& c) {
                    if (c.onSnapshot)
                        c.onSnapshot(*item->snapshot);
                });
        });
        item->task = task;
        SnapshotHandle oldCache, oldPending, next;
        TaskHandle previousTask;
        std::shared_ptr<Update> previous;
        {
            std::lock_guard lock(mutex_);
            if (closed_ || (sessions_ && (token != session_ || slots_.empty())))
                return;
            previous = lastUpdate_.lock();
            // An Update can outlive its callback. Compare only live task identities;
            // a recycled replay/cancellation node must never look like this update.
            previousTask = previous ? previous->task.lock() : nullptr;
            next = std::make_shared<const Snapshot>(create());
            const bool merge =
                previousTask && tail_ == previousTask.get() && previous->snapshot->isCurrent() && next->isCurrent();
            if (!merge) {
                requireCapacityLocked();
                item->subscribers = slots_;
            }
            // No allocation or throwing copy follows this commit point.
            auto sequence = nextSequenceLocked();
            oldCache = std::move(cache_);
            cache_ = next;
            if (merge) {
                oldPending = std::move(previous->snapshot);
                previous->snapshot = std::move(next);
                previous->sequence = sequence;
            } else {
                item->snapshot = std::move(next);
                item->sequence = sequence;
                lastUpdate_ = item;
                enqueueLocked(task);
            }
        }
        drain();
    }
    void cancelSlot(Slot* target) noexcept {
        Entry removed;
        SnapshotHandle old;
        {
            std::lock_guard lock(mutex_);
            auto found =
                std::find_if(slots_.begin(), slots_.end(), [&](const auto& e) { return e.slot.get() == target; });
            if (found != slots_.end()) {
                removed = std::move(*found);
                slots_.erase(found);
                if (sessions_ && slots_.empty()) {
                    old.swap(cache_);
                    lastUpdate_.reset();
                }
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
    SnapshotHandle cache_;
    std::weak_ptr<Update> lastUpdate_;
    TaskHandle closeTask_;
    bool closed_ = false;
    const bool sessions_;
    TaskHandle endTask_;
    std::shared_ptr<std::vector<Entry>> endedSlots_;
};
} // namespace detail
} // namespace rosa
