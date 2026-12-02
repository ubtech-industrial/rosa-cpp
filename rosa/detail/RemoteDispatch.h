// ts2x-generated: DO NOT EDIT.
#pragma once
#include <rosa/detail/CallbackTask.h>
#include <rosa/detail/Reactive.h>
#include <stddef.h>

#include <atomic>
#include <deque>
#include <memory>
#include <mutex>
#include <tl/optional.hpp>

namespace rosa {
namespace detail {
// One delivery owner and at most one unclaimed host node per source. Publishing
// the next batch hands off ownership; the old worker may still be returning.
// Frames are bounded separately from terminal state and the final event gap.
template <typename Value>
class RemoteDispatch : public CallbackTask {
   public:
    explicit RemoteDispatch(bool events, size_t limit = 256)
        : frames_(std::make_unique<Frames>()), events_(events), limit_(limit) {
    }

    void offer(Value value) noexcept {
        bool wake = false, cancel = false;
        {
            std::lock_guard lock(mutex_);
            if (ended_ || failure_ != Failure::kNone)
                return;
            try {
                const size_t required = dropped_ ? 2 : 1;
                if (frames_->size() + required > limit_) {
                    if (events_)
                        dropped_ = true;
                    else {
                        failure_ = Failure::kResourceExhausted;
                        cancel = requestCancelLocked();
                    }
                } else {
                    if (dropped_) {
                        frames_->emplace_back(::tl::nullopt);
                        dropped_ = false;
                    }
                    frames_->emplace_back(std::move(value));
                }
            } catch (const std::bad_alloc&) {
                failure_ = Failure::kResourceExhausted;
                cancel = requestCancelLocked();
            } catch (...) {
                failure_ = Failure::kInternal;
                cancel = requestCancelLocked();
            }
            if (!scheduled_) {
                scheduled_ = true;
                wake = true;
            }
        }
        if (cancel)
            cancelTransport();
        if (wake)
            schedule();
    }

    void finish() noexcept {
        bool wake = false;
        {
            std::lock_guard lock(mutex_);
            if (ended_)
                return;
            ended_ = true;
            if (!scheduled_) {
                scheduled_ = true;
                wake = true;
            }
        }
        if (wake)
            schedule();
    }

    void run() noexcept final {
        for (size_t count = 0; count < 64; ++count) {
            ::tl::optional<Value> frame;
            bool gap = false, terminal = false;
            try {
                {
                    std::lock_guard lock(mutex_);
                    if (frames_ && !frames_->empty()) {
                        frame = std::move(frames_->front());
                        frames_->pop_front();
                        gap = !frame;
                    } else if (dropped_) {
                        gap = true;
                        dropped_ = false;
                    } else if (ended_) {
                        terminal = true;
                        scheduled_ = false;
                    } else {
                        scheduled_ = false;
                        return;
                    }
                }
                if (terminal) {
                    completeDispatch();
                    return;
                }
                if (gap)
                    deliverGap();
                else
                    deliver(std::move(*frame));
            } catch (const std::bad_alloc&) {
                failDelivery(Failure::kResourceExhausted);
                return;
            } catch (const std::overflow_error&) {
                failDelivery(Failure::kResourceExhausted);
                return;
            } catch (...) {
                failDelivery(Failure::kInternal);
                return;
            }
        }
        // The old batch no longer touches delivery state after publishing this node.
        schedule();
    }

   protected:
    enum class Failure {
        kNone,
        kResourceExhausted,
        kInternal
    };
    Failure failure() const noexcept {
        return failure_.load();
    }
    virtual void schedule() noexcept = 0;
    virtual void cancelTransport() noexcept = 0;
    virtual void deliver(Value value) = 0;
    virtual void deliverGap() = 0;
    virtual void completeDispatch() noexcept = 0;

   private:
    using Frames = std::deque<::tl::optional<Value>>;
    bool requestCancelLocked() noexcept {
        if (cancelRequested_)
            return false;
        cancelRequested_ = true;
        return true;
    }
    void failDelivery(Failure reason) noexcept {
        // Detach without allocating, including when delivery itself ran out of memory.
        std::unique_ptr<Frames> discarded;
        bool cancel, terminal;
        {
            std::lock_guard lock(mutex_);
            failure_ = reason;
            discarded = std::move(frames_);
            dropped_ = false;
            cancel = requestCancelLocked();
            terminal = ended_;
            scheduled_ = false;
        }
        // Payload destruction and transport calls may reenter; ownership has already
        // been handed back. A later finish() can wake an otherwise idle failed node.
        discarded.reset();
        if (cancel)
            cancelTransport();
        if (terminal)
            completeDispatch();
    }
    std::mutex mutex_;
    std::unique_ptr<Frames> frames_;
    const bool events_;
    const size_t limit_;
    std::atomic<Failure> failure_{Failure::kNone};
    bool cancelRequested_ = false;
    bool dropped_ = false;
    bool scheduled_ = false;
    bool ended_ = false;
};
} // namespace detail
} // namespace rosa
