#pragma once

#include <stdint.h>

#include <atomic>
#include <condition_variable>
#include <deque>
#include <functional>
#include <mutex>
#include <thread>
#include <utility>

namespace rosa::hardware::direct::detail {

// Publishes a servant's state changes in the order they happened, but never
// under the servant's own locks: observe callbacks of local views run inside a
// publication and may call the servant back.
//
// The servant queues a publication while it holds the lock that orders its
// state, and flushes once it holds no lock. One thread drains at a time; a
// flush from another thread waits until its own publications ran, so a call
// that changed state returns with every view of it updated. A flush from the
// draining thread itself (a callback calling the servant) and a flush while a
// hook holds it only queue: the outer drain or the end of the hook's call runs
// them.
class OrderedPublisher {
   public:
    using Task = std::function<void()>;

    // Under the lock that orders the state; tasks run in this order.
    void enqueue(Task task) {
        std::lock_guard<std::mutex> lock(mutex_);
        queue_.push_back(std::move(task));
        ++queued_;
        pending_.store(true, std::memory_order_release);
    }

    // With no servant lock held.
    void flush() {
        if (!pending_.load(std::memory_order_acquire))
            return;
        const auto self = std::this_thread::get_id();
        std::unique_lock<std::mutex> lock(mutex_);
        if (heldBy_.load(std::memory_order_acquire) == self)
            return;
        const uint64_t mine = queued_;
        for (;;) {
            if (finished_ >= mine)
                return;
            if (!draining_)
                break;
            if (drainer_ == self)
                return;
            done_.wait(lock);
        }
        draining_ = true;
        drainer_ = self;
        while (!queue_.empty()) {
            auto task = std::move(queue_.front());
            queue_.pop_front();
            lock.unlock();
            try {
                task();
            } catch (...) {
                // A throwing observer must not stop later publications.
            }
            lock.lock();
            ++finished_;
            done_.notify_all();
        }
        pending_.store(false, std::memory_order_release);
        draining_ = false;
        drainer_ = std::thread::id{};
        done_.notify_all();
    }

    // While a hook runs: publications it causes wait for the end of its call.
    class Hold {
       public:
        explicit Hold(OrderedPublisher& publisher) : publisher_(publisher) {
            publisher_.heldBy_.store(std::this_thread::get_id(), std::memory_order_release);
        }
        ~Hold() {
            publisher_.heldBy_.store(std::thread::id{}, std::memory_order_release);
        }
        Hold(const Hold&) = delete;
        Hold& operator=(const Hold&) = delete;

       private:
        OrderedPublisher& publisher_;
    };

    // Flushes when it goes out of scope; declare it before the locks it must outlive.
    class FlushOnExit {
       public:
        explicit FlushOnExit(OrderedPublisher& publisher) : publisher_(publisher) {
        }
        ~FlushOnExit() {
            publisher_.flush();
        }
        FlushOnExit(const FlushOnExit&) = delete;
        FlushOnExit& operator=(const FlushOnExit&) = delete;

       private:
        OrderedPublisher& publisher_;
    };

   private:
    std::mutex mutex_;
    std::condition_variable done_;
    std::deque<Task> queue_;
    uint64_t queued_{0};
    uint64_t finished_{0};
    bool draining_{false};
    std::thread::id drainer_{};
    // The thread running a hook; hooks of one servant never overlap.
    std::atomic<std::thread::id> heldBy_{};
    std::atomic<bool> pending_{false};
};

} // namespace rosa::hardware::direct::detail
