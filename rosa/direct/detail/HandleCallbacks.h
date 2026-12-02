#pragma once

#include <tl/expected.hpp>

#include "rosa/ErrorHandling.h"

namespace rosa::direct::detail {

// Release runs exactly once per handle. For a loan, `written` reports whether
// the write succeeded; the adapter destroys or keeps its storage accordingly.
// Write must not destroy context; release does.
template <class T>
using LoanRelease = void (*)(void* context, T* data, bool written) noexcept;

using LoanWrite = tl::expected<void, Failure<TransportError>> (*)(void* context) noexcept;

template <class T>
using LeaseRelease = void (*)(void* context, const T* data) noexcept;

} // namespace rosa::direct::detail
