#pragma once

#include <tl/expected.hpp>

#include "rosa/ErrorHandling.h"
#include "rosa/direct/Loan.h"

namespace rosa::direct::detail {

// A transport's write side behind Writer<T>. Loans it issues carry this core as
// owner and write through their own callback. Internally synchronized.
template <class T>
class WriterCore {
   public:
    using FailureType = Failure<TransportError>;
    virtual ~WriterCore() = default;
    virtual tl::expected<Loan<T>, FailureType> loan() = 0;
};

} // namespace rosa::direct::detail
