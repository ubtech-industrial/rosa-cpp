#pragma once

#include <memory>
#include <tl/expected.hpp>
#include <utility>

#include "rosa/direct/Lease.h"
#include "rosa/direct/Loan.h"
#include "rosa/direct/Reader.h"
#include "rosa/direct/Writer.h"

namespace rosa::direct::detail {

// The only way adapters build handles or reach their own loan context.
// `owner` identifies the issuing core so a loan cannot be handed to another.
class HandleFactory {
   public:
    template <class T>
    [[nodiscard]] static Loan<T> makeLoan(T* data, const void* owner, void* context, LoanRelease<T> release,
                                          LoanWrite write = nullptr) noexcept {
        return Loan<T>(data, owner, context, release, write);
    }
    template <class T>
    [[nodiscard]] static Lease<T> makeLease(const T* data, void* context, LeaseRelease<T> release) noexcept {
        return Lease<T>(data, context, release);
    }
    template <class T>
    [[nodiscard]] static Reader<T> makeReader(std::shared_ptr<ReaderCore<T>> core) {
        return Reader<T>(std::move(core));
    }
    template <class T>
    [[nodiscard]] static Writer<T> makeWriter(std::shared_ptr<WriterCore<T>> core) noexcept {
        return Writer<T>(std::move(core));
    }

    template <class T>
    static bool ownedBy(const Loan<T>& loan, const void* owner) noexcept {
        return loan && owner != nullptr && loan.owner_ == owner;
    }
    // The adapter context of a loan it issued, or nullptr for a foreign loan.
    template <class T>
    static void* contextOf(const Loan<T>& loan, const void* owner) noexcept {
        return ownedBy(loan, owner) ? loan.context_ : nullptr;
    }
    template <class T>
    static tl::expected<void, Failure<TransportError>> write(Loan<T>&& loan) noexcept {
        return std::move(loan).write();
    }
};

} // namespace rosa::direct::detail
