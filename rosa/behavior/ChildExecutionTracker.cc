#include "rosa/behavior/ChildExecutionTracker.h"

#include <chrono>
#include <condition_variable>
#include <utility>

namespace behavior {
namespace {

bool isTerminal(rosa::behavior::SkillExecutionState state) {
    return state == rosa::behavior::SkillExecutionState::kSucceeded ||
           state == rosa::behavior::SkillExecutionState::kFailed ||
           state == rosa::behavior::SkillExecutionState::kStopped;
}

tl::optional<ChildExecutionSnapshot> fromStatus(const rosa::behavior::SkillExecutionStatus& status) {
    ChildExecutionSnapshot snapshot;
    snapshot.state = status.state;
    if (status.progress)
        snapshot.progress = status.progress;
    if (status.successResult) {
        snapshot.terminalResult = status.successResult;
    } else if (status.failure && status.failure->skillDetail) {
        snapshot.terminalResult = status.failure->skillDetail;
    }
    return snapshot;
}

} // namespace

struct ChildExecutionTracker::Observation {
    std::mutex mutex;
    std::condition_variable changed;
    tl::optional<ChildExecutionSnapshot> current;
    bool closed = false;
    ChildView view;
    rosa::Subscription subscription;
};

ChildExecutionTracker::~ChildExecutionTracker() {
    cancel();
}

bool ChildExecutionTracker::observe(rosa::behavior::SkillContext& context) {
    cancel();
    std::lock_guard<std::mutex> lock(mutex_);
    context_ = &context;
    return true;
}

std::shared_ptr<ChildExecutionTracker::Observation> ChildExecutionTracker::observationFor(
    const std::string& executionId) const {
    rosa::behavior::SkillContext* context;
    std::size_t generation;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        const auto found = observations_.find(executionId);
        if (found != observations_.end())
            return found->second;
        if (!context_ || executionId.empty())
            return {};
        context = context_;
        generation = generation_;
    }
    // Providers may synchronously replay or invoke application code. Do not hold
    // the tracker mutex while creating a view, subscribing, or cancelling it.
    auto observation = std::make_shared<Observation>();
    observation->view = context->observeChildStatus(executionId);
    const auto weak = std::weak_ptr<Observation>(observation);
    observation->subscription = observation->view.subscribe(
        [weak](const auto& snapshot) {
            if (auto state = weak.lock()) {
                {
                    std::lock_guard<std::mutex> lock(state->mutex);
                    state->current = snapshot.isCurrent() ? fromStatus(snapshot.current()) : tl::nullopt;
                }
                state->changed.notify_all();
            }
        },
        [weak] {
            if (auto state = weak.lock()) {
                {
                    std::lock_guard<std::mutex> lock(state->mutex);
                    state->closed = true;
                }
                state->changed.notify_all();
            }
        });
    {
        std::lock_guard<std::mutex> lock(observation->mutex);
        // A closed StateView keeps its snapshot but subscribe() only completes.
        // Preserve that terminal value without overwriting a newer callback.
        if (!observation->current) {
            const auto initial = observation->view.snapshot();
            if (initial && initial->isCurrent())
                observation->current = fromStatus(initial->current());
        }
    }
    std::shared_ptr<Observation> selected;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (generation_ == generation && context_ == context)
            selected = observations_.emplace(executionId, observation).first->second;
    }
    return selected;
}

tl::optional<ChildExecutionSnapshot> ChildExecutionTracker::snapshot(const std::string& executionId) const {
    const auto observation = observationFor(executionId);
    if (!observation)
        return tl::nullopt;
    std::lock_guard<std::mutex> lock(observation->mutex);
    return observation->current;
}

bool ChildExecutionTracker::waitForTerminal(const std::string& executionId, rosa::behavior::SkillDuration timeout,
                                            ChildExecutionSnapshot* result) const {
    const auto observation = observationFor(executionId);
    if (!observation)
        return false;
    std::unique_lock<std::mutex> lock(observation->mutex);
    const auto ready = [&] {
        return observation->closed || (observation->current && isTerminal(observation->current->state));
    };
    if (!observation->changed.wait_for(lock, timeout, ready) || !observation->current ||
        !isTerminal(observation->current->state))
        return false;
    if (result)
        *result = *observation->current;
    return true;
}

void ChildExecutionTracker::cancel() {
    decltype(observations_) observations;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        ++generation_;
        context_ = nullptr;
        observations.swap(observations_);
    }
    for (const auto& [id, observation] : observations) {
        {
            std::lock_guard<std::mutex> lock(observation->mutex);
            observation->closed = true;
        }
        observation->changed.notify_all();
        observation->subscription.unsubscribe();
    }
}

} // namespace behavior
