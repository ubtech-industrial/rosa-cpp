// ts2x-generated: DO NOT EDIT.
#include "rosa/service/detail/ServiceCodec.h"

namespace rosa::service {
namespace detail {

::tl::expected<::rosa::service::Endpoint, TransportFailure> decodeEndpoint(
    const ::rosa::service::grpc::Endpoint& wire) {
    ::rosa::service::Endpoint decoded;
    if (wire.has_grpc()) {
        auto grpc_value = decodeGrpcLocator(wire.grpc());
        if (!grpc_value) {
            return ::tl::unexpected(decodeAt(grpc_value.error(), "grpc"));
        }
        decoded.grpc = ::std::move(*grpc_value);
    }
    if (wire.has_iceoryx2()) {
        auto iceoryx2_value = decodeIceoryx2Locator(wire.iceoryx2());
        if (!iceoryx2_value) {
            return ::tl::unexpected(decodeAt(iceoryx2_value.error(), "iceoryx2"));
        }
        decoded.iceoryx2 = ::std::move(*iceoryx2_value);
    }
    decoded.id = wire.id();
    auto kind_value = decodeEndpointKind(static_cast<::rosa::service::grpc::EndpointKind>(wire.kind()));
    if (!kind_value) {
        return ::tl::unexpected(decodeAt(kind_value.error(), "kind"));
    }
    decoded.kind = ::std::move(*kind_value);
    auto scope_value = decodeEndpointScope(static_cast<::rosa::service::grpc::EndpointScope>(wire.scope()));
    if (!scope_value) {
        return ::tl::unexpected(decodeAt(scope_value.error(), "scope"));
    }
    decoded.scope = ::std::move(*scope_value);
    return decoded;
}

::rosa::service::grpc::Endpoint encodeEndpoint(const ::rosa::service::Endpoint& domain) {
    ::rosa::service::grpc::Endpoint wire;
    if (domain.grpc) {
        *wire.mutable_grpc() = encodeGrpcLocator(*domain.grpc);
    }
    if (domain.iceoryx2) {
        *wire.mutable_iceoryx2() = encodeIceoryx2Locator(*domain.iceoryx2);
    }
    wire.set_id(domain.id);
    wire.set_kind(encodeEndpointKind(domain.kind));
    wire.set_scope(encodeEndpointScope(domain.scope));
    return wire;
}

::tl::expected<::rosa::service::GrpcLocator, TransportFailure> decodeGrpcLocator(
    const ::rosa::service::grpc::GrpcLocator& wire) {
    ::rosa::service::GrpcLocator decoded;
    decoded.host = wire.host();
    decoded.port = wire.port();
    decoded.serviceFqn = wire.service_fqn();
    return decoded;
}

::rosa::service::grpc::GrpcLocator encodeGrpcLocator(const ::rosa::service::GrpcLocator& domain) {
    ::rosa::service::grpc::GrpcLocator wire;
    wire.set_host(domain.host);
    wire.set_port(domain.port);
    wire.set_service_fqn(domain.serviceFqn);
    return wire;
}

::tl::expected<::rosa::service::Iceoryx2Locator, TransportFailure> decodeIceoryx2Locator(
    const ::rosa::service::grpc::Iceoryx2Locator& wire) {
    ::rosa::service::Iceoryx2Locator decoded;
    decoded.domain = wire.domain();
    decoded.serviceName = wire.service_name();
    return decoded;
}

::rosa::service::grpc::Iceoryx2Locator encodeIceoryx2Locator(const ::rosa::service::Iceoryx2Locator& domain) {
    ::rosa::service::grpc::Iceoryx2Locator wire;
    wire.set_domain(domain.domain);
    wire.set_service_name(domain.serviceName);
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::TransportError>, TransportFailure> decodeRegistrationServiceCloseSessionError(
    const ::rosa::service::grpc::RegistrationServiceCloseSessionError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::service::grpc::RegistrationServiceCloseSessionError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::service::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::TransportError>(::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::service::grpc::RegistrationServiceCloseSessionError encodeRegistrationServiceCloseSessionError(
    const ::rosa::Failure<::rosa::TransportError>& domain) {
    ::rosa::service::grpc::RegistrationServiceCloseSessionError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<RegistrationServiceCloseSessionRequestArguments, TransportFailure>
decodeRegistrationServiceCloseSessionRequest(
    const ::rosa::service::grpc::RegistrationServiceCloseSessionRequest& wire) {
    RegistrationServiceCloseSessionRequestArguments decoded;
    decoded.sessionId = wire.session_id();
    return decoded;
}

::rosa::service::grpc::RegistrationServiceCloseSessionRequest encodeRegistrationServiceCloseSessionRequest(
    const RegistrationServiceCloseSessionRequestArguments& domain) {
    ::rosa::service::grpc::RegistrationServiceCloseSessionRequest wire;
    wire.set_session_id(domain.sessionId);
    return wire;
}

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>, TransportFailure>
decodeRegistrationServiceCloseSessionResponse(
    const ::rosa::service::grpc::RegistrationServiceCloseSessionResponse& wire) {
    if (wire.result_case() == ::rosa::service::grpc::RegistrationServiceCloseSessionResponse::kError) {
        auto decoded = decodeRegistrationServiceCloseSessionError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>(::tl::unexpected(::std::move(*decoded)));
    }
    return ::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>();
}

::rosa::service::grpc::RegistrationServiceCloseSessionResponse encodeRegistrationServiceCloseSessionResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>& domain) {
    ::rosa::service::grpc::RegistrationServiceCloseSessionResponse wire;
    if (domain.has_value()) {
        // A void success sets no arm.
    } else {
        *wire.mutable_error() = encodeRegistrationServiceCloseSessionError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::TransportError>, TransportFailure> decodeRegistrationServiceKeepAliveError(
    const ::rosa::service::grpc::RegistrationServiceKeepAliveError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::service::grpc::RegistrationServiceKeepAliveError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::service::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::TransportError>(::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::service::grpc::RegistrationServiceKeepAliveError encodeRegistrationServiceKeepAliveError(
    const ::rosa::Failure<::rosa::TransportError>& domain) {
    ::rosa::service::grpc::RegistrationServiceKeepAliveError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<RegistrationServiceKeepAliveRequestArguments, TransportFailure>
decodeRegistrationServiceKeepAliveRequest(const ::rosa::service::grpc::RegistrationServiceKeepAliveRequest& wire) {
    RegistrationServiceKeepAliveRequestArguments decoded;
    decoded.sessionId = wire.session_id();
    return decoded;
}

::rosa::service::grpc::RegistrationServiceKeepAliveRequest encodeRegistrationServiceKeepAliveRequest(
    const RegistrationServiceKeepAliveRequestArguments& domain) {
    ::rosa::service::grpc::RegistrationServiceKeepAliveRequest wire;
    wire.set_session_id(domain.sessionId);
    return wire;
}

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>, TransportFailure>
decodeRegistrationServiceKeepAliveResponse(const ::rosa::service::grpc::RegistrationServiceKeepAliveResponse& wire) {
    if (wire.result_case() == ::rosa::service::grpc::RegistrationServiceKeepAliveResponse::kError) {
        auto decoded = decodeRegistrationServiceKeepAliveError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>(::tl::unexpected(::std::move(*decoded)));
    }
    return ::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>();
}

::rosa::service::grpc::RegistrationServiceKeepAliveResponse encodeRegistrationServiceKeepAliveResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>& domain) {
    ::rosa::service::grpc::RegistrationServiceKeepAliveResponse wire;
    if (domain.has_value()) {
        // A void success sets no arm.
    } else {
        *wire.mutable_error() = encodeRegistrationServiceKeepAliveError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::TransportError>, TransportFailure> decodeRegistrationServiceOpenSessionError(
    const ::rosa::service::grpc::RegistrationServiceOpenSessionError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::service::grpc::RegistrationServiceOpenSessionError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::service::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::TransportError>(::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::service::grpc::RegistrationServiceOpenSessionError encodeRegistrationServiceOpenSessionError(
    const ::rosa::Failure<::rosa::TransportError>& domain) {
    ::rosa::service::grpc::RegistrationServiceOpenSessionError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<RegistrationServiceOpenSessionRequestArguments, TransportFailure>
decodeRegistrationServiceOpenSessionRequest(const ::rosa::service::grpc::RegistrationServiceOpenSessionRequest&) {
    RegistrationServiceOpenSessionRequestArguments decoded;
    return decoded;
}

::rosa::service::grpc::RegistrationServiceOpenSessionRequest encodeRegistrationServiceOpenSessionRequest(
    const RegistrationServiceOpenSessionRequestArguments&) {
    ::rosa::service::grpc::RegistrationServiceOpenSessionRequest wire;
    return wire;
}

::tl::expected<::tl::expected<::rosa::service::detail::SessionInfo, ::rosa::Failure<::rosa::TransportError>>,
               TransportFailure>
decodeRegistrationServiceOpenSessionResponse(
    const ::rosa::service::grpc::RegistrationServiceOpenSessionResponse& wire) {
    if (wire.result_case() == ::rosa::service::grpc::RegistrationServiceOpenSessionResponse::kError) {
        auto decoded = decodeRegistrationServiceOpenSessionError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<::rosa::service::detail::SessionInfo, ::rosa::Failure<::rosa::TransportError>>(
            ::tl::unexpected(::std::move(*decoded)));
    }
    ::rosa::service::detail::SessionInfo decoded;
    if (!wire.has_ok()) {
        return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field ok"));
    }
    auto ok_value = decodeSessionInfo(wire.ok());
    if (!ok_value) {
        return ::tl::unexpected(decodeAt(ok_value.error(), "ok"));
    }
    decoded = ::std::move(*ok_value);
    return ::tl::expected<::rosa::service::detail::SessionInfo, ::rosa::Failure<::rosa::TransportError>>(
        ::std::move(decoded));
}

::rosa::service::grpc::RegistrationServiceOpenSessionResponse encodeRegistrationServiceOpenSessionResponse(
    const ::tl::expected<::rosa::service::detail::SessionInfo, ::rosa::Failure<::rosa::TransportError>>& domain) {
    ::rosa::service::grpc::RegistrationServiceOpenSessionResponse wire;
    if (domain.has_value()) {
        *wire.mutable_ok() = encodeSessionInfo(domain.value());
    } else {
        *wire.mutable_error() = encodeRegistrationServiceOpenSessionError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::service::RegisterServiceError, ::rosa::TransportError>, TransportFailure>
decodeRegistrationServiceRegisterServiceError(
    const ::rosa::service::grpc::RegistrationServiceRegisterServiceError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::service::grpc::RegistrationServiceRegisterServiceError::kRegisterServiceError: {
        auto reason = decodeRegisterServiceError(
            static_cast<::rosa::service::grpc::RegisterServiceError>(wire.register_service_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::service::RegisterServiceError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    case ::rosa::service::grpc::RegistrationServiceRegisterServiceError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::service::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::service::RegisterServiceError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::service::grpc::RegistrationServiceRegisterServiceError encodeRegistrationServiceRegisterServiceError(
    const ::rosa::Failure<::rosa::service::RegisterServiceError, ::rosa::TransportError>& domain) {
    ::rosa::service::grpc::RegistrationServiceRegisterServiceError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::service::RegisterServiceError>()) {
        wire.set_register_service_error(
            encodeRegisterServiceError(*domain.getIf<::rosa::service::RegisterServiceError>()));
    }
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<RegistrationServiceRegisterServiceRequestArguments, TransportFailure>
decodeRegistrationServiceRegisterServiceRequest(
    const ::rosa::service::grpc::RegistrationServiceRegisterServiceRequest& wire) {
    RegistrationServiceRegisterServiceRequestArguments decoded;
    if (!wire.has_key()) {
        return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field key"));
    }
    auto key_value = decodeServiceKey(wire.key());
    if (!key_value) {
        return ::tl::unexpected(decodeAt(key_value.error(), "key"));
    }
    decoded.key = ::std::move(*key_value);
    if (!wire.has_service_descriptor()) {
        return ::tl::unexpected(
            TransportFailure(::rosa::TransportError::kInternal, 0, "missing field service_descriptor"));
    }
    auto service_descriptor_value = decodeServiceDescriptor(wire.service_descriptor());
    if (!service_descriptor_value) {
        return ::tl::unexpected(decodeAt(service_descriptor_value.error(), "service_descriptor"));
    }
    decoded.serviceDescriptor = ::std::move(*service_descriptor_value);
    decoded.sessionId = wire.session_id();
    return decoded;
}

::rosa::service::grpc::RegistrationServiceRegisterServiceRequest encodeRegistrationServiceRegisterServiceRequest(
    const RegistrationServiceRegisterServiceRequestArguments& domain) {
    ::rosa::service::grpc::RegistrationServiceRegisterServiceRequest wire;
    *wire.mutable_key() = encodeServiceKey(domain.key);
    *wire.mutable_service_descriptor() = encodeServiceDescriptor(domain.serviceDescriptor);
    wire.set_session_id(domain.sessionId);
    return wire;
}

::tl::expected<
    ::tl::expected<::std::string, ::rosa::Failure<::rosa::service::RegisterServiceError, ::rosa::TransportError>>,
    TransportFailure>
decodeRegistrationServiceRegisterServiceResponse(
    const ::rosa::service::grpc::RegistrationServiceRegisterServiceResponse& wire) {
    if (wire.result_case() == ::rosa::service::grpc::RegistrationServiceRegisterServiceResponse::kError) {
        auto decoded = decodeRegistrationServiceRegisterServiceError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<::std::string,
                              ::rosa::Failure<::rosa::service::RegisterServiceError, ::rosa::TransportError>>(
            ::tl::unexpected(::std::move(*decoded)));
    }
    ::std::string decoded;
    if (!wire.has_ok()) {
        return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field ok"));
    }
    decoded = wire.ok();
    return ::tl::expected<::std::string,
                          ::rosa::Failure<::rosa::service::RegisterServiceError, ::rosa::TransportError>>(
        ::std::move(decoded));
}

::rosa::service::grpc::RegistrationServiceRegisterServiceResponse encodeRegistrationServiceRegisterServiceResponse(
    const ::tl::expected<::std::string, ::rosa::Failure<::rosa::service::RegisterServiceError, ::rosa::TransportError>>&
        domain) {
    ::rosa::service::grpc::RegistrationServiceRegisterServiceResponse wire;
    if (domain.has_value()) {
        wire.set_ok(domain.value());
    } else {
        *wire.mutable_error() = encodeRegistrationServiceRegisterServiceError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::service::ServiceStateReportingError, ::rosa::TransportError>, TransportFailure>
decodeRegistrationServiceReportServiceStateError(
    const ::rosa::service::grpc::RegistrationServiceReportServiceStateError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::service::grpc::RegistrationServiceReportServiceStateError::kServiceStateReportingError: {
        auto reason = decodeServiceStateReportingError(
            static_cast<::rosa::service::grpc::ServiceStateReportingError>(wire.service_state_reporting_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::service::ServiceStateReportingError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    case ::rosa::service::grpc::RegistrationServiceReportServiceStateError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::service::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::service::ServiceStateReportingError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::service::grpc::RegistrationServiceReportServiceStateError encodeRegistrationServiceReportServiceStateError(
    const ::rosa::Failure<::rosa::service::ServiceStateReportingError, ::rosa::TransportError>& domain) {
    ::rosa::service::grpc::RegistrationServiceReportServiceStateError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::service::ServiceStateReportingError>()) {
        wire.set_service_state_reporting_error(
            encodeServiceStateReportingError(*domain.getIf<::rosa::service::ServiceStateReportingError>()));
    }
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<RegistrationServiceReportServiceStateRequestArguments, TransportFailure>
decodeRegistrationServiceReportServiceStateRequest(
    const ::rosa::service::grpc::RegistrationServiceReportServiceStateRequest& wire) {
    RegistrationServiceReportServiceStateRequestArguments decoded;
    if (!wire.has_key()) {
        return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field key"));
    }
    auto key_value = decodeServiceKey(wire.key());
    if (!key_value) {
        return ::tl::unexpected(decodeAt(key_value.error(), "key"));
    }
    decoded.key = ::std::move(*key_value);
    decoded.sessionId = wire.session_id();
    auto state_value = decodeServiceState(static_cast<::rosa::service::grpc::ServiceState>(wire.state()));
    if (!state_value) {
        return ::tl::unexpected(decodeAt(state_value.error(), "state"));
    }
    decoded.state = ::std::move(*state_value);
    return decoded;
}

::rosa::service::grpc::RegistrationServiceReportServiceStateRequest encodeRegistrationServiceReportServiceStateRequest(
    const RegistrationServiceReportServiceStateRequestArguments& domain) {
    ::rosa::service::grpc::RegistrationServiceReportServiceStateRequest wire;
    *wire.mutable_key() = encodeServiceKey(domain.key);
    wire.set_session_id(domain.sessionId);
    wire.set_state(encodeServiceState(domain.state));
    return wire;
}

::tl::expected<
    ::tl::expected<void, ::rosa::Failure<::rosa::service::ServiceStateReportingError, ::rosa::TransportError>>,
    TransportFailure>
decodeRegistrationServiceReportServiceStateResponse(
    const ::rosa::service::grpc::RegistrationServiceReportServiceStateResponse& wire) {
    if (wire.result_case() == ::rosa::service::grpc::RegistrationServiceReportServiceStateResponse::kError) {
        auto decoded = decodeRegistrationServiceReportServiceStateError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<void,
                              ::rosa::Failure<::rosa::service::ServiceStateReportingError, ::rosa::TransportError>>(
            ::tl::unexpected(::std::move(*decoded)));
    }
    return ::tl::expected<void, ::rosa::Failure<::rosa::service::ServiceStateReportingError, ::rosa::TransportError>>();
}

::rosa::service::grpc::RegistrationServiceReportServiceStateResponse
encodeRegistrationServiceReportServiceStateResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::service::ServiceStateReportingError, ::rosa::TransportError>>&
        domain) {
    ::rosa::service::grpc::RegistrationServiceReportServiceStateResponse wire;
    if (domain.has_value()) {
        // A void success sets no arm.
    } else {
        *wire.mutable_error() = encodeRegistrationServiceReportServiceStateError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::TransportError>, TransportFailure>
decodeRegistrationServiceUnregisterServiceError(
    const ::rosa::service::grpc::RegistrationServiceUnregisterServiceError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::service::grpc::RegistrationServiceUnregisterServiceError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::service::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::TransportError>(::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::service::grpc::RegistrationServiceUnregisterServiceError encodeRegistrationServiceUnregisterServiceError(
    const ::rosa::Failure<::rosa::TransportError>& domain) {
    ::rosa::service::grpc::RegistrationServiceUnregisterServiceError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<RegistrationServiceUnregisterServiceRequestArguments, TransportFailure>
decodeRegistrationServiceUnregisterServiceRequest(
    const ::rosa::service::grpc::RegistrationServiceUnregisterServiceRequest& wire) {
    RegistrationServiceUnregisterServiceRequestArguments decoded;
    if (!wire.has_key()) {
        return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field key"));
    }
    auto key_value = decodeServiceKey(wire.key());
    if (!key_value) {
        return ::tl::unexpected(decodeAt(key_value.error(), "key"));
    }
    decoded.key = ::std::move(*key_value);
    decoded.sessionId = wire.session_id();
    return decoded;
}

::rosa::service::grpc::RegistrationServiceUnregisterServiceRequest encodeRegistrationServiceUnregisterServiceRequest(
    const RegistrationServiceUnregisterServiceRequestArguments& domain) {
    ::rosa::service::grpc::RegistrationServiceUnregisterServiceRequest wire;
    *wire.mutable_key() = encodeServiceKey(domain.key);
    wire.set_session_id(domain.sessionId);
    return wire;
}

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>, TransportFailure>
decodeRegistrationServiceUnregisterServiceResponse(
    const ::rosa::service::grpc::RegistrationServiceUnregisterServiceResponse& wire) {
    if (wire.result_case() == ::rosa::service::grpc::RegistrationServiceUnregisterServiceResponse::kError) {
        auto decoded = decodeRegistrationServiceUnregisterServiceError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>(::tl::unexpected(::std::move(*decoded)));
    }
    return ::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>();
}

::rosa::service::grpc::RegistrationServiceUnregisterServiceResponse encodeRegistrationServiceUnregisterServiceResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>& domain) {
    ::rosa::service::grpc::RegistrationServiceUnregisterServiceResponse wire;
    if (domain.has_value()) {
        // A void success sets no arm.
    } else {
        *wire.mutable_error() = encodeRegistrationServiceUnregisterServiceError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::service::ServiceDescriptor, TransportFailure> decodeServiceDescriptor(
    const ::rosa::service::grpc::ServiceDescriptor& wire) {
    ::rosa::service::ServiceDescriptor decoded;
    {
        auto checked = decodeMapChecked<::std::string, ::std::string>(
            wire.attributes(),
            [](const ::std::string& value) -> ::tl::expected<::std::string, TransportFailure> {
                return ::tl::expected<::std::string, TransportFailure>(value);
            },
            [](const ::std::string& value) -> ::tl::expected<::std::string, TransportFailure> {
                return ::tl::expected<::std::string, TransportFailure>(value);
            });
        if (!checked) {
            return ::tl::unexpected(decodeAt(checked.error(), "attributes"));
        }
        decoded.attributes = ::std::move(*checked);
    }
    {
        ::std::vector<::rosa::service::Endpoint> collected;
        for (const auto& element : wire.endpoints()) {
            auto leaf_value = decodeEndpoint(element);
            if (!leaf_value) {
                return ::tl::unexpected(
                    decodeAt(leaf_value.error(), "endpoints[" + ::std::to_string(collected.size()) + "]"));
            }
            collected.push_back(::std::move(*leaf_value));
        }
        decoded.endpoints = ::std::move(collected);
    }
    return decoded;
}

::rosa::service::grpc::ServiceDescriptor encodeServiceDescriptor(const ::rosa::service::ServiceDescriptor& domain) {
    ::rosa::service::grpc::ServiceDescriptor wire;
    for (const auto& item : domain.attributes) {
        auto* entry = wire.add_attributes();
        (*entry).set_key(item.first);
        (*entry).set_value(item.second);
    }
    for (const auto& item : domain.endpoints) {
        *wire.add_endpoints() = encodeEndpoint(item);
    }
    return wire;
}

::tl::expected<::rosa::service::ServiceKey, TransportFailure> decodeServiceKey(
    const ::rosa::service::grpc::ServiceKey& wire) {
    ::rosa::service::ServiceKey decoded;
    decoded.instance = wire.instance();
    decoded.name = wire.name();
    decoded.ns = wire.ns();
    return decoded;
}

::rosa::service::grpc::ServiceKey encodeServiceKey(const ::rosa::service::ServiceKey& domain) {
    ::rosa::service::grpc::ServiceKey wire;
    wire.set_instance(domain.instance);
    wire.set_name(domain.name);
    wire.set_ns(domain.ns);
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::service::ResolveError, ::rosa::TransportError>, TransportFailure>
decodeServiceResolverResolveServicesError(const ::rosa::service::grpc::ServiceResolverResolveServicesError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::service::grpc::ServiceResolverResolveServicesError::kResolveError: {
        auto reason = decodeResolveError(static_cast<::rosa::service::grpc::ResolveError>(wire.resolve_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::service::ResolveError, ::rosa::TransportError>(::std::move(*reason), wire.code(),
                                                                                      wire.message());
    }
    case ::rosa::service::grpc::ServiceResolverResolveServicesError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::service::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::service::ResolveError, ::rosa::TransportError>(::std::move(*reason), wire.code(),
                                                                                      wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::service::grpc::ServiceResolverResolveServicesError encodeServiceResolverResolveServicesError(
    const ::rosa::Failure<::rosa::service::ResolveError, ::rosa::TransportError>& domain) {
    ::rosa::service::grpc::ServiceResolverResolveServicesError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::service::ResolveError>()) {
        wire.set_resolve_error(encodeResolveError(*domain.getIf<::rosa::service::ResolveError>()));
    }
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<ServiceResolverResolveServicesRequestArguments, TransportFailure>
decodeServiceResolverResolveServicesRequest(const ::rosa::service::grpc::ServiceResolverResolveServicesRequest& wire) {
    ServiceResolverResolveServicesRequestArguments decoded;
    if (!wire.has_key()) {
        return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field key"));
    }
    auto key_value = decodeServiceKey(wire.key());
    if (!key_value) {
        return ::tl::unexpected(decodeAt(key_value.error(), "key"));
    }
    decoded.key = ::std::move(*key_value);
    return decoded;
}

::rosa::service::grpc::ServiceResolverResolveServicesRequest encodeServiceResolverResolveServicesRequest(
    const ServiceResolverResolveServicesRequestArguments& domain) {
    ::rosa::service::grpc::ServiceResolverResolveServicesRequest wire;
    *wire.mutable_key() = encodeServiceKey(domain.key);
    return wire;
}

::tl::expected<::tl::expected<::std::vector<::rosa::service::ServiceDescriptor>,
                              ::rosa::Failure<::rosa::service::ResolveError, ::rosa::TransportError>>,
               TransportFailure>
decodeServiceResolverResolveServicesResponse(
    const ::rosa::service::grpc::ServiceResolverResolveServicesResponse& wire) {
    if (wire.result_case() == ::rosa::service::grpc::ServiceResolverResolveServicesResponse::kError) {
        auto decoded = decodeServiceResolverResolveServicesError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<::std::vector<::rosa::service::ServiceDescriptor>,
                              ::rosa::Failure<::rosa::service::ResolveError, ::rosa::TransportError>>(
            ::tl::unexpected(::std::move(*decoded)));
    }
    ::std::vector<::rosa::service::ServiceDescriptor> decoded;
    if (!wire.has_ok()) {
        return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field ok"));
    }
    {
        ::std::vector<::rosa::service::ServiceDescriptor> collected;
        for (const auto& element : wire.ok().value()) {
            auto leaf_value = decodeServiceDescriptor(element);
            if (!leaf_value) {
                return ::tl::unexpected(
                    decodeAt(leaf_value.error(), "value[" + ::std::to_string(collected.size()) + "]"));
            }
            collected.push_back(::std::move(*leaf_value));
        }
        decoded = ::std::move(collected);
    }
    return ::tl::expected<::std::vector<::rosa::service::ServiceDescriptor>,
                          ::rosa::Failure<::rosa::service::ResolveError, ::rosa::TransportError>>(::std::move(decoded));
}

::rosa::service::grpc::ServiceResolverResolveServicesResponse encodeServiceResolverResolveServicesResponse(
    const ::tl::expected<::std::vector<::rosa::service::ServiceDescriptor>,
                         ::rosa::Failure<::rosa::service::ResolveError, ::rosa::TransportError>>& domain) {
    ::rosa::service::grpc::ServiceResolverResolveServicesResponse wire;
    if (domain.has_value()) {
        wire.mutable_ok();
        for (const auto& item : domain.value()) {
            *(*wire.mutable_ok()).add_value() = encodeServiceDescriptor(item);
        }
    } else {
        *wire.mutable_error() = encodeServiceResolverResolveServicesError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::service::detail::SessionInfo, TransportFailure> decodeSessionInfo(
    const ::rosa::service::grpc::SessionInfo& wire) {
    ::rosa::service::detail::SessionInfo decoded;
    decoded.heartbeatInterval = ::std::chrono::duration<int64_t, ::std::nano>(wire.heartbeat_interval());
    decoded.sessionId = wire.session_id();
    return decoded;
}

::rosa::service::grpc::SessionInfo encodeSessionInfo(const ::rosa::service::detail::SessionInfo& domain) {
    ::rosa::service::grpc::SessionInfo wire;
    wire.set_heartbeat_interval(
        ::std::chrono::duration_cast<::std::chrono::nanoseconds>((domain.heartbeatInterval)).count());
    wire.set_session_id(domain.sessionId);
    return wire;
}

::rosa::service::grpc::EndpointKind encodeEndpointKind(::rosa::service::EndpointKind domain) {
    switch (domain) {
    case ::rosa::service::EndpointKind::kGrpc:
        return ::rosa::service::grpc::EndpointKind::ENDPOINT_KIND_GRPC;
    case ::rosa::service::EndpointKind::kIceoryx2:
        return ::rosa::service::grpc::EndpointKind::ENDPOINT_KIND_ICEORYX2;
    }
    throw ::std::invalid_argument("unknown Domain enum value");
}

::tl::expected<::rosa::service::EndpointKind, TransportFailure> decodeEndpointKind(
    ::rosa::service::grpc::EndpointKind wire) {
    return decodeEnumChecked(wire, ::rosa::service::grpc::EndpointKind_IsValid,
                             [](const ::rosa::service::grpc::EndpointKind value) {
                                 switch (value) {
                                 case ::rosa::service::grpc::EndpointKind::ENDPOINT_KIND_GRPC:
                                     return ::rosa::service::EndpointKind::kGrpc;
                                 case ::rosa::service::grpc::EndpointKind::ENDPOINT_KIND_ICEORYX2:
                                     return ::rosa::service::EndpointKind::kIceoryx2;
                                 default:
                                     break;
                                 }
                                 return ::rosa::service::EndpointKind::kGrpc;
                             });
}

::rosa::service::grpc::EndpointScope encodeEndpointScope(::rosa::service::EndpointScope domain) {
    switch (domain) {
    case ::rosa::service::EndpointScope::kBaseSubnet:
        return ::rosa::service::grpc::EndpointScope::ENDPOINT_SCOPE_BASE_SUBNET;
    case ::rosa::service::EndpointScope::kIntraHost:
        return ::rosa::service::grpc::EndpointScope::ENDPOINT_SCOPE_INTRA_HOST;
    case ::rosa::service::EndpointScope::kIntraProcess:
        return ::rosa::service::grpc::EndpointScope::ENDPOINT_SCOPE_INTRA_PROCESS;
    }
    throw ::std::invalid_argument("unknown Domain enum value");
}

::tl::expected<::rosa::service::EndpointScope, TransportFailure> decodeEndpointScope(
    ::rosa::service::grpc::EndpointScope wire) {
    return decodeEnumChecked(wire, ::rosa::service::grpc::EndpointScope_IsValid,
                             [](const ::rosa::service::grpc::EndpointScope value) {
                                 switch (value) {
                                 case ::rosa::service::grpc::EndpointScope::ENDPOINT_SCOPE_BASE_SUBNET:
                                     return ::rosa::service::EndpointScope::kBaseSubnet;
                                 case ::rosa::service::grpc::EndpointScope::ENDPOINT_SCOPE_INTRA_HOST:
                                     return ::rosa::service::EndpointScope::kIntraHost;
                                 case ::rosa::service::grpc::EndpointScope::ENDPOINT_SCOPE_INTRA_PROCESS:
                                     return ::rosa::service::EndpointScope::kIntraProcess;
                                 default:
                                     break;
                                 }
                                 return ::rosa::service::EndpointScope::kBaseSubnet;
                             });
}

::rosa::service::grpc::RegisterServiceError encodeRegisterServiceError(::rosa::service::RegisterServiceError domain) {
    switch (domain) {
    case ::rosa::service::RegisterServiceError::kInvalidServiceKey:
        return ::rosa::service::grpc::RegisterServiceError::REGISTER_SERVICE_ERROR_INVALID_SERVICE_KEY;
    }
    throw ::std::invalid_argument("unknown Domain enum value");
}

::tl::expected<::rosa::service::RegisterServiceError, TransportFailure> decodeRegisterServiceError(
    ::rosa::service::grpc::RegisterServiceError wire) {
    return decodeEnumChecked(
        wire, ::rosa::service::grpc::RegisterServiceError_IsValid,
        [](const ::rosa::service::grpc::RegisterServiceError value) {
            switch (value) {
            case ::rosa::service::grpc::RegisterServiceError::REGISTER_SERVICE_ERROR_INVALID_SERVICE_KEY:
                return ::rosa::service::RegisterServiceError::kInvalidServiceKey;
            default:
                break;
            }
            return ::rosa::service::RegisterServiceError::kInvalidServiceKey;
        });
}

::rosa::service::grpc::ResolveError encodeResolveError(::rosa::service::ResolveError domain) {
    switch (domain) {
    case ::rosa::service::ResolveError::kInvalidRequest:
        return ::rosa::service::grpc::ResolveError::RESOLVE_ERROR_INVALID_REQUEST;
    case ::rosa::service::ResolveError::kUnavailable:
        return ::rosa::service::grpc::ResolveError::RESOLVE_ERROR_UNAVAILABLE;
    }
    throw ::std::invalid_argument("unknown Domain enum value");
}

::tl::expected<::rosa::service::ResolveError, TransportFailure> decodeResolveError(
    ::rosa::service::grpc::ResolveError wire) {
    return decodeEnumChecked(wire, ::rosa::service::grpc::ResolveError_IsValid,
                             [](const ::rosa::service::grpc::ResolveError value) {
                                 switch (value) {
                                 case ::rosa::service::grpc::ResolveError::RESOLVE_ERROR_INVALID_REQUEST:
                                     return ::rosa::service::ResolveError::kInvalidRequest;
                                 case ::rosa::service::grpc::ResolveError::RESOLVE_ERROR_UNAVAILABLE:
                                     return ::rosa::service::ResolveError::kUnavailable;
                                 default:
                                     break;
                                 }
                                 return ::rosa::service::ResolveError::kInvalidRequest;
                             });
}

::rosa::service::grpc::ServiceState encodeServiceState(::rosa::service::ServiceState domain) {
    switch (domain) {
    case ::rosa::service::ServiceState::kStarted:
        return ::rosa::service::grpc::ServiceState::SERVICE_STATE_STARTED;
    case ::rosa::service::ServiceState::kStarting:
        return ::rosa::service::grpc::ServiceState::SERVICE_STATE_STARTING;
    case ::rosa::service::ServiceState::kStopped:
        return ::rosa::service::grpc::ServiceState::SERVICE_STATE_STOPPED;
    case ::rosa::service::ServiceState::kStopping:
        return ::rosa::service::grpc::ServiceState::SERVICE_STATE_STOPPING;
    }
    throw ::std::invalid_argument("unknown Domain enum value");
}

::tl::expected<::rosa::service::ServiceState, TransportFailure> decodeServiceState(
    ::rosa::service::grpc::ServiceState wire) {
    return decodeEnumChecked(wire, ::rosa::service::grpc::ServiceState_IsValid,
                             [](const ::rosa::service::grpc::ServiceState value) {
                                 switch (value) {
                                 case ::rosa::service::grpc::ServiceState::SERVICE_STATE_STARTED:
                                     return ::rosa::service::ServiceState::kStarted;
                                 case ::rosa::service::grpc::ServiceState::SERVICE_STATE_STARTING:
                                     return ::rosa::service::ServiceState::kStarting;
                                 case ::rosa::service::grpc::ServiceState::SERVICE_STATE_STOPPED:
                                     return ::rosa::service::ServiceState::kStopped;
                                 case ::rosa::service::grpc::ServiceState::SERVICE_STATE_STOPPING:
                                     return ::rosa::service::ServiceState::kStopping;
                                 default:
                                     break;
                                 }
                                 return ::rosa::service::ServiceState::kStarted;
                             });
}

::rosa::service::grpc::ServiceStateReportingError encodeServiceStateReportingError(
    ::rosa::service::ServiceStateReportingError domain) {
    switch (domain) {
    case ::rosa::service::ServiceStateReportingError::kKServiceNotFound:
        return ::rosa::service::grpc::ServiceStateReportingError::SERVICE_STATE_REPORTING_ERROR_K_SERVICE_NOT_FOUND;
    }
    throw ::std::invalid_argument("unknown Domain enum value");
}

::tl::expected<::rosa::service::ServiceStateReportingError, TransportFailure> decodeServiceStateReportingError(
    ::rosa::service::grpc::ServiceStateReportingError wire) {
    return decodeEnumChecked(
        wire, ::rosa::service::grpc::ServiceStateReportingError_IsValid,
        [](const ::rosa::service::grpc::ServiceStateReportingError value) {
            switch (value) {
            case ::rosa::service::grpc::ServiceStateReportingError::SERVICE_STATE_REPORTING_ERROR_K_SERVICE_NOT_FOUND:
                return ::rosa::service::ServiceStateReportingError::kKServiceNotFound;
            default:
                break;
            }
            return ::rosa::service::ServiceStateReportingError::kKServiceNotFound;
        });
}

::rosa::service::grpc::TransportError encodeTransportError(::rosa::TransportError domain) {
    switch (domain) {
    case ::rosa::TransportError::kCancelled:
        return ::rosa::service::grpc::TransportError::TRANSPORT_ERROR_CANCELLED;
    case ::rosa::TransportError::kUnknown:
        return ::rosa::service::grpc::TransportError::TRANSPORT_ERROR_UNKNOWN;
    case ::rosa::TransportError::kInvalidArgument:
        return ::rosa::service::grpc::TransportError::TRANSPORT_ERROR_INVALID_ARGUMENT;
    case ::rosa::TransportError::kDeadlineExceeded:
        return ::rosa::service::grpc::TransportError::TRANSPORT_ERROR_DEADLINE_EXCEEDED;
    case ::rosa::TransportError::kNotFound:
        return ::rosa::service::grpc::TransportError::TRANSPORT_ERROR_NOT_FOUND;
    case ::rosa::TransportError::kAlreadyExists:
        return ::rosa::service::grpc::TransportError::TRANSPORT_ERROR_ALREADY_EXISTS;
    case ::rosa::TransportError::kPermissionDenied:
        return ::rosa::service::grpc::TransportError::TRANSPORT_ERROR_PERMISSION_DENIED;
    case ::rosa::TransportError::kResourceExhausted:
        return ::rosa::service::grpc::TransportError::TRANSPORT_ERROR_RESOURCE_EXHAUSTED;
    case ::rosa::TransportError::kFailedPrecondition:
        return ::rosa::service::grpc::TransportError::TRANSPORT_ERROR_FAILED_PRECONDITION;
    case ::rosa::TransportError::kAborted:
        return ::rosa::service::grpc::TransportError::TRANSPORT_ERROR_ABORTED;
    case ::rosa::TransportError::kOutOfRange:
        return ::rosa::service::grpc::TransportError::TRANSPORT_ERROR_OUT_OF_RANGE;
    case ::rosa::TransportError::kUnimplemented:
        return ::rosa::service::grpc::TransportError::TRANSPORT_ERROR_UNIMPLEMENTED;
    case ::rosa::TransportError::kInternal:
        return ::rosa::service::grpc::TransportError::TRANSPORT_ERROR_INTERNAL;
    case ::rosa::TransportError::kUnavailable:
        return ::rosa::service::grpc::TransportError::TRANSPORT_ERROR_UNAVAILABLE;
    case ::rosa::TransportError::kUnauthenticated:
        return ::rosa::service::grpc::TransportError::TRANSPORT_ERROR_UNAUTHENTICATED;
    }
    throw ::std::invalid_argument("unknown Domain enum value");
}

::tl::expected<::rosa::TransportError, TransportFailure> decodeTransportError(
    ::rosa::service::grpc::TransportError wire) {
    return decodeEnumChecked(wire, ::rosa::service::grpc::TransportError_IsValid,
                             [](const ::rosa::service::grpc::TransportError value) {
                                 switch (value) {
                                 case ::rosa::service::grpc::TransportError::TRANSPORT_ERROR_CANCELLED:
                                     return ::rosa::TransportError::kCancelled;
                                 case ::rosa::service::grpc::TransportError::TRANSPORT_ERROR_UNKNOWN:
                                     return ::rosa::TransportError::kUnknown;
                                 case ::rosa::service::grpc::TransportError::TRANSPORT_ERROR_INVALID_ARGUMENT:
                                     return ::rosa::TransportError::kInvalidArgument;
                                 case ::rosa::service::grpc::TransportError::TRANSPORT_ERROR_DEADLINE_EXCEEDED:
                                     return ::rosa::TransportError::kDeadlineExceeded;
                                 case ::rosa::service::grpc::TransportError::TRANSPORT_ERROR_NOT_FOUND:
                                     return ::rosa::TransportError::kNotFound;
                                 case ::rosa::service::grpc::TransportError::TRANSPORT_ERROR_ALREADY_EXISTS:
                                     return ::rosa::TransportError::kAlreadyExists;
                                 case ::rosa::service::grpc::TransportError::TRANSPORT_ERROR_PERMISSION_DENIED:
                                     return ::rosa::TransportError::kPermissionDenied;
                                 case ::rosa::service::grpc::TransportError::TRANSPORT_ERROR_RESOURCE_EXHAUSTED:
                                     return ::rosa::TransportError::kResourceExhausted;
                                 case ::rosa::service::grpc::TransportError::TRANSPORT_ERROR_FAILED_PRECONDITION:
                                     return ::rosa::TransportError::kFailedPrecondition;
                                 case ::rosa::service::grpc::TransportError::TRANSPORT_ERROR_ABORTED:
                                     return ::rosa::TransportError::kAborted;
                                 case ::rosa::service::grpc::TransportError::TRANSPORT_ERROR_OUT_OF_RANGE:
                                     return ::rosa::TransportError::kOutOfRange;
                                 case ::rosa::service::grpc::TransportError::TRANSPORT_ERROR_UNIMPLEMENTED:
                                     return ::rosa::TransportError::kUnimplemented;
                                 case ::rosa::service::grpc::TransportError::TRANSPORT_ERROR_INTERNAL:
                                     return ::rosa::TransportError::kInternal;
                                 case ::rosa::service::grpc::TransportError::TRANSPORT_ERROR_UNAVAILABLE:
                                     return ::rosa::TransportError::kUnavailable;
                                 case ::rosa::service::grpc::TransportError::TRANSPORT_ERROR_UNAUTHENTICATED:
                                     return ::rosa::TransportError::kUnauthenticated;
                                 default:
                                     break;
                                 }
                                 return ::rosa::TransportError::kCancelled;
                             });
}

} // namespace detail
} // namespace rosa::service
