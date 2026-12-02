#pragma once

#include <atomic>
#include <chrono>
#include <functional>
#include <memory>
#include <thread>
#include <tl/expected.hpp>
#include <tl/optional.hpp>
#include <utility>

#include "rosa/ErrorHandling.h"
#include "rosa/direct/Lease.h"
#include "rosa/direct/Listener.h"
#include "rosa/direct/detail/ListenWorker.h"
#include "rosa/direct/detail/ReaderCore.h"

namespace rosa::direct {

namespace detail {
class HandleFactory;
}

// A FIFO read handle. One consumer at a time: calls on one Reader must not
// overlap, and while a Listener runs it owns the queue, so tryRead/read fail
// with kFailedPrecondition. Destroying the Reader ends its listening; leases
// already read stay valid.
//
// Errors: kDeadlineExceeded (nothing arrived in time), kUnavailable (no live
// writer), kResourceExhausted (too many leases still held; release some),
// kInvalidArgument (a malformed value was received and dropped; read returns
// at once and may simply be called again).
template <class T>
class Reader {
   public:
    using FailureType = Failure<TransportError>;
    using ValueCallback = std::function<void(Lease<T>)>;
    using ErrorCallback = std::function<void(const FailureType&)>;

    Reader() noexcept = default;
    Reader(const Reader&) = delete;
    Reader& operator=(const Reader&) = delete;
    Reader(Reader&& other) noexcept = default;
    Reader& operator=(Reader&& other) noexcept {
        if (this != &other) {
            close();
            state_ = std::move(other.state_);
        }
        return *this;
    }
    ~Reader() {
        close();
    }

    explicit operator bool() const noexcept {
        return state_ != nullptr;
    }

    // An empty Lease means nothing is queued right now.
    tl::expected<Lease<T>, FailureType> tryRead() {
        if (!state_ || state_->listening.load(std::memory_order_acquire))
            return failure(TransportError::kFailedPrecondition);
        auto received = state_->core->tryRead();
        if (!received)
            return tl::make_unexpected(received.error());
        return *received ? std::move(**received) : Lease<T>{};
    }

    // Waits up to timeout for the next queued value. A zero timeout still
    // returns an already queued value.
    tl::expected<Lease<T>, FailureType> read(std::chrono::nanoseconds timeout) {
        if (!state_ || state_->listening.load(std::memory_order_acquire))
            return failure(TransportError::kFailedPrecondition);
        const auto deadline = std::chrono::steady_clock::now() + timeout;
        for (;;) {
            auto received = state_->core->tryRead();
            if (!received)
                return tl::make_unexpected(received.error());
            if (*received)
                return std::move(**received);
            const auto now = std::chrono::steady_clock::now();
            if (now >= deadline)
                return failure(TransportError::kDeadlineExceeded);
            auto waited = state_->core->wait(deadline - now);
            if (!waited)
                return tl::make_unexpected(waited.error());
        }
    }

    // Delivers every value on an internal thread until the Listener is
    // cancelled or destroyed. Callbacks may keep leases; past the transport's
    // limit, kResourceExhausted is reported and delivery resumes once leases
    // are released. Errors are reported once per change of condition and never
    // end the listening; an exception from a callback or close of the Reader does.
    tl::expected<Listener, FailureType> listen(ValueCallback onValue, ErrorCallback onError = {}) {
        if (!state_)
            return failure(TransportError::kFailedPrecondition);
        if (!onValue)
            return failure(TransportError::kInvalidArgument);
        if (state_->listening.exchange(true, std::memory_order_acq_rel))
            return failure(TransportError::kFailedPrecondition);
        auto state = state_;
        auto lastError = std::make_shared<tl::optional<TransportError>>();
        try {
            return Listener(detail::ListenWorker::start(
                [state, lastError, onValue = std::move(onValue), onError = std::move(onError)] {
                    return step(*state, *lastError, onValue, onError);
                },
                [state] { state->listening.store(false, std::memory_order_release); }));
        } catch (...) {
            state_->listening.store(false, std::memory_order_release);
            return failure(TransportError::kResourceExhausted);
        }
    }

   private:
    friend class detail::HandleFactory;
    static constexpr std::chrono::milliseconds kWaitSlice{20};
    static constexpr std::chrono::milliseconds kRetryDelay{1};

    struct State {
        explicit State(std::shared_ptr<detail::ReaderCore<T>> c) : core(std::move(c)) {
        }
        std::shared_ptr<detail::ReaderCore<T>> core;
        std::atomic<bool> listening{false};
        std::atomic<bool> closed{false};
    };

    explicit Reader(std::shared_ptr<detail::ReaderCore<T>> core)
        : state_(core ? std::make_shared<State>(std::move(core)) : nullptr) {
    }
    static tl::unexpected<FailureType> failure(TransportError error) {
        return tl::make_unexpected(FailureType(error));
    }
    static TransportError reason(const FailureType& failure) noexcept {
        auto error = failure.template getIf<TransportError>();
        return error ? error->get() : TransportError::kUnknown;
    }
    static void report(tl::optional<TransportError>& last, const ErrorCallback& onError, const FailureType& reported) {
        const auto error = reason(reported);
        if (last && *last == error)
            return;
        last = error;
        if (onError)
            onError(reported);
    }
    // One listening iteration; false ends the listening.
    static bool step(State& state, tl::optional<TransportError>& last, const ValueCallback& onValue,
                     const ErrorCallback& onError) {
        if (state.closed.load(std::memory_order_acquire))
            return false;
        auto received = state.core->tryRead();
        if (received && *received) {
            last.reset();
            onValue(std::move(**received));
            return true;
        }
        if (!received) {
            const auto error = reason(received.error());
            if (error == TransportError::kCancelled)
                return false;
            report(last, onError, received.error());
            if (error == TransportError::kResourceExhausted) {
                std::this_thread::sleep_for(kRetryDelay);
                return true;
            }
            if (error == TransportError::kInvalidArgument)
                return true;
        }
        auto waited = state.core->wait(kWaitSlice);
        if (!waited) {
            if (reason(waited.error()) == TransportError::kCancelled)
                return false;
            report(last, onError, waited.error());
            std::this_thread::sleep_for(kWaitSlice);
        }
        return true;
    }
    void close() noexcept {
        if (!state_)
            return;
        state_->closed.store(true, std::memory_order_release);
        state_->core->close();
        state_.reset();
    }

    std::shared_ptr<State> state_;
};

} // namespace rosa::direct
