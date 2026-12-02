// ts2x-generated: DO NOT EDIT.
// ts2x Foundation subscription.
#pragma once
#include <rosa/detail/Reactive.h>

#include <condition_variable>
#include <memory>
#include <mutex>
#include <thread>
#include <utility>
namespace rosa {
/** The active, completed or cancelled lifecycle of an observation. */
enum class SubscriptionState {
    kActive,
    kCompleted,
    kCancelled
};
namespace detail {
class Observation {
   public:
    virtual ~Observation() = default;
    virtual void cancel() noexcept = 0;
    virtual SubscriptionState state() const noexcept = 0;
};
struct SubscriptionAccess;

// The terminal record outlives the callbacks and the source. Only an active
// observation or an in-flight callback retains either of those resources.
template <typename Callbacks>
class ObservationSlot final : public Observation {
   public:
    using Cancel = void (*)(ControlBlock*, ObservationSlot*) noexcept;
    ObservationSlot(std::shared_ptr<Callbacks> callbacks, std::shared_ptr<ControlBlock> parent, Cancel cancel)
        : callbacks_(std::move(callbacks)), parent_(std::move(parent)), cancel_(cancel) {
    }
    uint64_t born = 0;
    SubscriptionState state() const noexcept override {
        std::lock_guard lock(mutex_);
        return state_;
    }
    void cancel() noexcept override {
        std::shared_ptr<ControlBlock> parent;
        {
            std::lock_guard lock(mutex_);
            if (state_ == SubscriptionState::kActive)
                parent = parent_;
        }
        if (parent)
            cancel_(parent.get(), this);
        awaitQuiet();
    }
    void retire() noexcept {
        std::shared_ptr<Callbacks> retired;
        std::shared_ptr<ControlBlock> parent;
        bool cleaning = false;
        {
            std::lock_guard lock(mutex_);
            if (state_ != SubscriptionState::kActive)
                return;
            state_ = SubscriptionState::kCancelled;
            retired = std::move(callbacks_);
            parent = std::move(parent_);
            if (inFlight_ == 0) {
                cleaning = true;
                ++inFlight_;
                runningThread_ = std::this_thread::get_id();
            }
        }
        retired.reset();
        parent.reset();
        if (cleaning)
            finish();
        awaitQuiet();
    }
    template <typename Invoke>
    void deliver(Invoke&& invoke) noexcept {
        std::shared_ptr<Callbacks> callbacks;
        std::shared_ptr<ControlBlock> parent;
        {
            std::lock_guard lock(mutex_);
            if (state_ != SubscriptionState::kActive)
                return;
            callbacks = callbacks_;
            parent = parent_;
            ++inFlight_;
            runningThread_ = std::this_thread::get_id();
        }
        invokeCallback([&] { invoke(*callbacks); });
        // Capture destructors may re-enter cancel. Release outside the lock and
        // before announcing quiescence, so cancel also waits for capture cleanup.
        callbacks.reset();
        parent.reset();
        finish();
    }
    template <typename Invoke>
    void complete(Invoke&& invoke) noexcept {
        std::shared_ptr<Callbacks> callbacks;
        std::shared_ptr<ControlBlock> parent;
        {
            std::lock_guard lock(mutex_);
            if (state_ != SubscriptionState::kActive)
                return;
            state_ = SubscriptionState::kCompleted;
            callbacks = std::move(callbacks_);
            parent = std::move(parent_);
            ++inFlight_;
            runningThread_ = std::this_thread::get_id();
        }
        invokeCallback([&] { invoke(*callbacks); });
        callbacks.reset();
        parent.reset();
        finish();
    }

   private:
    void finish() noexcept {
        {
            std::lock_guard lock(mutex_);
            --inFlight_;
            if (!inFlight_)
                runningThread_ = {};
        }
        quiet_.notify_all();
    }
    void awaitQuiet() noexcept {
        std::unique_lock lock(mutex_);
        if (runningThread_ == std::this_thread::get_id())
            return;
        quiet_.wait(lock, [&] { return inFlight_ == 0; });
    }
    mutable std::mutex mutex_;
    std::condition_variable quiet_;
    SubscriptionState state_ = SubscriptionState::kActive;
    size_t inFlight_ = 0;
    std::thread::id runningThread_;
    std::shared_ptr<Callbacks> callbacks_;
    std::shared_ptr<ControlBlock> parent_;
    Cancel cancel_;
};
} // namespace detail
/** A move-only observation handle that cancels on destruction. */
class Subscription {
   public:
    Subscription() noexcept = default;
    Subscription(const Subscription&) = delete;
    Subscription& operator=(const Subscription&) = delete;
    Subscription(Subscription&& other) noexcept
        : observation_(std::atomic_exchange(&other.observation_, std::shared_ptr<detail::Observation>{})),
          terminal_(other.terminal_.exchange(SubscriptionState::kCancelled)) {
    }
    Subscription& operator=(Subscription&& other) noexcept {
        if (this != &other) {
            cancel();
            auto incoming = std::atomic_exchange(&other.observation_, std::shared_ptr<detail::Observation>{});
            std::atomic_store(&observation_, std::move(incoming));
            terminal_.store(other.terminal_.exchange(SubscriptionState::kCancelled));
        }
        return *this;
    }
    ~Subscription() {
        cancel();
    }
    /** Cancels and waits for in-flight callbacks, except a callback cancelling
     * itself. Do not hold a lock needed by a callback while cancelling from
     * another thread.
     */
    void cancel() noexcept {
        auto observation = std::atomic_load(&observation_);
        if (observation)
            observation->cancel();
    }
    SubscriptionState state() const noexcept {
        auto observation = std::atomic_load(&observation_);
        return observation ? observation->state() : terminal_.load();
    }
    bool active() const noexcept {
        return state() == SubscriptionState::kActive;
    }
    static Subscription completed() noexcept {
        Subscription result;
        result.terminal_.store(SubscriptionState::kCompleted);
        return result;
    }

   private:
    friend struct detail::SubscriptionAccess;
    explicit Subscription(std::shared_ptr<detail::Observation> observation) : observation_(std::move(observation)) {
    }
    std::shared_ptr<detail::Observation> observation_;
    std::atomic<SubscriptionState> terminal_{SubscriptionState::kCancelled};
};
namespace detail {
struct SubscriptionAccess {
    static Subscription make(std::shared_ptr<Observation> observation) noexcept {
        return Subscription(std::move(observation));
    }
};
} // namespace detail
} // namespace rosa
