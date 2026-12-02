#pragma once

#include <cstdint>

namespace rosa::service {
// Stable codes in the existing Failure envelope; no protocol enum changes.
enum class RegistrationErrorCode : ::int32_t {
    kIdentityConflict = 2001,
    kUnknownSession = 2002,
    kInvalidKey = 2003,
};
} // namespace rosa::service
