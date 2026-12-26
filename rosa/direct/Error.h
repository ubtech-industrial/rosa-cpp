#pragma once

#include <stdint.h>

#include <algorithm>
#include <array>
#include <string_view>
#include <tl/expected.hpp>
#include <type_traits>

namespace rosa::direct {

enum class ErrorReason : uint32_t {
    kPeerUnavailable = 1,
    kTimeout,
    kDeadlineExceeded,
    kLoanPoolExhausted,
    kLeaseLimitReached,
    kQueueFull,
    kCapacityExceeded,
    kPayloadTooLarge,
    kCorruptedPayload,
    kValidationRejected,
    kChannelClosed,
    kCanceled,
    kBackendFailure,
    kLayoutMismatch,
    kInvalidName,
    kInvalidConfiguration,
    kCallbackFailed,
    kResponseAlreadyTaken,
    kHistoryDisabled,
    kUnauthenticated,
    kPermissionDenied,
    kAuthorizationRevoked,
    kWouldDeadlock,
    kPeerFault,
    kUnknown = 0xFFFF
};
enum class ErrorCategory : uint8_t {
    kConnectivity,
    kTimeout,
    kBackpressure,
    kResource,
    kData,
    kConfiguration,
    kLifecycle,
    kBackend,
    kAccess,
    kUnknown
};

[[nodiscard]] constexpr std::string_view toString(ErrorReason reason) noexcept {
    constexpr std::string_view labels[] = {"peer unavailable",    "timeout",
                                           "deadline exceeded",   "loan pool exhausted",
                                           "lease limit reached", "queue full",
                                           "capacity exceeded",   "payload too large",
                                           "corrupted payload",   "validation rejected",
                                           "channel closed",      "canceled",
                                           "backend failure",     "layout mismatch",
                                           "invalid name",        "invalid configuration",
                                           "callback failed",     "response already taken",
                                           "history disabled",    "unauthenticated",
                                           "permission denied",   "authorization revoked",
                                           "would deadlock",      "peer fault"};
    auto index = static_cast<uint32_t>(reason);
    return index > 0 && index <= std::size(labels) ? labels[index - 1] : "unknown";
}
[[nodiscard]] constexpr std::string_view toString(ErrorCategory category) noexcept {
    constexpr std::string_view labels[] = {"connectivity",  "timeout",   "backpressure", "resource", "data",
                                           "configuration", "lifecycle", "backend",      "access",   "unknown"};
    auto index = static_cast<uint8_t>(category);
    return index < std::size(labels) ? labels[index] : "unknown";
}
[[nodiscard]] constexpr bool isRetryable(ErrorReason reason) noexcept {
    switch (reason) {
    case ErrorReason::kPeerUnavailable:
    case ErrorReason::kTimeout:
    case ErrorReason::kLoanPoolExhausted:
    case ErrorReason::kLeaseLimitReached:
    case ErrorReason::kQueueFull:
    case ErrorReason::kCapacityExceeded:
        return true;
    default:
        return false;
    }
}
namespace detail {
struct ErrorWireCodec;
}

class Error {
   public:
    static constexpr size_t kMaxMessageLength = 127;
    explicit Error(ErrorReason reason, int32_t code = 0, std::string_view message = {}) noexcept
        : reason_(reason), code_(code), length_(static_cast<uint8_t>(std::min(message.size(), kMaxMessageLength))) {
        if (message.data() && length_)
            std::copy_n(message.data(), length_, message_.data());
    }
    explicit Error(ErrorReason reason, std::string_view message) noexcept : Error(reason, 0, message) {
    }

    [[nodiscard]] ErrorReason reason() const noexcept {
        return reason_;
    }
    [[nodiscard]] ErrorCategory category() const noexcept {
        switch (reason_) {
        case ErrorReason::kPeerUnavailable:
            return ErrorCategory::kConnectivity;
        case ErrorReason::kTimeout:
        case ErrorReason::kDeadlineExceeded:
            return ErrorCategory::kTimeout;
        case ErrorReason::kLoanPoolExhausted:
        case ErrorReason::kLeaseLimitReached:
        case ErrorReason::kQueueFull:
            return ErrorCategory::kBackpressure;
        case ErrorReason::kCapacityExceeded:
            return ErrorCategory::kResource;
        case ErrorReason::kPayloadTooLarge:
        case ErrorReason::kCorruptedPayload:
        case ErrorReason::kValidationRejected:
        case ErrorReason::kLayoutMismatch:
            return ErrorCategory::kData;
        case ErrorReason::kInvalidName:
        case ErrorReason::kInvalidConfiguration:
        case ErrorReason::kHistoryDisabled:
            return ErrorCategory::kConfiguration;
        case ErrorReason::kUnauthenticated:
        case ErrorReason::kPermissionDenied:
        case ErrorReason::kAuthorizationRevoked:
            return ErrorCategory::kAccess;
        case ErrorReason::kWouldDeadlock:
        case ErrorReason::kResponseAlreadyTaken:
        case ErrorReason::kChannelClosed:
        case ErrorReason::kCanceled:
        case ErrorReason::kCallbackFailed:
            return ErrorCategory::kLifecycle;
        case ErrorReason::kBackendFailure:
        case ErrorReason::kPeerFault:
            return ErrorCategory::kBackend;
        default:
            return ErrorCategory::kUnknown;
        }
    }
    [[nodiscard]] int32_t code() const noexcept {
        return code_;
    }
    [[nodiscard]] std::string_view message() const noexcept {
        return {message_.data(), std::min<size_t>(length_, message_.size())};
    }

    [[nodiscard]] friend bool operator==(const Error& lhs, const Error& rhs) noexcept {
        return lhs.reason_ == rhs.reason_ && lhs.code_ == rhs.code_ && lhs.message() == rhs.message();
    }
    [[nodiscard]] friend bool operator!=(const Error& lhs, const Error& rhs) noexcept {
        return !(lhs == rhs);
    }

   private:
    friend struct detail::ErrorWireCodec;
    ErrorReason reason_;
    int32_t code_;
    uint8_t length_;
    std::array<char, kMaxMessageLength> message_{};
};
static_assert(sizeof(Error) == 136 && std::is_trivially_copyable_v<Error>);

namespace detail {
inline tl::unexpected<Error> fail(ErrorReason reason, int32_t code = 0, std::string_view message = {}) noexcept {
    return tl::make_unexpected(Error(reason, code, message));
}
inline tl::unexpected<Error> fail(ErrorReason reason, std::string_view message) noexcept {
    return tl::make_unexpected(Error(reason, 0, message));
}
inline bool isRejection(ErrorReason reason) noexcept {
    switch (reason) {
    case ErrorReason::kValidationRejected:
    case ErrorReason::kCorruptedPayload:
    case ErrorReason::kPermissionDenied:
    case ErrorReason::kUnauthenticated:
    case ErrorReason::kAuthorizationRevoked:
    case ErrorReason::kPeerFault:
    case ErrorReason::kUnknown:
        return true;
    default:
        return false;
    }
}
struct ErrorWireCodec {
    static Error decode(const Error& shared) noexcept {
        const auto snapshot = shared;
        const auto rawReason = static_cast<uint32_t>(snapshot.reason_);
        if (snapshot.length_ > snapshot.message_.size() || rawReason == 0 ||
            rawReason > static_cast<uint32_t>(ErrorReason::kUnknown)) {
            return Error(ErrorReason::kCorruptedPayload, "malformed RPC error");
        }
        const bool known = (rawReason >= 1 && rawReason <= static_cast<uint32_t>(ErrorReason::kPeerFault)) ||
                           snapshot.reason_ == ErrorReason::kUnknown;
        if (!known) {
            return Error(ErrorReason::kUnknown, snapshot.code_, snapshot.message());
        }
        return snapshot;
    }
};
} // namespace detail
} // namespace rosa::direct
