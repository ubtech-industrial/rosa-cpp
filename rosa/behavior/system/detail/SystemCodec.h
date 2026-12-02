// ts2x-generated: DO NOT EDIT.
#pragma once

#include <rosa/ErrorHandling.h>
#include <rosa/Types.h>
#include <stddef.h>
#include <stdint.h>

#include <stdexcept>
#include <string>
#include <tl/expected.hpp>
#include <tl/optional.hpp>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

#include "rosa/behavior/SkillLifecycle.h"
#include "rosa/behavior/SkillTypes.h"
#include "rosa/behavior/detail/BehaviorCodec.h"
#include "rosa/behavior/system/SkillScheduler.h"
#include "rosa/behavior/system/grpc/system.pb.h"
namespace rosa::behavior::system {
namespace detail {

// The error a frame the Domain cannot represent reports.  It is a
// transport fault rather than a caller-visible reason.
using TransportFailure = ::rosa::Failure<::rosa::TransportError>;

::tl::expected<::rosa::Failure<::rosa::behavior::system::SkillSchedulingError, ::rosa::TransportError>,
               TransportFailure>
decodeSkillSchedulerClearResumeInterventionError(
    const ::rosa::behavior::system::grpc::SkillSchedulerClearResumeInterventionError& wire);
::rosa::behavior::system::grpc::SkillSchedulerClearResumeInterventionError
encodeSkillSchedulerClearResumeInterventionError(
    const ::rosa::Failure<::rosa::behavior::system::SkillSchedulingError, ::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct SkillSchedulerClearResumeInterventionRequestArguments {
    ::rosa::behavior::SkillExecutionId executionId;
};

::rosa::behavior::system::grpc::SkillSchedulerClearResumeInterventionRequest
encodeSkillSchedulerClearResumeInterventionRequest(const SkillSchedulerClearResumeInterventionRequestArguments& domain);
::tl::expected<SkillSchedulerClearResumeInterventionRequestArguments, TransportFailure>
decodeSkillSchedulerClearResumeInterventionRequest(
    const ::rosa::behavior::system::grpc::SkillSchedulerClearResumeInterventionRequest& wire);

::tl::expected<
    ::tl::expected<void, ::rosa::Failure<::rosa::behavior::system::SkillSchedulingError, ::rosa::TransportError>>,
    TransportFailure>
decodeSkillSchedulerClearResumeInterventionResponse(
    const ::rosa::behavior::system::grpc::SkillSchedulerClearResumeInterventionResponse& wire);
::rosa::behavior::system::grpc::SkillSchedulerClearResumeInterventionResponse
encodeSkillSchedulerClearResumeInterventionResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::behavior::system::SkillSchedulingError, ::rosa::TransportError>>&
        domain);

::tl::expected<::rosa::Failure<::rosa::TransportError>, TransportFailure>
decodeSkillSchedulerGetInFlightSkillExecutionError(
    const ::rosa::behavior::system::grpc::SkillSchedulerGetInFlightSkillExecutionError& wire);
::rosa::behavior::system::grpc::SkillSchedulerGetInFlightSkillExecutionError
encodeSkillSchedulerGetInFlightSkillExecutionError(const ::rosa::Failure<::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct SkillSchedulerGetInFlightSkillExecutionRequestArguments {
    ::rosa::behavior::SkillExecutionId executionId;
};

::rosa::behavior::system::grpc::SkillSchedulerGetInFlightSkillExecutionRequest
encodeSkillSchedulerGetInFlightSkillExecutionRequest(
    const SkillSchedulerGetInFlightSkillExecutionRequestArguments& domain);
::tl::expected<SkillSchedulerGetInFlightSkillExecutionRequestArguments, TransportFailure>
decodeSkillSchedulerGetInFlightSkillExecutionRequest(
    const ::rosa::behavior::system::grpc::SkillSchedulerGetInFlightSkillExecutionRequest& wire);

::tl::expected<
    ::tl::expected<::tl::optional<::rosa::behavior::SkillExecution>, ::rosa::Failure<::rosa::TransportError>>,
    TransportFailure>
decodeSkillSchedulerGetInFlightSkillExecutionResponse(
    const ::rosa::behavior::system::grpc::SkillSchedulerGetInFlightSkillExecutionResponse& wire);
::rosa::behavior::system::grpc::SkillSchedulerGetInFlightSkillExecutionResponse
encodeSkillSchedulerGetInFlightSkillExecutionResponse(
    const ::tl::expected<::tl::optional<::rosa::behavior::SkillExecution>, ::rosa::Failure<::rosa::TransportError>>&
        domain);

::tl::expected<::rosa::Failure<::rosa::TransportError>, TransportFailure>
decodeSkillSchedulerListInFlightSkillExecutionsError(
    const ::rosa::behavior::system::grpc::SkillSchedulerListInFlightSkillExecutionsError& wire);
::rosa::behavior::system::grpc::SkillSchedulerListInFlightSkillExecutionsError
encodeSkillSchedulerListInFlightSkillExecutionsError(const ::rosa::Failure<::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct SkillSchedulerListInFlightSkillExecutionsRequestArguments {};

::rosa::behavior::system::grpc::SkillSchedulerListInFlightSkillExecutionsRequest
encodeSkillSchedulerListInFlightSkillExecutionsRequest(
    const SkillSchedulerListInFlightSkillExecutionsRequestArguments&);
::tl::expected<SkillSchedulerListInFlightSkillExecutionsRequestArguments, TransportFailure>
decodeSkillSchedulerListInFlightSkillExecutionsRequest(
    const ::rosa::behavior::system::grpc::SkillSchedulerListInFlightSkillExecutionsRequest&);

::tl::expected<::tl::expected<::std::vector<::rosa::behavior::SkillExecution>, ::rosa::Failure<::rosa::TransportError>>,
               TransportFailure>
decodeSkillSchedulerListInFlightSkillExecutionsResponse(
    const ::rosa::behavior::system::grpc::SkillSchedulerListInFlightSkillExecutionsResponse& wire);
::rosa::behavior::system::grpc::SkillSchedulerListInFlightSkillExecutionsResponse
encodeSkillSchedulerListInFlightSkillExecutionsResponse(
    const ::tl::expected<::std::vector<::rosa::behavior::SkillExecution>, ::rosa::Failure<::rosa::TransportError>>&
        domain);

::tl::expected<::rosa::Issue<::rosa::behavior::system::SkillObservationError, ::rosa::TransportError>, TransportFailure>
decodeSkillSchedulerObserveSkillStatusIssue(
    const ::rosa::behavior::system::grpc::SkillSchedulerObserveSkillStatusIssue& wire);
::rosa::behavior::system::grpc::SkillSchedulerObserveSkillStatusIssue encodeSkillSchedulerObserveSkillStatusIssue(
    const ::rosa::Issue<::rosa::behavior::system::SkillObservationError, ::rosa::TransportError>& domain);

::tl::expected<
    ::rosa::StateSnapshot<::rosa::behavior::SkillStatus,
                          ::rosa::Issue<::rosa::behavior::system::SkillObservationError, ::rosa::TransportError>>,
    TransportFailure>
decodeSkillSchedulerObserveSkillStatusNotification(
    const ::rosa::behavior::system::grpc::SkillSchedulerObserveSkillStatusNotification& wire);
::rosa::behavior::system::grpc::SkillSchedulerObserveSkillStatusNotification
encodeSkillSchedulerObserveSkillStatusNotificationCurrent(const ::rosa::behavior::SkillStatus& domain);
::rosa::behavior::system::grpc::SkillSchedulerObserveSkillStatusNotification
encodeSkillSchedulerObserveSkillStatusNotificationStale(
    const ::rosa::behavior::SkillStatus& last,
    const ::rosa::Issue<::rosa::behavior::system::SkillObservationError, ::rosa::TransportError>& issue);
::rosa::behavior::system::grpc::SkillSchedulerObserveSkillStatusNotification
encodeSkillSchedulerObserveSkillStatusNotificationUnavailable(
    const ::rosa::Issue<::rosa::behavior::system::SkillObservationError, ::rosa::TransportError>& issue);

/// The Domain parameters of one RPC request.
struct SkillSchedulerObserveSkillStatusRequestArguments {
    ::rosa::behavior::SkillExecutionId executionId;
};

::rosa::behavior::system::grpc::SkillSchedulerObserveSkillStatusRequest encodeSkillSchedulerObserveSkillStatusRequest(
    const SkillSchedulerObserveSkillStatusRequestArguments& domain);
::tl::expected<SkillSchedulerObserveSkillStatusRequestArguments, TransportFailure>
decodeSkillSchedulerObserveSkillStatusRequest(
    const ::rosa::behavior::system::grpc::SkillSchedulerObserveSkillStatusRequest& wire);

::tl::expected<::rosa::Failure<::rosa::behavior::system::SkillSchedulingError, ::rosa::TransportError>,
               TransportFailure>
decodeSkillSchedulerPauseSkillError(const ::rosa::behavior::system::grpc::SkillSchedulerPauseSkillError& wire);
::rosa::behavior::system::grpc::SkillSchedulerPauseSkillError encodeSkillSchedulerPauseSkillError(
    const ::rosa::Failure<::rosa::behavior::system::SkillSchedulingError, ::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct SkillSchedulerPauseSkillRequestArguments {
    ::rosa::behavior::SkillExecutionId executionId;
};

::rosa::behavior::system::grpc::SkillSchedulerPauseSkillRequest encodeSkillSchedulerPauseSkillRequest(
    const SkillSchedulerPauseSkillRequestArguments& domain);
::tl::expected<SkillSchedulerPauseSkillRequestArguments, TransportFailure> decodeSkillSchedulerPauseSkillRequest(
    const ::rosa::behavior::system::grpc::SkillSchedulerPauseSkillRequest& wire);

::tl::expected<
    ::tl::expected<void, ::rosa::Failure<::rosa::behavior::system::SkillSchedulingError, ::rosa::TransportError>>,
    TransportFailure>
decodeSkillSchedulerPauseSkillResponse(const ::rosa::behavior::system::grpc::SkillSchedulerPauseSkillResponse& wire);
::rosa::behavior::system::grpc::SkillSchedulerPauseSkillResponse encodeSkillSchedulerPauseSkillResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::behavior::system::SkillSchedulingError, ::rosa::TransportError>>&
        domain);

::tl::expected<::rosa::Failure<::rosa::behavior::system::SkillObservationError, ::rosa::TransportError>,
               TransportFailure>
decodeSkillSchedulerQueryResumeInterventionRequiredError(
    const ::rosa::behavior::system::grpc::SkillSchedulerQueryResumeInterventionRequiredError& wire);
::rosa::behavior::system::grpc::SkillSchedulerQueryResumeInterventionRequiredError
encodeSkillSchedulerQueryResumeInterventionRequiredError(
    const ::rosa::Failure<::rosa::behavior::system::SkillObservationError, ::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct SkillSchedulerQueryResumeInterventionRequiredRequestArguments {
    ::rosa::behavior::SkillExecutionId executionId;
};

::rosa::behavior::system::grpc::SkillSchedulerQueryResumeInterventionRequiredRequest
encodeSkillSchedulerQueryResumeInterventionRequiredRequest(
    const SkillSchedulerQueryResumeInterventionRequiredRequestArguments& domain);
::tl::expected<SkillSchedulerQueryResumeInterventionRequiredRequestArguments, TransportFailure>
decodeSkillSchedulerQueryResumeInterventionRequiredRequest(
    const ::rosa::behavior::system::grpc::SkillSchedulerQueryResumeInterventionRequiredRequest& wire);

::tl::expected<
    ::tl::expected<bool, ::rosa::Failure<::rosa::behavior::system::SkillObservationError, ::rosa::TransportError>>,
    TransportFailure>
decodeSkillSchedulerQueryResumeInterventionRequiredResponse(
    const ::rosa::behavior::system::grpc::SkillSchedulerQueryResumeInterventionRequiredResponse& wire);
::rosa::behavior::system::grpc::SkillSchedulerQueryResumeInterventionRequiredResponse
encodeSkillSchedulerQueryResumeInterventionRequiredResponse(
    const ::tl::expected<
        bool, ::rosa::Failure<::rosa::behavior::system::SkillObservationError, ::rosa::TransportError>>& domain);

::tl::expected<::rosa::Failure<::rosa::behavior::system::RestoreSkillError, ::rosa::TransportError>, TransportFailure>
decodeSkillSchedulerRestoreSkillError(const ::rosa::behavior::system::grpc::SkillSchedulerRestoreSkillError& wire);
::rosa::behavior::system::grpc::SkillSchedulerRestoreSkillError encodeSkillSchedulerRestoreSkillError(
    const ::rosa::Failure<::rosa::behavior::system::RestoreSkillError, ::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct SkillSchedulerRestoreSkillRequestArguments {
    ::rosa::behavior::SkillRef skillRef;
    ::tl::optional<::rosa::behavior::JsonDocument> instruction;
    ::rosa::behavior::JsonDocument checkpoint;
};

::rosa::behavior::system::grpc::SkillSchedulerRestoreSkillRequest encodeSkillSchedulerRestoreSkillRequest(
    const SkillSchedulerRestoreSkillRequestArguments& domain);
::tl::expected<SkillSchedulerRestoreSkillRequestArguments, TransportFailure> decodeSkillSchedulerRestoreSkillRequest(
    const ::rosa::behavior::system::grpc::SkillSchedulerRestoreSkillRequest& wire);

::tl::expected<::tl::expected<::rosa::behavior::SkillExecution,
                              ::rosa::Failure<::rosa::behavior::system::RestoreSkillError, ::rosa::TransportError>>,
               TransportFailure>
decodeSkillSchedulerRestoreSkillResponse(
    const ::rosa::behavior::system::grpc::SkillSchedulerRestoreSkillResponse& wire);
::rosa::behavior::system::grpc::SkillSchedulerRestoreSkillResponse encodeSkillSchedulerRestoreSkillResponse(
    const ::tl::expected<::rosa::behavior::SkillExecution,
                         ::rosa::Failure<::rosa::behavior::system::RestoreSkillError, ::rosa::TransportError>>& domain);

::tl::expected<::rosa::Failure<::rosa::behavior::system::SkillSchedulingError, ::rosa::TransportError>,
               TransportFailure>
decodeSkillSchedulerResumeSkillError(const ::rosa::behavior::system::grpc::SkillSchedulerResumeSkillError& wire);
::rosa::behavior::system::grpc::SkillSchedulerResumeSkillError encodeSkillSchedulerResumeSkillError(
    const ::rosa::Failure<::rosa::behavior::system::SkillSchedulingError, ::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct SkillSchedulerResumeSkillRequestArguments {
    ::rosa::behavior::SkillExecutionId executionId;
};

::rosa::behavior::system::grpc::SkillSchedulerResumeSkillRequest encodeSkillSchedulerResumeSkillRequest(
    const SkillSchedulerResumeSkillRequestArguments& domain);
::tl::expected<SkillSchedulerResumeSkillRequestArguments, TransportFailure> decodeSkillSchedulerResumeSkillRequest(
    const ::rosa::behavior::system::grpc::SkillSchedulerResumeSkillRequest& wire);

::tl::expected<
    ::tl::expected<void, ::rosa::Failure<::rosa::behavior::system::SkillSchedulingError, ::rosa::TransportError>>,
    TransportFailure>
decodeSkillSchedulerResumeSkillResponse(const ::rosa::behavior::system::grpc::SkillSchedulerResumeSkillResponse& wire);
::rosa::behavior::system::grpc::SkillSchedulerResumeSkillResponse encodeSkillSchedulerResumeSkillResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::behavior::system::SkillSchedulingError, ::rosa::TransportError>>&
        domain);

::tl::expected<::rosa::Failure<::rosa::behavior::system::StartSkillError, ::rosa::TransportError>, TransportFailure>
decodeSkillSchedulerStartSkillError(const ::rosa::behavior::system::grpc::SkillSchedulerStartSkillError& wire);
::rosa::behavior::system::grpc::SkillSchedulerStartSkillError encodeSkillSchedulerStartSkillError(
    const ::rosa::Failure<::rosa::behavior::system::StartSkillError, ::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct SkillSchedulerStartSkillRequestArguments {
    ::rosa::behavior::SkillRef skillRef;
    ::tl::optional<::rosa::behavior::JsonDocument> instruction;
};

::rosa::behavior::system::grpc::SkillSchedulerStartSkillRequest encodeSkillSchedulerStartSkillRequest(
    const SkillSchedulerStartSkillRequestArguments& domain);
::tl::expected<SkillSchedulerStartSkillRequestArguments, TransportFailure> decodeSkillSchedulerStartSkillRequest(
    const ::rosa::behavior::system::grpc::SkillSchedulerStartSkillRequest& wire);

::tl::expected<::tl::expected<::rosa::behavior::SkillExecution,
                              ::rosa::Failure<::rosa::behavior::system::StartSkillError, ::rosa::TransportError>>,
               TransportFailure>
decodeSkillSchedulerStartSkillResponse(const ::rosa::behavior::system::grpc::SkillSchedulerStartSkillResponse& wire);
::rosa::behavior::system::grpc::SkillSchedulerStartSkillResponse encodeSkillSchedulerStartSkillResponse(
    const ::tl::expected<::rosa::behavior::SkillExecution,
                         ::rosa::Failure<::rosa::behavior::system::StartSkillError, ::rosa::TransportError>>& domain);

::tl::expected<::rosa::Failure<::rosa::behavior::system::SkillSchedulingError, ::rosa::TransportError>,
               TransportFailure>
decodeSkillSchedulerStopSkillError(const ::rosa::behavior::system::grpc::SkillSchedulerStopSkillError& wire);
::rosa::behavior::system::grpc::SkillSchedulerStopSkillError encodeSkillSchedulerStopSkillError(
    const ::rosa::Failure<::rosa::behavior::system::SkillSchedulingError, ::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct SkillSchedulerStopSkillRequestArguments {
    ::rosa::behavior::SkillExecutionId executionId;
};

::rosa::behavior::system::grpc::SkillSchedulerStopSkillRequest encodeSkillSchedulerStopSkillRequest(
    const SkillSchedulerStopSkillRequestArguments& domain);
::tl::expected<SkillSchedulerStopSkillRequestArguments, TransportFailure> decodeSkillSchedulerStopSkillRequest(
    const ::rosa::behavior::system::grpc::SkillSchedulerStopSkillRequest& wire);

::tl::expected<
    ::tl::expected<void, ::rosa::Failure<::rosa::behavior::system::SkillSchedulingError, ::rosa::TransportError>>,
    TransportFailure>
decodeSkillSchedulerStopSkillResponse(const ::rosa::behavior::system::grpc::SkillSchedulerStopSkillResponse& wire);
::rosa::behavior::system::grpc::SkillSchedulerStopSkillResponse encodeSkillSchedulerStopSkillResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::behavior::system::SkillSchedulingError, ::rosa::TransportError>>&
        domain);

inline TransportFailure decodeAt(const TransportFailure& failure, const ::std::string& path) {
    return failure.visit(
        [&](const auto& reason) { return TransportFailure(reason, failure.code(), path + ": " + failure.message()); });
}

// Maps one wire enum onto its Domain enum.
//
// A transport numeric value is *not* a ts2x ordinal, so the mapping
// names each member; the guard only decides whether the wire enum
// declares the value at all.
template <typename WireEnum, typename IsKnown, typename Convert>
auto decodeEnumChecked(WireEnum value, IsKnown is_known, Convert convert)
    -> ::tl::expected<decltype(convert(value)), TransportFailure> {
    if (!is_known(value)) {
        return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "unknown enum value"));
    }
    return convert(value);
}

// Collects one decoded map entry per wire entry.
//
// A repeated wire entry encodes a Domain map, which cannot hold one key
// twice, so a repeated key is a malformed frame rather than a
// last-writer-wins overwrite.
template <typename Key, typename Value, typename Range, typename DecodeKey, typename DecodeValue>
::tl::expected<::std::unordered_map<Key, Value>, TransportFailure> decodeMapChecked(const Range& entries,
                                                                                    DecodeKey decodeKey,
                                                                                    DecodeValue decodeValue) {
    ::std::unordered_map<Key, Value> decoded;
    size_t index = 0;
    for (const auto& entry : entries) {
        index = decoded.size();
        auto key = decodeKey(entry.key());
        if (!key)
            return ::tl::unexpected(decodeAt(key.error(), "[" + ::std::to_string(index) + "].key"));
        auto value = decodeValue(entry.value());
        if (!value)
            return ::tl::unexpected(decodeAt(value.error(), "[" + ::std::to_string(index) + "].value"));
        if (!decoded.emplace(::std::move(*key), ::std::move(*value)).second) {
            return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "duplicate map key"));
        }
    }
    return decoded;
}

// Collects one decoded set element per wire element.
//
// A repeated wire field encodes a Domain set, so a repeated element
// is rejected rather than silently discarded.
template <typename Value, typename Range, typename Decode>
::tl::expected<::std::unordered_set<Value>, TransportFailure> decodeSetChecked(const Range& values, Decode decode) {
    ::std::unordered_set<Value> decoded;
    for (const auto& encoded : values) {
        auto value = decode(encoded);
        if (!value) {
            return ::tl::unexpected(value.error());
        }
        if (!decoded.insert(::std::move(*value)).second) {
            return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "duplicate set value"));
        }
    }
    return decoded;
}

// Re-raises a transport-level decode failure on a method's own channel.
//
// The guard reports the fixed transport category while a method declares
// the error enums it can carry, so the category is carried across rather
// than cast onto a Domain ordinal.
template <typename Failure>
Failure as_failure(const TransportFailure& failure) {
    return failure.visit([&](const auto& reason) { return Failure(reason, failure.code(), failure.message()); });
}

// Maps one transport status onto its stable Domain category.
//
// The switch is deliberate: a transport numeric status is *not* a ts2x
// ordinal, so the categories are named one by one instead of being
// derived from the number.  The raw status and message ride along in
// `code` and `message` so nothing the transport said is lost.
inline TransportFailure map_transport_status(int raw_status, ::std::string raw_message) {
    ::rosa::TransportError reason = ::rosa::TransportError::kUnknown;
    switch (raw_status) {
    case 1:
        reason = ::rosa::TransportError::kCancelled;
        break;
    case 2:
        reason = ::rosa::TransportError::kUnknown;
        break;
    case 3:
        reason = ::rosa::TransportError::kInvalidArgument;
        break;
    case 4:
        reason = ::rosa::TransportError::kDeadlineExceeded;
        break;
    case 5:
        reason = ::rosa::TransportError::kNotFound;
        break;
    case 6:
        reason = ::rosa::TransportError::kAlreadyExists;
        break;
    case 7:
        reason = ::rosa::TransportError::kPermissionDenied;
        break;
    case 8:
        reason = ::rosa::TransportError::kResourceExhausted;
        break;
    case 9:
        reason = ::rosa::TransportError::kFailedPrecondition;
        break;
    case 10:
        reason = ::rosa::TransportError::kAborted;
        break;
    case 11:
        reason = ::rosa::TransportError::kOutOfRange;
        break;
    case 12:
        reason = ::rosa::TransportError::kUnimplemented;
        break;
    case 13:
        reason = ::rosa::TransportError::kInternal;
        break;
    case 14:
        reason = ::rosa::TransportError::kUnavailable;
        break;
    case 16:
        reason = ::rosa::TransportError::kUnauthenticated;
        break;
    default:
        reason = ::rosa::TransportError::kUnknown;
        break;
    }
    return TransportFailure(reason, raw_status, ::std::move(raw_message));
}

// A wire `bytes` is a byte string and a Domain `Bytes` is a vector, so
// the two directions are named rather than reinterpreted.
inline ::std::vector<uint8_t> codec_bytes_from_wire(const ::std::string& wire) {
    return ::std::vector<uint8_t>(wire.begin(), wire.end());
}
inline ::std::string codec_bytes_to_wire(const ::std::vector<uint8_t>& domain) {
    return ::std::string(domain.begin(), domain.end());
}

// Maps `::rosa::behavior::system::RestoreSkillError` onto its wire form, member by member.
::rosa::behavior::system::grpc::RestoreSkillError encodeRestoreSkillError(
    ::rosa::behavior::system::RestoreSkillError domain);
::tl::expected<::rosa::behavior::system::RestoreSkillError, TransportFailure> decodeRestoreSkillError(
    ::rosa::behavior::system::grpc::RestoreSkillError wire);

// Maps `::rosa::behavior::system::SkillObservationError` onto its wire form, member by member.
::rosa::behavior::system::grpc::SkillObservationError encodeSkillObservationError(
    ::rosa::behavior::system::SkillObservationError domain);
::tl::expected<::rosa::behavior::system::SkillObservationError, TransportFailure> decodeSkillObservationError(
    ::rosa::behavior::system::grpc::SkillObservationError wire);

// Maps `::rosa::behavior::system::SkillSchedulingError` onto its wire form, member by member.
::rosa::behavior::system::grpc::SkillSchedulingError encodeSkillSchedulingError(
    ::rosa::behavior::system::SkillSchedulingError domain);
::tl::expected<::rosa::behavior::system::SkillSchedulingError, TransportFailure> decodeSkillSchedulingError(
    ::rosa::behavior::system::grpc::SkillSchedulingError wire);

// Maps `::rosa::behavior::system::StartSkillError` onto its wire form, member by member.
::rosa::behavior::system::grpc::StartSkillError encodeStartSkillError(::rosa::behavior::system::StartSkillError domain);
::tl::expected<::rosa::behavior::system::StartSkillError, TransportFailure> decodeStartSkillError(
    ::rosa::behavior::system::grpc::StartSkillError wire);

// Maps `::rosa::TransportError` onto its wire form, member by member.
::rosa::behavior::system::grpc::TransportError encodeTransportError(::rosa::TransportError domain);
::tl::expected<::rosa::TransportError, TransportFailure> decodeTransportError(
    ::rosa::behavior::system::grpc::TransportError wire);

} // namespace detail
} // namespace rosa::behavior::system
