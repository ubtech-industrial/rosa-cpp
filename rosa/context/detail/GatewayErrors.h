#pragma once

#include <rosa/ErrorHandling.h>
#include <rosa/remote/TransportError.h>

#include <cstdint>
#include <string_view>

namespace rosa::context {

// Process-local reasons a gateway call can fail with before or around the
// per-provider business request. They are mapped to the method envelope's
// TransportError by the channel bindings; the numeric codes below are stable
// and are carried in Failure::code() so callers can branch on them without
// parsing messages. The wire protocol is unchanged.
enum class ServiceGatewayError {
    // No provider matched the binding and selector.
    kNotFound,
    // A default-Single method matched more than one provider.
    kMultipleCandidates,
    // The same complete identity appeared as conflicting records.
    kIdentityConflict,
    // A broadcast method returned unequal values.
    kAggregationConflict,
    // A broadcast method had at least one confirmed failure and one success.
    kPartialFailure,
    // The call ended on its deadline before every affected target was sent.
    kDeadlineExceeded,
    // The call was cancelled before every affected target was sent.
    kCancelled,
    // A provider had no endpoint this binding could use.
    kInvalidEndpoint,
    // The selector itself is invalid or widens the binding.
    kInvalidSelector,
    // The resolver could not be reached.
    kUnavailable,
    // Concurrency or resource slots were exhausted.
    kResourceExhausted,
    // A record's contract version was missing or did not match.
    kContractVersionMismatch,
    // The bound provider incarnation has permanently expired.
    kBindingExpired,
    // A resource belongs to a different provider or endpoint.
    kResourceOwnerMismatch,
    // Runtime shutdown rejected the call.
    kShutdown,
    // A request may have reached the provider but no definite response came
    // back. It must not be reported as "not executed".
    kOutcomeUnknown,
    // An unexpected internal failure.
    kInternal,
};

// Stable codes reserved for the aggregation/routing layer (1000-1099).
inline constexpr int32_t gatewayErrorCode(ServiceGatewayError value) noexcept {
    switch (value) {
    case ServiceGatewayError::kNotFound:
        return 1000;
    case ServiceGatewayError::kMultipleCandidates:
        return 1001;
    case ServiceGatewayError::kIdentityConflict:
        return 1002;
    case ServiceGatewayError::kAggregationConflict:
        return 1004;
    case ServiceGatewayError::kPartialFailure:
        return 1005;
    case ServiceGatewayError::kDeadlineExceeded:
        return 1006;
    case ServiceGatewayError::kCancelled:
        return 1007;
    case ServiceGatewayError::kInvalidEndpoint:
        return 1008;
    case ServiceGatewayError::kInvalidSelector:
        return 1009;
    case ServiceGatewayError::kUnavailable:
        return 1010;
    case ServiceGatewayError::kResourceExhausted:
        return 1011;
    case ServiceGatewayError::kInternal:
        return 1012;
    case ServiceGatewayError::kContractVersionMismatch:
        return 1013;
    case ServiceGatewayError::kShutdown:
        return 1014;
    case ServiceGatewayError::kBindingExpired:
        return 1015;
    case ServiceGatewayError::kOutcomeUnknown:
        return 1016;
    case ServiceGatewayError::kResourceOwnerMismatch:
        return 1017;
    }
    return 1012;
}

inline constexpr ::std::string_view toString(ServiceGatewayError value) noexcept {
    switch (value) {
    case ServiceGatewayError::kNotFound:
        return "NotFound";
    case ServiceGatewayError::kMultipleCandidates:
        return "MultipleCandidates";
    case ServiceGatewayError::kIdentityConflict:
        return "IdentityConflict";
    case ServiceGatewayError::kAggregationConflict:
        return "AggregationConflict";
    case ServiceGatewayError::kPartialFailure:
        return "PartialFailure";
    case ServiceGatewayError::kDeadlineExceeded:
        return "DeadlineExceeded";
    case ServiceGatewayError::kCancelled:
        return "Cancelled";
    case ServiceGatewayError::kInvalidEndpoint:
        return "InvalidEndpoint";
    case ServiceGatewayError::kInvalidSelector:
        return "InvalidSelector";
    case ServiceGatewayError::kUnavailable:
        return "Unavailable";
    case ServiceGatewayError::kResourceExhausted:
        return "ResourceExhausted";
    case ServiceGatewayError::kContractVersionMismatch:
        return "ContractVersionMismatch";
    case ServiceGatewayError::kBindingExpired:
        return "BindingExpired";
    case ServiceGatewayError::kResourceOwnerMismatch:
        return "ResourceOwnerMismatch";
    case ServiceGatewayError::kShutdown:
        return "Shutdown";
    case ServiceGatewayError::kOutcomeUnknown:
        return "OutcomeUnknown";
    case ServiceGatewayError::kInternal:
        return "Internal";
    }
    return {};
}

// The transport category a gateway failure is surfaced as. OutcomeUnknown
// keeps the underlying transport reason when the caller recorded one; the
// generic mapping below is used when no more specific reason survives.
inline constexpr ::rosa::remote::TransportError gatewayTransportReason(ServiceGatewayError value) noexcept {
    switch (value) {
    case ServiceGatewayError::kNotFound:
        return ::rosa::remote::TransportError::kPeerFault;
    case ServiceGatewayError::kIdentityConflict:
        return ::rosa::remote::TransportError::kPeerFault;
    case ServiceGatewayError::kAggregationConflict:
        return ::rosa::remote::TransportError::kPeerFault;
    case ServiceGatewayError::kDeadlineExceeded:
        return ::rosa::remote::TransportError::kTimeout;
    case ServiceGatewayError::kCancelled:
        return ::rosa::remote::TransportError::kCanceled;
    case ServiceGatewayError::kInvalidSelector:
        return ::rosa::remote::TransportError::kProtocol;
    case ServiceGatewayError::kUnavailable:
        return ::rosa::remote::TransportError::kDisconnected;
    case ServiceGatewayError::kResourceExhausted:
        return ::rosa::remote::TransportError::kOverloaded;
    case ServiceGatewayError::kOutcomeUnknown:
        return ::rosa::remote::TransportError::kUnknown;
    case ServiceGatewayError::kInternal:
        return ::rosa::remote::TransportError::kPeerFault;
    case ServiceGatewayError::kShutdown:
        return ::rosa::remote::TransportError::kDisconnected;
    case ServiceGatewayError::kMultipleCandidates:
    case ServiceGatewayError::kPartialFailure:
    case ServiceGatewayError::kInvalidEndpoint:
    case ServiceGatewayError::kContractVersionMismatch:
    case ServiceGatewayError::kBindingExpired:
    case ServiceGatewayError::kResourceOwnerMismatch:
        return ::rosa::remote::TransportError::kProtocol;
    }
    return ::rosa::remote::TransportError::kPeerFault;
}

using ServiceGatewayFailure = ::rosa::ErrorInfo<ServiceGatewayError>;

// Resolves the transport reason for a gateway failure from its stored reason.
inline ::rosa::remote::TransportError gatewayTransportReason(const ServiceGatewayFailure& failure) noexcept {
    if (const auto reason = failure.getIf<ServiceGatewayError>()) {
        return gatewayTransportReason(*reason);
    }
    return ::rosa::remote::TransportError::kPeerFault;
}

// A non-zero code recorded at construction is authoritative; otherwise the
// stable code for the stored gateway reason is used.
inline int32_t gatewayFailureCode(const ServiceGatewayFailure& failure) noexcept {
    if (failure.code() != 0) {
        return failure.code();
    }
    if (const auto reason = failure.getIf<ServiceGatewayError>()) {
        return gatewayErrorCode(*reason);
    }
    return gatewayErrorCode(ServiceGatewayError::kInternal);
}

// Maps a gateway failure onto a method's typed failure envelope. Every remote
// method envelope declares TransportError, so the transport category plus the
// stable code and message carry the routing/execution failure without changing
// the wire protocol or the method signature.
template <typename Envelope>
Envelope makeEnvelopeFailure(const ServiceGatewayFailure& failure) {
    return Envelope(gatewayTransportReason(failure), gatewayFailureCode(failure), failure.message());
}

} // namespace rosa::context
