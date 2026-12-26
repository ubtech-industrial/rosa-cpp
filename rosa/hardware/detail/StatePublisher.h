#pragma once

#include <rosa/StateSnapshot.h>
#include <rosa/StateView.h>
#include <rosa/detail/Reactive.h>
#include <rosa/detail/StateCore.h>

#include <memory>
#include <tl/optional.hpp>
#include <type_traits>
#include <utility>

namespace rosa::hardware::detail {

// Eager push-only state producer without requiring an initial value at construction.
// Vends StateViews that optionally retain an external owner (`keepAlive`).
template <typename Value, typename Error = ::rosa::NoError>
class StatePublisher {
    using Fault = ::rosa::detail::FaultFor<Error>;
    using State = ::rosa::detail::StateCore<Value, Error>;

   public:
    using Snapshot = ::rosa::StateSnapshot<Value, Error>;

    StatePublisher() : state_(new State(::tl::nullopt, false)) {
    }
    StatePublisher(const StatePublisher&) = delete;
    StatePublisher& operator=(const StatePublisher&) = delete;
    StatePublisher(StatePublisher&& other) noexcept : state_(std::exchange(other.state_, nullptr)) {
    }
    StatePublisher& operator=(StatePublisher&& other) noexcept {
        if (this != &other) {
            close();
            release();
            state_ = std::exchange(other.state_, nullptr);
        }
        return *this;
    }
    ~StatePublisher() {
        close();
        release();
    }

    [[nodiscard]] ::rosa::StateView<Value, Error> view(std::shared_ptr<void> keepAlive = {}) const {
        return ::rosa::detail::ObservationSourceAccess::make<::rosa::StateView<Value, Error>>(state_,
                                                                                              std::move(keepAlive));
    }

    [[nodiscard]] ::tl::optional<Snapshot> snapshot() const {
        return state_ ? state_->snapshot() : ::tl::nullopt;
    }

    void publish(Snapshot snapshot) {
        if (state_)
            state_->setSnapshot(std::move(snapshot));
    }

    void set(Value value) {
        if (state_)
            state_->set(std::move(value));
    }

    void close() noexcept {
        if (state_)
            state_->close();
    }

    template <typename F = Fault,
              std::enable_if_t<std::is_same_v<F, Fault> && !std::is_same_v<F, ::rosa::NoError>, int> = 0>
    void reportFault(const Fault& fault) {
        if (state_)
            state_->reportFault(fault);
    }

    template <typename F = Fault,
              std::enable_if_t<std::is_same_v<F, Fault> && !std::is_same_v<F, ::rosa::NoError>, int> = 0>
    void invalidate(const Fault& fault) {
        if (state_)
            state_->setSnapshot(Snapshot::faulted(fault));
    }

   private:
    void release() noexcept {
        if (state_ != nullptr) {
            state_->release();
            state_ = nullptr;
        }
    }

    State* state_ = nullptr;
};

} // namespace rosa::hardware::detail
