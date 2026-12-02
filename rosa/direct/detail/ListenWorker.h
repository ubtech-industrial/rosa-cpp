#pragma once
#include <atomic>
#include <condition_variable>
#include <functional>
#include <memory>
#include <mutex>
#include <thread>

namespace rosa::direct::detail {

// Runs one listening loop on its own thread. The thread and each Listener share
// ownership, so either may outlive the other. cancel() waits for the thread and
// every callback, and for step and finish to be released with what they hold
// (a reader's node, for example); called from a callback it only marks
// cancellation.
class ListenWorker {
   public:
    // Repeats step until it returns false or cancel(); finish runs once at the end.
    static std::shared_ptr<ListenWorker> start(std::function<bool()> step, std::function<void()> finish = {}) {
        auto worker = std::make_shared<ListenWorker>();
        std::thread([worker, step = std::move(step), finish = std::move(finish)]() mutable {
            {
                std::lock_guard<std::mutex> lock(worker->mutex_);
                worker->thread_ = std::this_thread::get_id();
            }
            try {
                while (worker->active_.load(std::memory_order_acquire) && step()) {
                }
            } catch (...) {
                // A callback failure completes this listening.
            }
            if (finish)
                finish();
            // Released before done_: the lambda itself is destroyed only after
            // cancel() may have returned.
            step = nullptr;
            finish = nullptr;
            {
                std::lock_guard<std::mutex> lock(worker->mutex_);
                worker->done_ = true;
                worker->active_.store(false, std::memory_order_release);
            }
            worker->condition_.notify_all();
        }).detach();
        return worker;
    }
    void cancel() noexcept {
        active_.store(false, std::memory_order_release);
        std::unique_lock<std::mutex> lock(mutex_);
        if (thread_ != std::this_thread::get_id())
            condition_.wait(lock, [this] { return done_; });
    }
    bool active() const noexcept {
        return active_.load(std::memory_order_acquire);
    }

   private:
    std::atomic<bool> active_{true};
    std::mutex mutex_;
    std::condition_variable condition_;
    std::thread::id thread_{};
    bool done_{false};
};

} // namespace rosa::direct::detail
