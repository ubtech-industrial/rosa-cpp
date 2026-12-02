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

#include "rosa/service/Discovery.h"
#include "rosa/service/Registration.h"
#include "rosa/service/ServiceTypes.h"
#include "rosa/service/detail/RegistrationService.h"
#include "rosa/service/grpc/service.pb.h"
namespace rosa::service {
namespace detail {

// The error a frame the Domain cannot represent reports.  It is a
// transport fault rather than a caller-visible reason.
using TransportFailure = ::rosa::Failure<::rosa::TransportError>;

::tl::expected<::rosa::service::Endpoint, TransportFailure> decodeEndpoint(const ::rosa::service::grpc::Endpoint& wire);
::rosa::service::grpc::Endpoint encodeEndpoint(const ::rosa::service::Endpoint& domain);

::tl::expected<::rosa::service::GrpcLocator, TransportFailure> decodeGrpcLocator(
    const ::rosa::service::grpc::GrpcLocator& wire);
::rosa::service::grpc::GrpcLocator encodeGrpcLocator(const ::rosa::service::GrpcLocator& domain);

::tl::expected<::rosa::service::Iceoryx2Locator, TransportFailure> decodeIceoryx2Locator(
    const ::rosa::service::grpc::Iceoryx2Locator& wire);
::rosa::service::grpc::Iceoryx2Locator encodeIceoryx2Locator(const ::rosa::service::Iceoryx2Locator& domain);

::tl::expected<::rosa::Failure<::rosa::TransportError>, TransportFailure> decodeRegistrationServiceCloseSessionError(
    const ::rosa::service::grpc::RegistrationServiceCloseSessionError& wire);
::rosa::service::grpc::RegistrationServiceCloseSessionError encodeRegistrationServiceCloseSessionError(
    const ::rosa::Failure<::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct RegistrationServiceCloseSessionRequestArguments {
    ::std::string sessionId;
};

::rosa::service::grpc::RegistrationServiceCloseSessionRequest encodeRegistrationServiceCloseSessionRequest(
    const RegistrationServiceCloseSessionRequestArguments& domain);
::tl::expected<RegistrationServiceCloseSessionRequestArguments, TransportFailure>
decodeRegistrationServiceCloseSessionRequest(const ::rosa::service::grpc::RegistrationServiceCloseSessionRequest& wire);

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>, TransportFailure>
decodeRegistrationServiceCloseSessionResponse(
    const ::rosa::service::grpc::RegistrationServiceCloseSessionResponse& wire);
::rosa::service::grpc::RegistrationServiceCloseSessionResponse encodeRegistrationServiceCloseSessionResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>& domain);

::tl::expected<::rosa::Failure<::rosa::TransportError>, TransportFailure> decodeRegistrationServiceKeepAliveError(
    const ::rosa::service::grpc::RegistrationServiceKeepAliveError& wire);
::rosa::service::grpc::RegistrationServiceKeepAliveError encodeRegistrationServiceKeepAliveError(
    const ::rosa::Failure<::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct RegistrationServiceKeepAliveRequestArguments {
    ::std::string sessionId;
};

::rosa::service::grpc::RegistrationServiceKeepAliveRequest encodeRegistrationServiceKeepAliveRequest(
    const RegistrationServiceKeepAliveRequestArguments& domain);
::tl::expected<RegistrationServiceKeepAliveRequestArguments, TransportFailure>
decodeRegistrationServiceKeepAliveRequest(const ::rosa::service::grpc::RegistrationServiceKeepAliveRequest& wire);

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>, TransportFailure>
decodeRegistrationServiceKeepAliveResponse(const ::rosa::service::grpc::RegistrationServiceKeepAliveResponse& wire);
::rosa::service::grpc::RegistrationServiceKeepAliveResponse encodeRegistrationServiceKeepAliveResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>& domain);

::tl::expected<::rosa::Failure<::rosa::TransportError>, TransportFailure> decodeRegistrationServiceOpenSessionError(
    const ::rosa::service::grpc::RegistrationServiceOpenSessionError& wire);
::rosa::service::grpc::RegistrationServiceOpenSessionError encodeRegistrationServiceOpenSessionError(
    const ::rosa::Failure<::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct RegistrationServiceOpenSessionRequestArguments {};

::rosa::service::grpc::RegistrationServiceOpenSessionRequest encodeRegistrationServiceOpenSessionRequest(
    const RegistrationServiceOpenSessionRequestArguments&);
::tl::expected<RegistrationServiceOpenSessionRequestArguments, TransportFailure>
decodeRegistrationServiceOpenSessionRequest(const ::rosa::service::grpc::RegistrationServiceOpenSessionRequest&);

::tl::expected<::tl::expected<::rosa::service::detail::SessionInfo, ::rosa::Failure<::rosa::TransportError>>,
               TransportFailure>
decodeRegistrationServiceOpenSessionResponse(const ::rosa::service::grpc::RegistrationServiceOpenSessionResponse& wire);
::rosa::service::grpc::RegistrationServiceOpenSessionResponse encodeRegistrationServiceOpenSessionResponse(
    const ::tl::expected<::rosa::service::detail::SessionInfo, ::rosa::Failure<::rosa::TransportError>>& domain);

::tl::expected<::rosa::Failure<::rosa::service::RegisterServiceError, ::rosa::TransportError>, TransportFailure>
decodeRegistrationServiceRegisterServiceError(
    const ::rosa::service::grpc::RegistrationServiceRegisterServiceError& wire);
::rosa::service::grpc::RegistrationServiceRegisterServiceError encodeRegistrationServiceRegisterServiceError(
    const ::rosa::Failure<::rosa::service::RegisterServiceError, ::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct RegistrationServiceRegisterServiceRequestArguments {
    ::std::string sessionId;
    ::rosa::service::ServiceKey key;
    ::rosa::service::ServiceDescriptor serviceDescriptor;
};

::rosa::service::grpc::RegistrationServiceRegisterServiceRequest encodeRegistrationServiceRegisterServiceRequest(
    const RegistrationServiceRegisterServiceRequestArguments& domain);
::tl::expected<RegistrationServiceRegisterServiceRequestArguments, TransportFailure>
decodeRegistrationServiceRegisterServiceRequest(
    const ::rosa::service::grpc::RegistrationServiceRegisterServiceRequest& wire);

::tl::expected<
    ::tl::expected<::std::string, ::rosa::Failure<::rosa::service::RegisterServiceError, ::rosa::TransportError>>,
    TransportFailure>
decodeRegistrationServiceRegisterServiceResponse(
    const ::rosa::service::grpc::RegistrationServiceRegisterServiceResponse& wire);
::rosa::service::grpc::RegistrationServiceRegisterServiceResponse encodeRegistrationServiceRegisterServiceResponse(
    const ::tl::expected<::std::string, ::rosa::Failure<::rosa::service::RegisterServiceError, ::rosa::TransportError>>&
        domain);

::tl::expected<::rosa::Failure<::rosa::service::ServiceStateReportingError, ::rosa::TransportError>, TransportFailure>
decodeRegistrationServiceReportServiceStateError(
    const ::rosa::service::grpc::RegistrationServiceReportServiceStateError& wire);
::rosa::service::grpc::RegistrationServiceReportServiceStateError encodeRegistrationServiceReportServiceStateError(
    const ::rosa::Failure<::rosa::service::ServiceStateReportingError, ::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct RegistrationServiceReportServiceStateRequestArguments {
    ::std::string sessionId;
    ::rosa::service::ServiceKey key;
    ::rosa::service::ServiceState state;
};

::rosa::service::grpc::RegistrationServiceReportServiceStateRequest encodeRegistrationServiceReportServiceStateRequest(
    const RegistrationServiceReportServiceStateRequestArguments& domain);
::tl::expected<RegistrationServiceReportServiceStateRequestArguments, TransportFailure>
decodeRegistrationServiceReportServiceStateRequest(
    const ::rosa::service::grpc::RegistrationServiceReportServiceStateRequest& wire);

::tl::expected<
    ::tl::expected<void, ::rosa::Failure<::rosa::service::ServiceStateReportingError, ::rosa::TransportError>>,
    TransportFailure>
decodeRegistrationServiceReportServiceStateResponse(
    const ::rosa::service::grpc::RegistrationServiceReportServiceStateResponse& wire);
::rosa::service::grpc::RegistrationServiceReportServiceStateResponse
encodeRegistrationServiceReportServiceStateResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::service::ServiceStateReportingError, ::rosa::TransportError>>&
        domain);

::tl::expected<::rosa::Failure<::rosa::TransportError>, TransportFailure>
decodeRegistrationServiceUnregisterServiceError(
    const ::rosa::service::grpc::RegistrationServiceUnregisterServiceError& wire);
::rosa::service::grpc::RegistrationServiceUnregisterServiceError encodeRegistrationServiceUnregisterServiceError(
    const ::rosa::Failure<::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct RegistrationServiceUnregisterServiceRequestArguments {
    ::std::string sessionId;
    ::rosa::service::ServiceKey key;
};

::rosa::service::grpc::RegistrationServiceUnregisterServiceRequest encodeRegistrationServiceUnregisterServiceRequest(
    const RegistrationServiceUnregisterServiceRequestArguments& domain);
::tl::expected<RegistrationServiceUnregisterServiceRequestArguments, TransportFailure>
decodeRegistrationServiceUnregisterServiceRequest(
    const ::rosa::service::grpc::RegistrationServiceUnregisterServiceRequest& wire);

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>, TransportFailure>
decodeRegistrationServiceUnregisterServiceResponse(
    const ::rosa::service::grpc::RegistrationServiceUnregisterServiceResponse& wire);
::rosa::service::grpc::RegistrationServiceUnregisterServiceResponse encodeRegistrationServiceUnregisterServiceResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>& domain);

::tl::expected<::rosa::service::ServiceDescriptor, TransportFailure> decodeServiceDescriptor(
    const ::rosa::service::grpc::ServiceDescriptor& wire);
::rosa::service::grpc::ServiceDescriptor encodeServiceDescriptor(const ::rosa::service::ServiceDescriptor& domain);

::tl::expected<::rosa::service::ServiceKey, TransportFailure> decodeServiceKey(
    const ::rosa::service::grpc::ServiceKey& wire);
::rosa::service::grpc::ServiceKey encodeServiceKey(const ::rosa::service::ServiceKey& domain);

::tl::expected<::rosa::Failure<::rosa::service::ResolveError, ::rosa::TransportError>, TransportFailure>
decodeServiceResolverResolveServicesError(const ::rosa::service::grpc::ServiceResolverResolveServicesError& wire);
::rosa::service::grpc::ServiceResolverResolveServicesError encodeServiceResolverResolveServicesError(
    const ::rosa::Failure<::rosa::service::ResolveError, ::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct ServiceResolverResolveServicesRequestArguments {
    ::rosa::service::ServiceKey key;
};

::rosa::service::grpc::ServiceResolverResolveServicesRequest encodeServiceResolverResolveServicesRequest(
    const ServiceResolverResolveServicesRequestArguments& domain);
::tl::expected<ServiceResolverResolveServicesRequestArguments, TransportFailure>
decodeServiceResolverResolveServicesRequest(const ::rosa::service::grpc::ServiceResolverResolveServicesRequest& wire);

::tl::expected<::tl::expected<::std::vector<::rosa::service::ServiceDescriptor>,
                              ::rosa::Failure<::rosa::service::ResolveError, ::rosa::TransportError>>,
               TransportFailure>
decodeServiceResolverResolveServicesResponse(const ::rosa::service::grpc::ServiceResolverResolveServicesResponse& wire);
::rosa::service::grpc::ServiceResolverResolveServicesResponse encodeServiceResolverResolveServicesResponse(
    const ::tl::expected<::std::vector<::rosa::service::ServiceDescriptor>,
                         ::rosa::Failure<::rosa::service::ResolveError, ::rosa::TransportError>>& domain);

::tl::expected<::rosa::service::detail::SessionInfo, TransportFailure> decodeSessionInfo(
    const ::rosa::service::grpc::SessionInfo& wire);
::rosa::service::grpc::SessionInfo encodeSessionInfo(const ::rosa::service::detail::SessionInfo& domain);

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

// Maps `::rosa::service::EndpointKind` onto its wire form, member by member.
::rosa::service::grpc::EndpointKind encodeEndpointKind(::rosa::service::EndpointKind domain);
::tl::expected<::rosa::service::EndpointKind, TransportFailure> decodeEndpointKind(
    ::rosa::service::grpc::EndpointKind wire);

// Maps `::rosa::service::EndpointScope` onto its wire form, member by member.
::rosa::service::grpc::EndpointScope encodeEndpointScope(::rosa::service::EndpointScope domain);
::tl::expected<::rosa::service::EndpointScope, TransportFailure> decodeEndpointScope(
    ::rosa::service::grpc::EndpointScope wire);

// Maps `::rosa::service::RegisterServiceError` onto its wire form, member by member.
::rosa::service::grpc::RegisterServiceError encodeRegisterServiceError(::rosa::service::RegisterServiceError domain);
::tl::expected<::rosa::service::RegisterServiceError, TransportFailure> decodeRegisterServiceError(
    ::rosa::service::grpc::RegisterServiceError wire);

// Maps `::rosa::service::ResolveError` onto its wire form, member by member.
::rosa::service::grpc::ResolveError encodeResolveError(::rosa::service::ResolveError domain);
::tl::expected<::rosa::service::ResolveError, TransportFailure> decodeResolveError(
    ::rosa::service::grpc::ResolveError wire);

// Maps `::rosa::service::ServiceState` onto its wire form, member by member.
::rosa::service::grpc::ServiceState encodeServiceState(::rosa::service::ServiceState domain);
::tl::expected<::rosa::service::ServiceState, TransportFailure> decodeServiceState(
    ::rosa::service::grpc::ServiceState wire);

// Maps `::rosa::service::ServiceStateReportingError` onto its wire form, member by member.
::rosa::service::grpc::ServiceStateReportingError encodeServiceStateReportingError(
    ::rosa::service::ServiceStateReportingError domain);
::tl::expected<::rosa::service::ServiceStateReportingError, TransportFailure> decodeServiceStateReportingError(
    ::rosa::service::grpc::ServiceStateReportingError wire);

// Maps `::rosa::TransportError` onto its wire form, member by member.
::rosa::service::grpc::TransportError encodeTransportError(::rosa::TransportError domain);
::tl::expected<::rosa::TransportError, TransportFailure> decodeTransportError(
    ::rosa::service::grpc::TransportError wire);

} // namespace detail
} // namespace rosa::service
