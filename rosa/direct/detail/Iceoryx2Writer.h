#pragma once

#include <atomic>
#include <cstdint>
#include <functional>
#include <iox2/iceoryx2.hpp>
#include <memory>
#include <new>
#include <tl/optional.hpp>
#include <type_traits>
#include <utility>

#include "rosa/direct/detail/HandleFactory.h"
#include "rosa/direct/detail/WriterCore.h"

namespace rosa::direct::detail {

// Write side over an iceoryx2 publisher plus a readiness notifier. A loan owns
// one uninitialized native sample; writing sends that very sample and then
// notifies. Hooks run on the caller's thread: `prepare` initializes a fresh
// loan and its view in place, `finalize` validates and completes it just before
// sending (false drops it with kInvalidArgument). For fixed payloads View is
// the payload.
template <class Payload, class Header, class View>
class Iceoryx2WriterCore final : public WriterCore<View>,
                                 public std::enable_shared_from_this<Iceoryx2WriterCore<Payload, Header, View>> {
   public:
    using FailureType = Failure<TransportError>;
    using Publisher = ::iox2::Publisher<::iox2::ServiceType::Ipc, Payload, Header>;
    using Notifier = ::iox2::Notifier<::iox2::ServiceType::Ipc>;
    using SampleUninit = ::iox2::SampleMutUninit<::iox2::ServiceType::Ipc, Payload, Header>;
    using Prepare = std::function<void(SampleUninit& sample, View& view)>;
    using Finalize = std::function<bool(SampleUninit& sample, View& view)>;

    // Assembled from ports the owner already created; `ports` keeps whatever
    // they depend on (node, service) alive with the core. maxLoans is the
    // publisher's max_loaned_samples; a loan beyond it fails here with
    // kResourceExhausted without reaching iceoryx2, whose C++ binding (0.8.1)
    // default-constructs the user header of a failed loan through a null
    // handle. 0 leaves the bound to iceoryx2, which is safe without a header.
    static std::shared_ptr<Iceoryx2WriterCore> assemble(std::shared_ptr<void> ports, Publisher publisher,
                                                        Notifier notifier, Prepare prepare, Finalize finalize = {},
                                                        uint64_t maxLoans = 0) {
        return std::shared_ptr<Iceoryx2WriterCore>(new Iceoryx2WriterCore(std::move(ports), std::move(publisher),
                                                                          std::move(notifier), std::move(prepare),
                                                                          std::move(finalize), maxLoans));
    }

    // Fixed-size payloads only.
    tl::expected<Loan<View>, FailureType> loan() override {
        if constexpr (::iox2::bb::IsSlice<Payload>::VALUE) {
            return unexpected(TransportError::kUnimplemented);
        } else {
            if (closed_.load(std::memory_order_acquire))
                return unexpected(TransportError::kUnavailable);
            Reservation reservation(*this);
            if (!reservation.held)
                return unexpected(TransportError::kResourceExhausted);
            auto loaned = publisher_.loan_uninit();
            if (!loaned.has_value())
                return unexpected(TransportError::kResourceExhausted);
            return wrap(std::move(loaned.value()), reservation);
        }
    }

    // Variable-length payloads only: count is the exact number of elements.
    // Not part of WriterCore; owners call it on this concrete core.
    tl::expected<Loan<View>, FailureType> loan(uint64_t count) {
        if constexpr (!::iox2::bb::IsSlice<Payload>::VALUE) {
            (void)count;
            return unexpected(TransportError::kUnimplemented);
        } else {
            if (closed_.load(std::memory_order_acquire))
                return unexpected(TransportError::kUnavailable);
            Reservation reservation(*this);
            if (!reservation.held)
                return unexpected(TransportError::kResourceExhausted);
            auto loaned = publisher_.loan_slice_uninit(count);
            if (!loaned.has_value())
                return unexpected(TransportError::kResourceExhausted);
            return wrap(std::move(loaned.value()), reservation);
        }
    }

    // Hands the service's history to readers that connected since the last
    // write and wakes them; a write does this by itself. For low-rate writers
    // whose late readers must not wait for the next write.
    void deliverHistory() noexcept {
        if (closed_.load(std::memory_order_acquire))
            return;
        (void)publisher_.update_connections();
        (void)notifier_.notify();
    }

    // Later writes fail with kUnavailable; outstanding loans stay valid.
    void close() noexcept {
        closed_.store(true, std::memory_order_release);
    }
    const void* owner() const noexcept {
        return static_cast<const WriterCore<View>*>(this);
    }

   private:
    // One reserved loan, returned on every path out of loan() that does not
    // hand it to a Context, exceptions included.
    struct Reservation {
        explicit Reservation(Iceoryx2WriterCore& owner) : core(owner), held(owner.reserve()) {
        }
        ~Reservation() {
            if (held)
                core.unreserve();
        }
        Reservation(const Reservation&) = delete;
        Reservation& operator=(const Reservation&) = delete;
        Iceoryx2WriterCore& core;
        bool held;
    };
    // Holds one reserved loan until the sample is sent or dropped.
    struct Context {
        Context(std::shared_ptr<Iceoryx2WriterCore> owner, SampleUninit value)
            : core(std::move(owner)), sample(std::move(value)) {
        }
        ~Context() {
            sample.reset();
            core->unreserve();
        }
        Context(const Context&) = delete;
        Context& operator=(const Context&) = delete;
        std::shared_ptr<Iceoryx2WriterCore> core;
        tl::optional<SampleUninit> sample;
        // Unused when the payload itself is the view.
        std::conditional_t<std::is_same<View, Payload>::value, char, View> view{};
    };

    Iceoryx2WriterCore(std::shared_ptr<void> ports, Publisher publisher, Notifier notifier, Prepare prepare,
                       Finalize finalize, uint64_t maxLoans)
        : ports_(std::move(ports)),
          publisher_(std::move(publisher)),
          notifier_(std::move(notifier)),
          prepare_(std::move(prepare)),
          finalize_(std::move(finalize)),
          maxLoans_(maxLoans) {
    }
    bool reserve() noexcept {
        if (maxLoans_ == 0)
            return true;
        uint64_t loaned = loaned_.load(std::memory_order_relaxed);
        do {
            if (loaned >= maxLoans_)
                return false;
        } while (!loaned_.compare_exchange_weak(loaned, loaned + 1, std::memory_order_acq_rel));
        return true;
    }
    void unreserve() noexcept {
        if (maxLoans_ != 0)
            loaned_.fetch_sub(1, std::memory_order_acq_rel);
    }
    static tl::unexpected<FailureType> unexpected(TransportError error) {
        return tl::make_unexpected(FailureType(error));
    }
    tl::expected<Loan<View>, FailureType> wrap(SampleUninit sample, Reservation& reservation) {
        auto context = std::make_unique<Context>(this->shared_from_this(), std::move(sample));
        // The context returns the reservation from here on.
        reservation.held = false;
        View* view = nullptr;
        if constexpr (std::is_same<View, Payload>::value)
            view = new (&context->sample->payload_mut()) Payload{};
        else
            view = &context->view;
        try {
            if (prepare_)
                prepare_(*context->sample, *view);
        } catch (...) {
            return unexpected(TransportError::kInternal);
        }
        auto loan = HandleFactory::makeLoan<View>(view, owner(), context.get(), &Iceoryx2WriterCore::release,
                                                  &Iceoryx2WriterCore::write);
        context.release();
        return loan;
    }
    static tl::expected<void, FailureType> write(void* raw) noexcept {
        auto* context = static_cast<Context*>(raw);
        auto& core = *context->core;
        if (core.closed_.load(std::memory_order_acquire))
            return unexpected(TransportError::kUnavailable);
        View* view = nullptr;
        if constexpr (std::is_same<View, Payload>::value)
            view = &context->sample->payload_mut();
        else
            view = &context->view;
        try {
            if (core.finalize_ && !core.finalize_(*context->sample, *view))
                return unexpected(TransportError::kInvalidArgument);
        } catch (...) {
            return unexpected(TransportError::kInternal);
        }
        auto sample = std::move(*context->sample);
        context->sample.reset();
        if (!::iox2::send(::iox2::assume_init(std::move(sample))).has_value())
            return unexpected(TransportError::kUnavailable);
        // Data precedes the hint; a failed hint does not mean undelivered data.
        if (!core.notifier_.notify().has_value())
            return unexpected(TransportError::kUnavailable);
        return {};
    }
    static void release(void* raw, View*, bool) noexcept {
        delete static_cast<Context*>(raw);
    }

    std::shared_ptr<void> ports_;
    Publisher publisher_;
    Notifier notifier_;
    Prepare prepare_;
    Finalize finalize_;
    const uint64_t maxLoans_;
    std::atomic<uint64_t> loaned_{0};
    std::atomic<bool> closed_{false};
};

} // namespace rosa::direct::detail
