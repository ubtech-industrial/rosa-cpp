#pragma once

#include <memory>
#include <tl/expected.hpp>
#include <utility>

#include "rosa/ErrorHandling.h"
#include "rosa/direct/Loan.h"
#include "rosa/direct/detail/WriterCore.h"

namespace rosa::direct {

namespace detail {
class HandleFactory;
}

// A write handle: loan(), fill in place, write(std::move(loan)). Internally
// synchronized. Outstanding loans keep the transport alive after the Writer.
template <class T>
class Writer {
   public:
    using FailureType = Failure<TransportError>;

    Writer() noexcept = default;
    Writer(const Writer&) = delete;
    Writer& operator=(const Writer&) = delete;
    Writer(Writer&&) noexcept = default;
    Writer& operator=(Writer&&) noexcept = default;
    ~Writer() = default;

    explicit operator bool() const noexcept {
        return core_ != nullptr;
    }
    tl::expected<Loan<T>, FailureType> loan() {
        if (!core_)
            return tl::make_unexpected(FailureType(TransportError::kFailedPrecondition));
        return core_->loan();
    }
    // Consumes a loan from this Writer on every outcome. An empty or foreign
    // loan is rejected with kInvalidArgument and left with the caller.
    tl::expected<void, FailureType> write(Loan<T>&& loan) noexcept {
        if (!core_ || !loan || loan.owner_ != core_.get())
            return tl::make_unexpected(FailureType(TransportError::kInvalidArgument));
        return std::move(loan).write();
    }

   private:
    friend class detail::HandleFactory;
    explicit Writer(std::shared_ptr<detail::WriterCore<T>> core) noexcept : core_(std::move(core)) {
    }
    std::shared_ptr<detail::WriterCore<T>> core_;
};

} // namespace rosa::direct
