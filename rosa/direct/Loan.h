#pragma once

#include <gsl/assert>
#include <tl/expected.hpp>
#include <utility>

#include "rosa/ErrorHandling.h"
#include "rosa/direct/detail/HandleCallbacks.h"

namespace rosa::direct {

namespace detail {
class HandleFactory;
}
template <class T>
class Writer;

// Writable access to a value in transport-owned memory, filled in place and
// handed back to the service or Writer that issued it. Destroying an unwritten
// loan discards it. Views into it are valid until it is handed back or dropped.
template <class T>
class [[nodiscard]] Loan {
   public:
    Loan() noexcept = default;
    Loan(const Loan&) = delete;
    Loan& operator=(const Loan&) = delete;
    Loan(Loan&& other) noexcept {
        moveFrom(other);
    }
    Loan& operator=(Loan&& other) noexcept {
        if (this != &other) {
            finish(false);
            moveFrom(other);
        }
        return *this;
    }
    ~Loan() {
        finish(false);
    }

    explicit operator bool() const noexcept {
        return data_ != nullptr;
    }
    T* get() const noexcept {
        return data_;
    }
    T& operator*() const noexcept {
        Expects(data_ != nullptr);
        return *data_;
    }
    T* operator->() const noexcept {
        Expects(data_ != nullptr);
        return data_;
    }
    // Discards the value now; the loan becomes empty.
    void reset() noexcept {
        finish(false);
    }

   private:
    friend class detail::HandleFactory;
    friend class Writer<T>;
    using FailureType = Failure<TransportError>;

    Loan(T* data, const void* owner, void* context, detail::LoanRelease<T> release, detail::LoanWrite write) noexcept
        : data_(data), owner_(owner), context_(context), release_(release), write_(write) {
        Expects(data != nullptr && release != nullptr);
    }

    // Consumes the loan on every outcome; a failed write cannot be retried.
    tl::expected<void, FailureType> write() && noexcept {
        Loan consumed(std::move(*this));
        if (!consumed || consumed.write_ == nullptr)
            return tl::make_unexpected(FailureType(TransportError::kFailedPrecondition));
        auto result = consumed.write_(consumed.context_);
        consumed.finish(result.has_value());
        return result;
    }
    void finish(bool written) noexcept {
        auto release = std::exchange(release_, nullptr);
        auto context = std::exchange(context_, nullptr);
        auto data = std::exchange(data_, nullptr);
        owner_ = nullptr;
        write_ = nullptr;
        if (release != nullptr)
            release(context, data, written);
    }
    void moveFrom(Loan& other) noexcept {
        data_ = std::exchange(other.data_, nullptr);
        owner_ = std::exchange(other.owner_, nullptr);
        context_ = std::exchange(other.context_, nullptr);
        release_ = std::exchange(other.release_, nullptr);
        write_ = std::exchange(other.write_, nullptr);
    }

    T* data_{nullptr};
    const void* owner_{nullptr};
    void* context_{nullptr};
    detail::LoanRelease<T> release_{nullptr};
    detail::LoanWrite write_{nullptr};
};

} // namespace rosa::direct
