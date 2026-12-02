// ts2x-generated: DO NOT EDIT.
// ts2x Foundation reactive runtime internals.
#pragma once
#include <stddef.h>
#include <stdint.h>

#include <atomic>
#include <cstdio>
#include <exception>
#include <functional>
#include <limits>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <utility>
namespace rosa {
namespace detail {
struct NoIssue final {};
using CallbackErrorHandler = void (*)(std::exception_ptr);
inline void defaultCallbackErrorHandler(std::exception_ptr) noexcept {
    std::fputs("ts2x: observation callback threw\n", stderr);
}
inline std::atomic<CallbackErrorHandler>& callbackErrorHandler() noexcept {
    static std::atomic<CallbackErrorHandler> handler{defaultCallbackErrorHandler};
    return handler;
}
inline void setCallbackErrorHandler(CallbackErrorHandler handler) noexcept {
    callbackErrorHandler().store(handler ? handler : defaultCallbackErrorHandler);
}
template <typename Callback>
void invokeCallback(Callback&& callback) noexcept {
    try {
        std::forward<Callback>(callback)();
    } catch (...) {
        auto error = std::current_exception();
        try {
            callbackErrorHandler().load()(error);
        } catch (...) {
            defaultCallbackErrorHandler(error);
        }
    }
}
class ControlBlock {
   public:
    ControlBlock(const ControlBlock&) = delete;
    ControlBlock& operator=(const ControlBlock&) = delete;
    void retain() noexcept {
        references_.fetch_add(1, std::memory_order_relaxed);
    }
    void release() noexcept {
        if (references_.fetch_sub(1, std::memory_order_acq_rel) == 1)
            delete this;
    }
    std::shared_ptr<ControlBlock> lease() {
        retain();
        return std::shared_ptr<ControlBlock>(this, [](ControlBlock* block) { block->release(); });
    }

   protected:
    ControlBlock() noexcept = default;
    virtual ~ControlBlock() = default;

   private:
    std::atomic<size_t> references_{1};
};
using SubscriberObserver = std::function<void(size_t)>;
using SessionSubscriberObserver = std::function<void(size_t, uint64_t)>;

// State mutations and enqueueing share one mutex. Taking a job never calls
// user code or destroys captures under that mutex. Cancellation uses a node
// allocated when the subscription was created, including its observer edge.
class SerialState : public ControlBlock {
   protected:
    struct Task {
        std::function<void()> run;
        std::shared_ptr<Task> next;
        std::shared_ptr<SessionSubscriberObserver> observer;
        size_t count = 0;
        uint64_t generation = 0;
        uint64_t session = 0;
    };
    using TaskHandle = std::shared_ptr<Task>;
    static constexpr size_t kPendingLimit = 1024;
    template <typename Job>
    TaskHandle makeTask(Job&& job) {
        auto task = std::make_shared<Task>();
        task->run = std::forward<Job>(job);
        return task;
    }
    TaskHandle makeSubscriberTask() {
        auto task = std::make_shared<Task>();
        task->run = [this, raw = task.get()] {
            {
                std::lock_guard lock(mutex_);
                if (raw->generation != observerGeneration_)
                    return;
            }
            if (raw->observer)
                invokeCallback([&] { (*raw->observer)(raw->count, raw->session); });
        };
        return task;
    }
    void requireCapacityLocked(size_t count = 1) const {
        if (count > kPendingLimit || queued_ > kPendingLimit - count)
            throw std::overflow_error("reactive dispatch capacity exceeded");
    }
    void enqueueLocked(const TaskHandle& task) noexcept {
        if (tail_)
            tail_->next = task;
        else
            head_ = task;
        tail_ = task.get();
        ++queued_;
    }
    void subscriberEdgeLocked(const TaskHandle& task, size_t count) noexcept {
        if (!observer_)
            return;
        task->observer = observer_;
        task->count = count;
        task->generation = observerGeneration_;
        task->session = session_;
        enqueueLocked(task);
    }
    uint64_t nextSequenceLocked() {
        if (sequence_ == std::numeric_limits<uint64_t>::max())
            throw std::overflow_error("reactive sequence exhausted");
        return ++sequence_;
    }
    void drain() noexcept {
        retain();
        struct Guard {
            SerialState* state;
            ~Guard() {
                state->release();
            }
        } guard{this};
        {
            std::lock_guard lock(mutex_);
            if (dispatching_)
                return;
            dispatching_ = true;
        }
        for (;;) {
            TaskHandle task;
            {
                std::lock_guard lock(mutex_);
                if (!head_) {
                    dispatching_ = false;
                    return;
                }
                task = std::move(head_);
                head_ = std::move(task->next);
                if (!head_)
                    tail_ = nullptr;
                --queued_;
            }
            invokeCallback([&] { task->run(); });
        }
    }

   public:
    void onSubscribers(SubscriberObserver observer) {
        onSessionSubscribers(observer ? SessionSubscriberObserver([observer = std::move(observer)](
                                                                      size_t count, uint64_t) { observer(count); })
                                      : SessionSubscriberObserver{});
    }
    void onSessionSubscribers(SessionSubscriberObserver observer) {
        auto replacement = observer ? std::make_shared<SessionSubscriberObserver>(std::move(observer)) : nullptr;
        {
            std::lock_guard lock(mutex_);
            observer_.swap(replacement);
            ++observerGeneration_;
        }
    }

   protected:
    mutable std::mutex mutex_;
    uint64_t sequence_ = 0;
    uint64_t session_ = 0;
    Task* tail_ = nullptr;

   private:
    TaskHandle head_;
    std::shared_ptr<SessionSubscriberObserver> observer_;
    uint64_t observerGeneration_ = 0;
    size_t queued_ = 0;
    bool dispatching_ = false;
};
} // namespace detail
} // namespace rosa
