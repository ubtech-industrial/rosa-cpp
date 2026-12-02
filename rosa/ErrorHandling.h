// ts2x-generated: DO NOT EDIT.
// ts2x Foundation typed failure value, release 0.1.0.
#pragma once

#include <stdint.h>

#include <functional>
#include <string>
#include <tl/optional.hpp>
#include <type_traits>
#include <utility>
#include <variant>

namespace rosa {
namespace detail {
template <typename... Reasons>
struct AreDistinct : ::std::true_type {};

template <typename Reason, typename... Rest>
struct AreDistinct<Reason, Rest...>
    : ::std::bool_constant<(!(::std::is_same_v<Reason, Rest> || ...)) && AreDistinct<Rest...>::value> {};
} // namespace detail

/// A typed, value-like failure.  Access is by reason type so protocol field
/// order never becomes part of the Domain API.
template <typename... Reasons>
class Failure {
   public:
    static_assert(sizeof...(Reasons) > 0, "Failure needs at least one reason");
    static_assert((::std::is_enum_v<Reasons> && ...), "failure reasons must be enums");
    static_assert(detail::AreDistinct<Reasons...>::value, "failure reasons must be distinct");

    /** Creates a failure with one declared reason, an application code and a message. */
    template <typename Reason>
    explicit Failure(Reason reason, int32_t code = 0, ::std::string message = {})
        : reason_(reason), code_(code), message_(::std::move(message)) {
        static_assert((::std::is_same_v<Reason, Reasons> || ...), "failure reason is not declared by this Failure");
    }

    /** Tests whether the failure holds the requested reason type. */
    template <typename Reason>
    bool holds() const noexcept {
        static_assert((::std::is_same_v<Reason, Reasons> || ...), "failure reason is not declared by this Failure");
        return ::std::holds_alternative<Reason>(reason_);
    }

    /// The reason, when it is the one asked for.  It is an optional reference
    /// rather than a pointer so that holding one is never a reason to ask what
    /// happens when the reason is not there: `holds` and `getIf` are the two
    /// halves of one question, and the index of the reason in the type pack is
    /// not part of the answer.
    template <typename Reason>
    ::tl::optional<::std::reference_wrapper<const Reason>> getIf() const noexcept {
        static_assert((::std::is_same_v<Reason, Reasons> || ...), "failure reason is not declared by this Failure");
        if (const auto* reason = ::std::get_if<Reason>(&reason_)) {
            return ::std::cref(*reason);
        }
        return ::tl::nullopt;
    }

    /** Visits the stored reason. */
    template <typename Visitor>
    decltype(auto) visit(Visitor&& visitor) const {
        return ::std::visit(::std::forward<Visitor>(visitor), reason_);
    }

    /** Returns the application-specific error code. */
    int32_t code() const noexcept {
        return code_;
    }
    /** Returns the error message. */
    const ::std::string& message() const noexcept {
        return message_;
    }

    /// Two failures are the same when they carry the same reason, code and
    /// message.  It is a value type, so a caller can compare what it was
    /// handed with what it expected without taking the reason apart first.
    friend bool operator==(const Failure& left, const Failure& right) noexcept {
        return left.reason_ == right.reason_ && left.code_ == right.code_ && left.message_ == right.message_;
    }
    friend bool operator!=(const Failure& left, const Failure& right) noexcept {
        return !(left == right);
    }

   private:
    ::std::variant<Reasons...> reason_;
    int32_t code_ = 0;
    ::std::string message_;
};

/// A typed issue carried by a reactive capability.  It is intentionally a
/// distinct type from Failure: method errors and stream issues have different
/// meanings even though they carry the same reason, code and message fields.
template <typename... Reasons>
class Issue final {
   public:
    template <typename Reason>
    explicit Issue(Reason reason, int32_t code = 0, ::std::string message = {})
        : value_(reason, code, ::std::move(message)) {
    }

    template <typename Reason>
    bool holds() const noexcept {
        return value_.template holds<Reason>();
    }

    template <typename Reason>
    ::tl::optional<::std::reference_wrapper<const Reason>> getIf() const noexcept {
        return value_.template getIf<Reason>();
    }

    template <typename Visitor>
    decltype(auto) visit(Visitor&& visitor) const {
        return value_.visit(::std::forward<Visitor>(visitor));
    }

    int32_t code() const noexcept {
        return value_.code();
    }
    const ::std::string& message() const noexcept {
        return value_.message();
    }

    friend bool operator==(const Issue& left, const Issue& right) noexcept {
        return left.value_ == right.value_;
    }
    friend bool operator!=(const Issue& left, const Issue& right) noexcept {
        return !(left == right);
    }

   private:
    Failure<Reasons...> value_;
};

/// Fixed transport categories carried alongside Domain failure reasons.
enum class TransportError : int32_t {
    kCancelled = 0,
    kUnknown = 1,
    kInvalidArgument = 2,
    kDeadlineExceeded = 3,
    kNotFound = 4,
    kAlreadyExists = 5,
    kPermissionDenied = 6,
    kResourceExhausted = 7,
    kFailedPrecondition = 8,
    kAborted = 9,
    kOutOfRange = 10,
    kUnimplemented = 11,
    kInternal = 12,
    kUnavailable = 13,
    kUnauthenticated = 14,
};
} // namespace rosa
