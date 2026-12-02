// ts2x-generated: DO NOT EDIT.
#include "rosa/behavior/detail/BehaviorCodec.h"

namespace rosa::behavior {
namespace detail {

::tl::expected<::rosa::behavior::CreateWorkflowInput, TransportFailure> decodeCreateWorkflowInput(
    const ::rosa::behavior::grpc::CreateWorkflowInput& wire) {
    ::rosa::behavior::CreateWorkflowInput decoded;
    if (wire.has_description()) {
        decoded.description = wire.description();
    }
    if (wire.has_icon()) {
        decoded.icon = wire.icon();
    }
    decoded.name = wire.name();
    if (!wire.has_spec()) {
        return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field spec"));
    }
    auto spec_value = decodeWorkflowSpec(wire.spec());
    if (!spec_value) {
        return ::tl::unexpected(decodeAt(spec_value.error(), "spec"));
    }
    decoded.spec = ::std::move(*spec_value);
    return decoded;
}

::rosa::behavior::grpc::CreateWorkflowInput encodeCreateWorkflowInput(
    const ::rosa::behavior::CreateWorkflowInput& domain) {
    ::rosa::behavior::grpc::CreateWorkflowInput wire;
    if (domain.description) {
        wire.set_description(*domain.description);
    }
    if (domain.icon) {
        wire.set_icon(*domain.icon);
    }
    wire.set_name(domain.name);
    *wire.mutable_spec() = encodeWorkflowSpec(domain.spec);
    return wire;
}

::tl::expected<::rosa::behavior::OrchestratedWorkflowSpec, TransportFailure> decodeOrchestratedWorkflowSpec(
    const ::rosa::behavior::grpc::OrchestratedWorkflowSpec& wire) {
    ::rosa::behavior::OrchestratedWorkflowSpec decoded;
    decoded.definition = wire.definition();
    return decoded;
}

::rosa::behavior::grpc::OrchestratedWorkflowSpec encodeOrchestratedWorkflowSpec(
    const ::rosa::behavior::OrchestratedWorkflowSpec& domain) {
    ::rosa::behavior::grpc::OrchestratedWorkflowSpec wire;
    wire.set_definition(domain.definition);
    return wire;
}

::tl::expected<::rosa::behavior::QualifiedSkillMetadata, TransportFailure> decodeQualifiedSkillMetadata(
    const ::rosa::behavior::grpc::QualifiedSkillMetadata& wire) {
    ::rosa::behavior::QualifiedSkillMetadata decoded;
    if (!wire.has_metadata()) {
        return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field metadata"));
    }
    auto metadata_value = decodeSkillMetadata(wire.metadata());
    if (!metadata_value) {
        return ::tl::unexpected(decodeAt(metadata_value.error(), "metadata"));
    }
    decoded.metadata = ::std::move(*metadata_value);
    decoded.packageId = wire.package_id();
    return decoded;
}

::rosa::behavior::grpc::QualifiedSkillMetadata encodeQualifiedSkillMetadata(
    const ::rosa::behavior::QualifiedSkillMetadata& domain) {
    ::rosa::behavior::grpc::QualifiedSkillMetadata wire;
    *wire.mutable_metadata() = encodeSkillMetadata(domain.metadata);
    wire.set_package_id(domain.packageId);
    return wire;
}

::tl::expected<::rosa::behavior::SingleSkillWorkflowSpec, TransportFailure> decodeSingleSkillWorkflowSpec(
    const ::rosa::behavior::grpc::SingleSkillWorkflowSpec& wire) {
    ::rosa::behavior::SingleSkillWorkflowSpec decoded;
    if (wire.has_preset_instruction()) {
        decoded.presetInstruction = wire.preset_instruction();
    }
    if (!wire.has_skill_ref()) {
        return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field skill_ref"));
    }
    auto skill_ref_value = decodeSkillRef(wire.skill_ref());
    if (!skill_ref_value) {
        return ::tl::unexpected(decodeAt(skill_ref_value.error(), "skill_ref"));
    }
    decoded.skillRef = ::std::move(*skill_ref_value);
    return decoded;
}

::rosa::behavior::grpc::SingleSkillWorkflowSpec encodeSingleSkillWorkflowSpec(
    const ::rosa::behavior::SingleSkillWorkflowSpec& domain) {
    ::rosa::behavior::grpc::SingleSkillWorkflowSpec wire;
    if (domain.presetInstruction) {
        wire.set_preset_instruction(*domain.presetInstruction);
    }
    *wire.mutable_skill_ref() = encodeSkillRef(domain.skillRef);
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::TransportError>, TransportFailure> decodeSkillCatalogGetSkillError(
    const ::rosa::behavior::grpc::SkillCatalogGetSkillError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::behavior::grpc::SkillCatalogGetSkillError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::behavior::grpc::TransportError>(wire.transport_error()));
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

::rosa::behavior::grpc::SkillCatalogGetSkillError encodeSkillCatalogGetSkillError(
    const ::rosa::Failure<::rosa::TransportError>& domain) {
    ::rosa::behavior::grpc::SkillCatalogGetSkillError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<SkillCatalogGetSkillRequestArguments, TransportFailure> decodeSkillCatalogGetSkillRequest(
    const ::rosa::behavior::grpc::SkillCatalogGetSkillRequest& wire) {
    SkillCatalogGetSkillRequestArguments decoded;
    if (!wire.has_skill_ref()) {
        return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field skill_ref"));
    }
    auto skill_ref_value = decodeSkillRef(wire.skill_ref());
    if (!skill_ref_value) {
        return ::tl::unexpected(decodeAt(skill_ref_value.error(), "skill_ref"));
    }
    decoded.skillRef = ::std::move(*skill_ref_value);
    return decoded;
}

::rosa::behavior::grpc::SkillCatalogGetSkillRequest encodeSkillCatalogGetSkillRequest(
    const SkillCatalogGetSkillRequestArguments& domain) {
    ::rosa::behavior::grpc::SkillCatalogGetSkillRequest wire;
    *wire.mutable_skill_ref() = encodeSkillRef(domain.skillRef);
    return wire;
}

::tl::expected<
    ::tl::expected<::tl::optional<::rosa::behavior::QualifiedSkillMetadata>, ::rosa::Failure<::rosa::TransportError>>,
    TransportFailure>
decodeSkillCatalogGetSkillResponse(const ::rosa::behavior::grpc::SkillCatalogGetSkillResponse& wire) {
    if (wire.result_case() == ::rosa::behavior::grpc::SkillCatalogGetSkillResponse::kError) {
        auto decoded = decodeSkillCatalogGetSkillError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<::tl::optional<::rosa::behavior::QualifiedSkillMetadata>,
                              ::rosa::Failure<::rosa::TransportError>>(::tl::unexpected(::std::move(*decoded)));
    }
    ::tl::optional<::rosa::behavior::QualifiedSkillMetadata> decoded;
    if (wire.has_ok()) {
        auto ok_value = decodeQualifiedSkillMetadata(wire.ok());
        if (!ok_value) {
            return ::tl::unexpected(decodeAt(ok_value.error(), "ok"));
        }
        decoded = ::std::move(*ok_value);
    }
    return ::tl::expected<::tl::optional<::rosa::behavior::QualifiedSkillMetadata>,
                          ::rosa::Failure<::rosa::TransportError>>(::std::move(decoded));
}

::rosa::behavior::grpc::SkillCatalogGetSkillResponse encodeSkillCatalogGetSkillResponse(
    const ::tl::expected<::tl::optional<::rosa::behavior::QualifiedSkillMetadata>,
                         ::rosa::Failure<::rosa::TransportError>>& domain) {
    ::rosa::behavior::grpc::SkillCatalogGetSkillResponse wire;
    if (domain.has_value()) {
        if (domain.value()) {
            *wire.mutable_ok() = encodeQualifiedSkillMetadata(*domain.value());
        }
    } else {
        *wire.mutable_error() = encodeSkillCatalogGetSkillError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::TransportError>, TransportFailure> decodeSkillCatalogListSkillVersionsError(
    const ::rosa::behavior::grpc::SkillCatalogListSkillVersionsError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::behavior::grpc::SkillCatalogListSkillVersionsError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::behavior::grpc::TransportError>(wire.transport_error()));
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

::rosa::behavior::grpc::SkillCatalogListSkillVersionsError encodeSkillCatalogListSkillVersionsError(
    const ::rosa::Failure<::rosa::TransportError>& domain) {
    ::rosa::behavior::grpc::SkillCatalogListSkillVersionsError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<SkillCatalogListSkillVersionsRequestArguments, TransportFailure>
decodeSkillCatalogListSkillVersionsRequest(const ::rosa::behavior::grpc::SkillCatalogListSkillVersionsRequest& wire) {
    SkillCatalogListSkillVersionsRequestArguments decoded;
    if (!wire.has_skill_key()) {
        return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field skill_key"));
    }
    auto skill_key_value = decodeSkillKey(wire.skill_key());
    if (!skill_key_value) {
        return ::tl::unexpected(decodeAt(skill_key_value.error(), "skill_key"));
    }
    decoded.skillKey = ::std::move(*skill_key_value);
    return decoded;
}

::rosa::behavior::grpc::SkillCatalogListSkillVersionsRequest encodeSkillCatalogListSkillVersionsRequest(
    const SkillCatalogListSkillVersionsRequestArguments& domain) {
    ::rosa::behavior::grpc::SkillCatalogListSkillVersionsRequest wire;
    *wire.mutable_skill_key() = encodeSkillKey(domain.skillKey);
    return wire;
}

::tl::expected<
    ::tl::expected<::std::vector<::rosa::behavior::QualifiedSkillMetadata>, ::rosa::Failure<::rosa::TransportError>>,
    TransportFailure>
decodeSkillCatalogListSkillVersionsResponse(const ::rosa::behavior::grpc::SkillCatalogListSkillVersionsResponse& wire) {
    if (wire.result_case() == ::rosa::behavior::grpc::SkillCatalogListSkillVersionsResponse::kError) {
        auto decoded = decodeSkillCatalogListSkillVersionsError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<::std::vector<::rosa::behavior::QualifiedSkillMetadata>,
                              ::rosa::Failure<::rosa::TransportError>>(::tl::unexpected(::std::move(*decoded)));
    }
    ::std::vector<::rosa::behavior::QualifiedSkillMetadata> decoded;
    if (!wire.has_ok()) {
        return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field ok"));
    }
    {
        ::std::vector<::rosa::behavior::QualifiedSkillMetadata> collected;
        for (const auto& element : wire.ok().value()) {
            auto leaf_value = decodeQualifiedSkillMetadata(element);
            if (!leaf_value) {
                return ::tl::unexpected(
                    decodeAt(leaf_value.error(), "value[" + ::std::to_string(collected.size()) + "]"));
            }
            collected.push_back(::std::move(*leaf_value));
        }
        decoded = ::std::move(collected);
    }
    return ::tl::expected<::std::vector<::rosa::behavior::QualifiedSkillMetadata>,
                          ::rosa::Failure<::rosa::TransportError>>(::std::move(decoded));
}

::rosa::behavior::grpc::SkillCatalogListSkillVersionsResponse encodeSkillCatalogListSkillVersionsResponse(
    const ::tl::expected<::std::vector<::rosa::behavior::QualifiedSkillMetadata>,
                         ::rosa::Failure<::rosa::TransportError>>& domain) {
    ::rosa::behavior::grpc::SkillCatalogListSkillVersionsResponse wire;
    if (domain.has_value()) {
        wire.mutable_ok();
        for (const auto& item : domain.value()) {
            *(*wire.mutable_ok()).add_value() = encodeQualifiedSkillMetadata(item);
        }
    } else {
        *wire.mutable_error() = encodeSkillCatalogListSkillVersionsError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::TransportError>, TransportFailure> decodeSkillCatalogListSkillsError(
    const ::rosa::behavior::grpc::SkillCatalogListSkillsError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::behavior::grpc::SkillCatalogListSkillsError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::behavior::grpc::TransportError>(wire.transport_error()));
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

::rosa::behavior::grpc::SkillCatalogListSkillsError encodeSkillCatalogListSkillsError(
    const ::rosa::Failure<::rosa::TransportError>& domain) {
    ::rosa::behavior::grpc::SkillCatalogListSkillsError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<SkillCatalogListSkillsRequestArguments, TransportFailure> decodeSkillCatalogListSkillsRequest(
    const ::rosa::behavior::grpc::SkillCatalogListSkillsRequest& wire) {
    SkillCatalogListSkillsRequestArguments decoded;
    if (wire.has_tags()) {
        {
            auto checked = decodeSetChecked<::std::string>(
                wire.tags().value(), [](const ::std::string& value) -> ::tl::expected<::std::string, TransportFailure> {
                    return ::tl::expected<::std::string, TransportFailure>(value);
                });
            if (!checked) {
                return ::tl::unexpected(decodeAt(checked.error(), "value"));
            }
            decoded.tags = ::std::move(*checked);
        }
    }
    return decoded;
}

::rosa::behavior::grpc::SkillCatalogListSkillsRequest encodeSkillCatalogListSkillsRequest(
    const SkillCatalogListSkillsRequestArguments& domain) {
    ::rosa::behavior::grpc::SkillCatalogListSkillsRequest wire;
    if (domain.tags) {
        wire.mutable_tags();
        for (const auto& item : *domain.tags) {
            (*wire.mutable_tags()).add_value(item);
        }
    }
    return wire;
}

::tl::expected<
    ::tl::expected<::std::vector<::rosa::behavior::QualifiedSkillMetadata>, ::rosa::Failure<::rosa::TransportError>>,
    TransportFailure>
decodeSkillCatalogListSkillsResponse(const ::rosa::behavior::grpc::SkillCatalogListSkillsResponse& wire) {
    if (wire.result_case() == ::rosa::behavior::grpc::SkillCatalogListSkillsResponse::kError) {
        auto decoded = decodeSkillCatalogListSkillsError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<::std::vector<::rosa::behavior::QualifiedSkillMetadata>,
                              ::rosa::Failure<::rosa::TransportError>>(::tl::unexpected(::std::move(*decoded)));
    }
    ::std::vector<::rosa::behavior::QualifiedSkillMetadata> decoded;
    if (!wire.has_ok()) {
        return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field ok"));
    }
    {
        ::std::vector<::rosa::behavior::QualifiedSkillMetadata> collected;
        for (const auto& element : wire.ok().value()) {
            auto leaf_value = decodeQualifiedSkillMetadata(element);
            if (!leaf_value) {
                return ::tl::unexpected(
                    decodeAt(leaf_value.error(), "value[" + ::std::to_string(collected.size()) + "]"));
            }
            collected.push_back(::std::move(*leaf_value));
        }
        decoded = ::std::move(collected);
    }
    return ::tl::expected<::std::vector<::rosa::behavior::QualifiedSkillMetadata>,
                          ::rosa::Failure<::rosa::TransportError>>(::std::move(decoded));
}

::rosa::behavior::grpc::SkillCatalogListSkillsResponse encodeSkillCatalogListSkillsResponse(
    const ::tl::expected<::std::vector<::rosa::behavior::QualifiedSkillMetadata>,
                         ::rosa::Failure<::rosa::TransportError>>& domain) {
    ::rosa::behavior::grpc::SkillCatalogListSkillsResponse wire;
    if (domain.has_value()) {
        wire.mutable_ok();
        for (const auto& item : domain.value()) {
            *(*wire.mutable_ok()).add_value() = encodeQualifiedSkillMetadata(item);
        }
    } else {
        *wire.mutable_error() = encodeSkillCatalogListSkillsError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::behavior::SkillExecution, TransportFailure> decodeSkillExecution(
    const ::rosa::behavior::grpc::SkillExecution& wire) {
    ::rosa::behavior::SkillExecution decoded;
    if (wire.has_checkpoint()) {
        decoded.checkpoint = wire.checkpoint();
    }
    decoded.id = wire.id();
    if (wire.has_instruction()) {
        decoded.instruction = wire.instruction();
    }
    if (!wire.has_skill_ref()) {
        return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field skill_ref"));
    }
    auto skill_ref_value = decodeSkillRef(wire.skill_ref());
    if (!skill_ref_value) {
        return ::tl::unexpected(decodeAt(skill_ref_value.error(), "skill_ref"));
    }
    decoded.skillRef = ::std::move(*skill_ref_value);
    decoded.startedAt = ::std::chrono::time_point<::std::chrono::system_clock, ::std::chrono::nanoseconds>(
        ::std::chrono::nanoseconds(wire.started_at()));
    if (!wire.has_starter()) {
        return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field starter"));
    }
    auto starter_value = decodeSkillExecutionStarter(wire.starter());
    if (!starter_value) {
        return ::tl::unexpected(decodeAt(starter_value.error(), "starter"));
    }
    decoded.starter = ::std::move(*starter_value);
    return decoded;
}

::rosa::behavior::grpc::SkillExecution encodeSkillExecution(const ::rosa::behavior::SkillExecution& domain) {
    ::rosa::behavior::grpc::SkillExecution wire;
    if (domain.checkpoint) {
        wire.set_checkpoint(*domain.checkpoint);
    }
    wire.set_id(domain.id);
    if (domain.instruction) {
        wire.set_instruction(*domain.instruction);
    }
    *wire.mutable_skill_ref() = encodeSkillRef(domain.skillRef);
    wire.set_started_at(
        ::std::chrono::duration_cast<::std::chrono::nanoseconds>((domain.startedAt).time_since_epoch()).count());
    *wire.mutable_starter() = encodeSkillExecutionStarter(domain.starter);
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError, ::rosa::behavior::SkillReportingError,
                               ::rosa::TransportError>,
               TransportFailure>
decodeSkillExecutionGatewayClearResumeInterventionError(
    const ::rosa::behavior::grpc::SkillExecutionGatewayClearResumeInterventionError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::behavior::grpc::SkillExecutionGatewayClearResumeInterventionError::kSkillHostSessionError: {
        auto reason = decodeSkillHostSessionError(
            static_cast<::rosa::behavior::grpc::SkillHostSessionError>(wire.skill_host_session_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError, ::rosa::behavior::SkillReportingError,
                               ::rosa::TransportError>(::std::move(*reason), wire.code(), wire.message());
    }
    case ::rosa::behavior::grpc::SkillExecutionGatewayClearResumeInterventionError::kSkillReportingError: {
        auto reason = decodeSkillReportingError(
            static_cast<::rosa::behavior::grpc::SkillReportingError>(wire.skill_reporting_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError, ::rosa::behavior::SkillReportingError,
                               ::rosa::TransportError>(::std::move(*reason), wire.code(), wire.message());
    }
    case ::rosa::behavior::grpc::SkillExecutionGatewayClearResumeInterventionError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::behavior::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError, ::rosa::behavior::SkillReportingError,
                               ::rosa::TransportError>(::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::behavior::grpc::SkillExecutionGatewayClearResumeInterventionError
encodeSkillExecutionGatewayClearResumeInterventionError(
    const ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError, ::rosa::behavior::SkillReportingError,
                          ::rosa::TransportError>& domain) {
    ::rosa::behavior::grpc::SkillExecutionGatewayClearResumeInterventionError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::behavior::detail::SkillHostSessionError>()) {
        wire.set_skill_host_session_error(
            encodeSkillHostSessionError(*domain.getIf<::rosa::behavior::detail::SkillHostSessionError>()));
    }
    if (domain.holds<::rosa::behavior::SkillReportingError>()) {
        wire.set_skill_reporting_error(
            encodeSkillReportingError(*domain.getIf<::rosa::behavior::SkillReportingError>()));
    }
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<SkillExecutionGatewayClearResumeInterventionRequestArguments, TransportFailure>
decodeSkillExecutionGatewayClearResumeInterventionRequest(
    const ::rosa::behavior::grpc::SkillExecutionGatewayClearResumeInterventionRequest& wire) {
    SkillExecutionGatewayClearResumeInterventionRequestArguments decoded;
    decoded.executionId = wire.execution_id();
    decoded.sessionId = wire.session_id();
    return decoded;
}

::rosa::behavior::grpc::SkillExecutionGatewayClearResumeInterventionRequest
encodeSkillExecutionGatewayClearResumeInterventionRequest(
    const SkillExecutionGatewayClearResumeInterventionRequestArguments& domain) {
    ::rosa::behavior::grpc::SkillExecutionGatewayClearResumeInterventionRequest wire;
    wire.set_execution_id(domain.executionId);
    wire.set_session_id(domain.sessionId);
    return wire;
}

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                    ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>,
               TransportFailure>
decodeSkillExecutionGatewayClearResumeInterventionResponse(
    const ::rosa::behavior::grpc::SkillExecutionGatewayClearResumeInterventionResponse& wire) {
    if (wire.result_case() == ::rosa::behavior::grpc::SkillExecutionGatewayClearResumeInterventionResponse::kError) {
        auto decoded = decodeSkillExecutionGatewayClearResumeInterventionError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                    ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>(
            ::tl::unexpected(::std::move(*decoded)));
    }
    return ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>();
}

::rosa::behavior::grpc::SkillExecutionGatewayClearResumeInterventionResponse
encodeSkillExecutionGatewayClearResumeInterventionResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                               ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>&
        domain) {
    ::rosa::behavior::grpc::SkillExecutionGatewayClearResumeInterventionResponse wire;
    if (domain.has_value()) {
        // A void success sets no arm.
    } else {
        *wire.mutable_error() = encodeSkillExecutionGatewayClearResumeInterventionError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::Issue<::rosa::behavior::ChildSkillObservationError,
                             ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>,
               TransportFailure>
decodeSkillExecutionGatewayObserveChildStatusIssue(
    const ::rosa::behavior::grpc::SkillExecutionGatewayObserveChildStatusIssue& wire) {
    switch (wire.reason_case()) {
    case ::rosa::behavior::grpc::SkillExecutionGatewayObserveChildStatusIssue::kChildSkillObservationError: {
        auto reason = decodeChildSkillObservationError(
            static_cast<::rosa::behavior::grpc::ChildSkillObservationError>(wire.child_skill_observation_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Issue<::rosa::behavior::ChildSkillObservationError,
                             ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    case ::rosa::behavior::grpc::SkillExecutionGatewayObserveChildStatusIssue::kSkillHostSessionError: {
        auto reason = decodeSkillHostSessionError(
            static_cast<::rosa::behavior::grpc::SkillHostSessionError>(wire.skill_host_session_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Issue<::rosa::behavior::ChildSkillObservationError,
                             ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    case ::rosa::behavior::grpc::SkillExecutionGatewayObserveChildStatusIssue::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::behavior::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Issue<::rosa::behavior::ChildSkillObservationError,
                             ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::behavior::grpc::SkillExecutionGatewayObserveChildStatusIssue encodeSkillExecutionGatewayObserveChildStatusIssue(
    const ::rosa::Issue<::rosa::behavior::ChildSkillObservationError, ::rosa::behavior::detail::SkillHostSessionError,
                        ::rosa::TransportError>& domain) {
    ::rosa::behavior::grpc::SkillExecutionGatewayObserveChildStatusIssue wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::behavior::ChildSkillObservationError>()) {
        wire.set_child_skill_observation_error(
            encodeChildSkillObservationError(*domain.getIf<::rosa::behavior::ChildSkillObservationError>()));
    }
    if (domain.holds<::rosa::behavior::detail::SkillHostSessionError>()) {
        wire.set_skill_host_session_error(
            encodeSkillHostSessionError(*domain.getIf<::rosa::behavior::detail::SkillHostSessionError>()));
    }
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<
    ::rosa::StateSnapshot<::rosa::behavior::SkillStatus,
                          ::rosa::Issue<::rosa::behavior::ChildSkillObservationError,
                                        ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>,
    TransportFailure>
decodeSkillExecutionGatewayObserveChildStatusNotification(
    const ::rosa::behavior::grpc::SkillExecutionGatewayObserveChildStatusNotification& wire) {
    if (wire.snapshot_case() == ::rosa::behavior::grpc::SkillExecutionGatewayObserveChildStatusNotification::kCurrent) {
        ::rosa::behavior::SkillStatus decoded;
        if (!wire.has_current()) {
            return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field current"));
        }
        auto current_value = decodeSkillStatus(wire.current());
        if (!current_value) {
            return ::tl::unexpected(decodeAt(current_value.error(), "current"));
        }
        decoded = ::std::move(*current_value);
        return ::rosa::StateSnapshot<
            ::rosa::behavior::SkillStatus,
            ::rosa::Issue<::rosa::behavior::ChildSkillObservationError, ::rosa::behavior::detail::SkillHostSessionError,
                          ::rosa::TransportError>>::current(::std::move(decoded));
    }
    if (wire.snapshot_case() == ::rosa::behavior::grpc::SkillExecutionGatewayObserveChildStatusNotification::kStale) {
        const ::rosa::behavior::grpc::SkillExecutionGatewayObserveChildStatusNotificationStale& snapshot = wire.stale();
        auto stale_issue = decodeSkillExecutionGatewayObserveChildStatusIssue(snapshot.issue());
        if (!stale_issue) {
            return ::tl::unexpected(stale_issue.error());
        }
        if (snapshot.has_last()) {
            ::rosa::behavior::SkillStatus stale_last;
            if (!snapshot.has_last()) {
                return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field last"));
            }
            auto last_value = decodeSkillStatus(snapshot.last());
            if (!last_value) {
                return ::tl::unexpected(decodeAt(last_value.error(), "last"));
            }
            stale_last = ::std::move(*last_value);
            return ::rosa::StateSnapshot<::rosa::behavior::SkillStatus,
                                         ::rosa::Issue<::rosa::behavior::ChildSkillObservationError,
                                                       ::rosa::behavior::detail::SkillHostSessionError,
                                                       ::rosa::TransportError>>::stale(::std::move(stale_last),
                                                                                       ::std::move(*stale_issue));
        }
        return ::rosa::StateSnapshot<
            ::rosa::behavior::SkillStatus,
            ::rosa::Issue<::rosa::behavior::ChildSkillObservationError, ::rosa::behavior::detail::SkillHostSessionError,
                          ::rosa::TransportError>>::unavailable(::std::move(*stale_issue));
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing snapshot"));
}

::rosa::behavior::grpc::SkillExecutionGatewayObserveChildStatusNotification
encodeSkillExecutionGatewayObserveChildStatusNotificationCurrent(const ::rosa::behavior::SkillStatus& domain) {
    ::rosa::behavior::grpc::SkillExecutionGatewayObserveChildStatusNotification wire;
    *wire.mutable_current() = encodeSkillStatus(domain);
    return wire;
}

::rosa::behavior::grpc::SkillExecutionGatewayObserveChildStatusNotification
encodeSkillExecutionGatewayObserveChildStatusNotificationStale(
    const ::rosa::behavior::SkillStatus& last,
    const ::rosa::Issue<::rosa::behavior::ChildSkillObservationError, ::rosa::behavior::detail::SkillHostSessionError,
                        ::rosa::TransportError>& issue) {
    ::rosa::behavior::grpc::SkillExecutionGatewayObserveChildStatusNotification wire;
    auto& snapshot = *wire.mutable_stale();
    *snapshot.mutable_last() = encodeSkillStatus(last);
    *snapshot.mutable_issue() = encodeSkillExecutionGatewayObserveChildStatusIssue(issue);
    return wire;
}

::rosa::behavior::grpc::SkillExecutionGatewayObserveChildStatusNotification
encodeSkillExecutionGatewayObserveChildStatusNotificationUnavailable(
    const ::rosa::Issue<::rosa::behavior::ChildSkillObservationError, ::rosa::behavior::detail::SkillHostSessionError,
                        ::rosa::TransportError>& issue) {
    ::rosa::behavior::grpc::SkillExecutionGatewayObserveChildStatusNotification wire;
    auto& snapshot = *wire.mutable_stale();
    *snapshot.mutable_issue() = encodeSkillExecutionGatewayObserveChildStatusIssue(issue);
    return wire;
}

::tl::expected<SkillExecutionGatewayObserveChildStatusRequestArguments, TransportFailure>
decodeSkillExecutionGatewayObserveChildStatusRequest(
    const ::rosa::behavior::grpc::SkillExecutionGatewayObserveChildStatusRequest& wire) {
    SkillExecutionGatewayObserveChildStatusRequestArguments decoded;
    decoded.childExecutionId = wire.child_execution_id();
    decoded.parentExecutionId = wire.parent_execution_id();
    decoded.sessionId = wire.session_id();
    return decoded;
}

::rosa::behavior::grpc::SkillExecutionGatewayObserveChildStatusRequest
encodeSkillExecutionGatewayObserveChildStatusRequest(
    const SkillExecutionGatewayObserveChildStatusRequestArguments& domain) {
    ::rosa::behavior::grpc::SkillExecutionGatewayObserveChildStatusRequest wire;
    wire.set_child_execution_id(domain.childExecutionId);
    wire.set_parent_execution_id(domain.parentExecutionId);
    wire.set_session_id(domain.sessionId);
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError,
                               ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>,
               TransportFailure>
decodeSkillExecutionGatewayPauseChildError(const ::rosa::behavior::grpc::SkillExecutionGatewayPauseChildError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::behavior::grpc::SkillExecutionGatewayPauseChildError::kChildSkillSchedulingError: {
        auto reason = decodeChildSkillSchedulingError(
            static_cast<::rosa::behavior::grpc::ChildSkillSchedulingError>(wire.child_skill_scheduling_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError,
                               ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    case ::rosa::behavior::grpc::SkillExecutionGatewayPauseChildError::kSkillHostSessionError: {
        auto reason = decodeSkillHostSessionError(
            static_cast<::rosa::behavior::grpc::SkillHostSessionError>(wire.skill_host_session_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError,
                               ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    case ::rosa::behavior::grpc::SkillExecutionGatewayPauseChildError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::behavior::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError,
                               ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::behavior::grpc::SkillExecutionGatewayPauseChildError encodeSkillExecutionGatewayPauseChildError(
    const ::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError, ::rosa::behavior::detail::SkillHostSessionError,
                          ::rosa::TransportError>& domain) {
    ::rosa::behavior::grpc::SkillExecutionGatewayPauseChildError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::behavior::ChildSkillSchedulingError>()) {
        wire.set_child_skill_scheduling_error(
            encodeChildSkillSchedulingError(*domain.getIf<::rosa::behavior::ChildSkillSchedulingError>()));
    }
    if (domain.holds<::rosa::behavior::detail::SkillHostSessionError>()) {
        wire.set_skill_host_session_error(
            encodeSkillHostSessionError(*domain.getIf<::rosa::behavior::detail::SkillHostSessionError>()));
    }
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<SkillExecutionGatewayPauseChildRequestArguments, TransportFailure>
decodeSkillExecutionGatewayPauseChildRequest(
    const ::rosa::behavior::grpc::SkillExecutionGatewayPauseChildRequest& wire) {
    SkillExecutionGatewayPauseChildRequestArguments decoded;
    decoded.childExecutionId = wire.child_execution_id();
    decoded.parentExecutionId = wire.parent_execution_id();
    decoded.sessionId = wire.session_id();
    return decoded;
}

::rosa::behavior::grpc::SkillExecutionGatewayPauseChildRequest encodeSkillExecutionGatewayPauseChildRequest(
    const SkillExecutionGatewayPauseChildRequestArguments& domain) {
    ::rosa::behavior::grpc::SkillExecutionGatewayPauseChildRequest wire;
    wire.set_child_execution_id(domain.childExecutionId);
    wire.set_parent_execution_id(domain.parentExecutionId);
    wire.set_session_id(domain.sessionId);
    return wire;
}

::tl::expected<
    ::tl::expected<void, ::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError,
                                         ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>,
    TransportFailure>
decodeSkillExecutionGatewayPauseChildResponse(
    const ::rosa::behavior::grpc::SkillExecutionGatewayPauseChildResponse& wire) {
    if (wire.result_case() == ::rosa::behavior::grpc::SkillExecutionGatewayPauseChildResponse::kError) {
        auto decoded = decodeSkillExecutionGatewayPauseChildError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<void,
                              ::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError,
                                              ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>(
            ::tl::unexpected(::std::move(*decoded)));
    }
    return ::tl::expected<void,
                          ::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError,
                                          ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>();
}

::rosa::behavior::grpc::SkillExecutionGatewayPauseChildResponse encodeSkillExecutionGatewayPauseChildResponse(
    const ::tl::expected<
        void, ::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError,
                              ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>& domain) {
    ::rosa::behavior::grpc::SkillExecutionGatewayPauseChildResponse wire;
    if (domain.has_value()) {
        // A void success sets no arm.
    } else {
        *wire.mutable_error() = encodeSkillExecutionGatewayPauseChildError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError, ::rosa::behavior::SkillReportingError,
                               ::rosa::TransportError>,
               TransportFailure>
decodeSkillExecutionGatewayReportCheckpointError(
    const ::rosa::behavior::grpc::SkillExecutionGatewayReportCheckpointError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::behavior::grpc::SkillExecutionGatewayReportCheckpointError::kSkillHostSessionError: {
        auto reason = decodeSkillHostSessionError(
            static_cast<::rosa::behavior::grpc::SkillHostSessionError>(wire.skill_host_session_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError, ::rosa::behavior::SkillReportingError,
                               ::rosa::TransportError>(::std::move(*reason), wire.code(), wire.message());
    }
    case ::rosa::behavior::grpc::SkillExecutionGatewayReportCheckpointError::kSkillReportingError: {
        auto reason = decodeSkillReportingError(
            static_cast<::rosa::behavior::grpc::SkillReportingError>(wire.skill_reporting_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError, ::rosa::behavior::SkillReportingError,
                               ::rosa::TransportError>(::std::move(*reason), wire.code(), wire.message());
    }
    case ::rosa::behavior::grpc::SkillExecutionGatewayReportCheckpointError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::behavior::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError, ::rosa::behavior::SkillReportingError,
                               ::rosa::TransportError>(::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::behavior::grpc::SkillExecutionGatewayReportCheckpointError encodeSkillExecutionGatewayReportCheckpointError(
    const ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError, ::rosa::behavior::SkillReportingError,
                          ::rosa::TransportError>& domain) {
    ::rosa::behavior::grpc::SkillExecutionGatewayReportCheckpointError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::behavior::detail::SkillHostSessionError>()) {
        wire.set_skill_host_session_error(
            encodeSkillHostSessionError(*domain.getIf<::rosa::behavior::detail::SkillHostSessionError>()));
    }
    if (domain.holds<::rosa::behavior::SkillReportingError>()) {
        wire.set_skill_reporting_error(
            encodeSkillReportingError(*domain.getIf<::rosa::behavior::SkillReportingError>()));
    }
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<SkillExecutionGatewayReportCheckpointRequestArguments, TransportFailure>
decodeSkillExecutionGatewayReportCheckpointRequest(
    const ::rosa::behavior::grpc::SkillExecutionGatewayReportCheckpointRequest& wire) {
    SkillExecutionGatewayReportCheckpointRequestArguments decoded;
    decoded.checkpoint = wire.checkpoint();
    decoded.executionId = wire.execution_id();
    decoded.sessionId = wire.session_id();
    return decoded;
}

::rosa::behavior::grpc::SkillExecutionGatewayReportCheckpointRequest encodeSkillExecutionGatewayReportCheckpointRequest(
    const SkillExecutionGatewayReportCheckpointRequestArguments& domain) {
    ::rosa::behavior::grpc::SkillExecutionGatewayReportCheckpointRequest wire;
    wire.set_checkpoint(domain.checkpoint);
    wire.set_execution_id(domain.executionId);
    wire.set_session_id(domain.sessionId);
    return wire;
}

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                    ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>,
               TransportFailure>
decodeSkillExecutionGatewayReportCheckpointResponse(
    const ::rosa::behavior::grpc::SkillExecutionGatewayReportCheckpointResponse& wire) {
    if (wire.result_case() == ::rosa::behavior::grpc::SkillExecutionGatewayReportCheckpointResponse::kError) {
        auto decoded = decodeSkillExecutionGatewayReportCheckpointError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                    ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>(
            ::tl::unexpected(::std::move(*decoded)));
    }
    return ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>();
}

::rosa::behavior::grpc::SkillExecutionGatewayReportCheckpointResponse
encodeSkillExecutionGatewayReportCheckpointResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                               ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>&
        domain) {
    ::rosa::behavior::grpc::SkillExecutionGatewayReportCheckpointResponse wire;
    if (domain.has_value()) {
        // A void success sets no arm.
    } else {
        *wire.mutable_error() = encodeSkillExecutionGatewayReportCheckpointError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError, ::rosa::behavior::SkillReportingError,
                               ::rosa::TransportError>,
               TransportFailure>
decodeSkillExecutionGatewayReportFailedError(
    const ::rosa::behavior::grpc::SkillExecutionGatewayReportFailedError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::behavior::grpc::SkillExecutionGatewayReportFailedError::kSkillHostSessionError: {
        auto reason = decodeSkillHostSessionError(
            static_cast<::rosa::behavior::grpc::SkillHostSessionError>(wire.skill_host_session_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError, ::rosa::behavior::SkillReportingError,
                               ::rosa::TransportError>(::std::move(*reason), wire.code(), wire.message());
    }
    case ::rosa::behavior::grpc::SkillExecutionGatewayReportFailedError::kSkillReportingError: {
        auto reason = decodeSkillReportingError(
            static_cast<::rosa::behavior::grpc::SkillReportingError>(wire.skill_reporting_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError, ::rosa::behavior::SkillReportingError,
                               ::rosa::TransportError>(::std::move(*reason), wire.code(), wire.message());
    }
    case ::rosa::behavior::grpc::SkillExecutionGatewayReportFailedError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::behavior::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError, ::rosa::behavior::SkillReportingError,
                               ::rosa::TransportError>(::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::behavior::grpc::SkillExecutionGatewayReportFailedError encodeSkillExecutionGatewayReportFailedError(
    const ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError, ::rosa::behavior::SkillReportingError,
                          ::rosa::TransportError>& domain) {
    ::rosa::behavior::grpc::SkillExecutionGatewayReportFailedError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::behavior::detail::SkillHostSessionError>()) {
        wire.set_skill_host_session_error(
            encodeSkillHostSessionError(*domain.getIf<::rosa::behavior::detail::SkillHostSessionError>()));
    }
    if (domain.holds<::rosa::behavior::SkillReportingError>()) {
        wire.set_skill_reporting_error(
            encodeSkillReportingError(*domain.getIf<::rosa::behavior::SkillReportingError>()));
    }
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<SkillExecutionGatewayReportFailedRequestArguments, TransportFailure>
decodeSkillExecutionGatewayReportFailedRequest(
    const ::rosa::behavior::grpc::SkillExecutionGatewayReportFailedRequest& wire) {
    SkillExecutionGatewayReportFailedRequestArguments decoded;
    decoded.executionId = wire.execution_id();
    decoded.failure = wire.failure();
    decoded.sessionId = wire.session_id();
    return decoded;
}

::rosa::behavior::grpc::SkillExecutionGatewayReportFailedRequest encodeSkillExecutionGatewayReportFailedRequest(
    const SkillExecutionGatewayReportFailedRequestArguments& domain) {
    ::rosa::behavior::grpc::SkillExecutionGatewayReportFailedRequest wire;
    wire.set_execution_id(domain.executionId);
    wire.set_failure(domain.failure);
    wire.set_session_id(domain.sessionId);
    return wire;
}

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                    ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>,
               TransportFailure>
decodeSkillExecutionGatewayReportFailedResponse(
    const ::rosa::behavior::grpc::SkillExecutionGatewayReportFailedResponse& wire) {
    if (wire.result_case() == ::rosa::behavior::grpc::SkillExecutionGatewayReportFailedResponse::kError) {
        auto decoded = decodeSkillExecutionGatewayReportFailedError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                    ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>(
            ::tl::unexpected(::std::move(*decoded)));
    }
    return ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>();
}

::rosa::behavior::grpc::SkillExecutionGatewayReportFailedResponse encodeSkillExecutionGatewayReportFailedResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                               ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>&
        domain) {
    ::rosa::behavior::grpc::SkillExecutionGatewayReportFailedResponse wire;
    if (domain.has_value()) {
        // A void success sets no arm.
    } else {
        *wire.mutable_error() = encodeSkillExecutionGatewayReportFailedError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError, ::rosa::behavior::SkillReportingError,
                               ::rosa::TransportError>,
               TransportFailure>
decodeSkillExecutionGatewayReportPausedError(
    const ::rosa::behavior::grpc::SkillExecutionGatewayReportPausedError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::behavior::grpc::SkillExecutionGatewayReportPausedError::kSkillHostSessionError: {
        auto reason = decodeSkillHostSessionError(
            static_cast<::rosa::behavior::grpc::SkillHostSessionError>(wire.skill_host_session_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError, ::rosa::behavior::SkillReportingError,
                               ::rosa::TransportError>(::std::move(*reason), wire.code(), wire.message());
    }
    case ::rosa::behavior::grpc::SkillExecutionGatewayReportPausedError::kSkillReportingError: {
        auto reason = decodeSkillReportingError(
            static_cast<::rosa::behavior::grpc::SkillReportingError>(wire.skill_reporting_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError, ::rosa::behavior::SkillReportingError,
                               ::rosa::TransportError>(::std::move(*reason), wire.code(), wire.message());
    }
    case ::rosa::behavior::grpc::SkillExecutionGatewayReportPausedError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::behavior::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError, ::rosa::behavior::SkillReportingError,
                               ::rosa::TransportError>(::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::behavior::grpc::SkillExecutionGatewayReportPausedError encodeSkillExecutionGatewayReportPausedError(
    const ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError, ::rosa::behavior::SkillReportingError,
                          ::rosa::TransportError>& domain) {
    ::rosa::behavior::grpc::SkillExecutionGatewayReportPausedError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::behavior::detail::SkillHostSessionError>()) {
        wire.set_skill_host_session_error(
            encodeSkillHostSessionError(*domain.getIf<::rosa::behavior::detail::SkillHostSessionError>()));
    }
    if (domain.holds<::rosa::behavior::SkillReportingError>()) {
        wire.set_skill_reporting_error(
            encodeSkillReportingError(*domain.getIf<::rosa::behavior::SkillReportingError>()));
    }
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<SkillExecutionGatewayReportPausedRequestArguments, TransportFailure>
decodeSkillExecutionGatewayReportPausedRequest(
    const ::rosa::behavior::grpc::SkillExecutionGatewayReportPausedRequest& wire) {
    SkillExecutionGatewayReportPausedRequestArguments decoded;
    decoded.executionId = wire.execution_id();
    decoded.sessionId = wire.session_id();
    return decoded;
}

::rosa::behavior::grpc::SkillExecutionGatewayReportPausedRequest encodeSkillExecutionGatewayReportPausedRequest(
    const SkillExecutionGatewayReportPausedRequestArguments& domain) {
    ::rosa::behavior::grpc::SkillExecutionGatewayReportPausedRequest wire;
    wire.set_execution_id(domain.executionId);
    wire.set_session_id(domain.sessionId);
    return wire;
}

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                    ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>,
               TransportFailure>
decodeSkillExecutionGatewayReportPausedResponse(
    const ::rosa::behavior::grpc::SkillExecutionGatewayReportPausedResponse& wire) {
    if (wire.result_case() == ::rosa::behavior::grpc::SkillExecutionGatewayReportPausedResponse::kError) {
        auto decoded = decodeSkillExecutionGatewayReportPausedError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                    ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>(
            ::tl::unexpected(::std::move(*decoded)));
    }
    return ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>();
}

::rosa::behavior::grpc::SkillExecutionGatewayReportPausedResponse encodeSkillExecutionGatewayReportPausedResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                               ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>&
        domain) {
    ::rosa::behavior::grpc::SkillExecutionGatewayReportPausedResponse wire;
    if (domain.has_value()) {
        // A void success sets no arm.
    } else {
        *wire.mutable_error() = encodeSkillExecutionGatewayReportPausedError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError, ::rosa::behavior::SkillReportingError,
                               ::rosa::TransportError>,
               TransportFailure>
decodeSkillExecutionGatewayReportProgressError(
    const ::rosa::behavior::grpc::SkillExecutionGatewayReportProgressError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::behavior::grpc::SkillExecutionGatewayReportProgressError::kSkillHostSessionError: {
        auto reason = decodeSkillHostSessionError(
            static_cast<::rosa::behavior::grpc::SkillHostSessionError>(wire.skill_host_session_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError, ::rosa::behavior::SkillReportingError,
                               ::rosa::TransportError>(::std::move(*reason), wire.code(), wire.message());
    }
    case ::rosa::behavior::grpc::SkillExecutionGatewayReportProgressError::kSkillReportingError: {
        auto reason = decodeSkillReportingError(
            static_cast<::rosa::behavior::grpc::SkillReportingError>(wire.skill_reporting_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError, ::rosa::behavior::SkillReportingError,
                               ::rosa::TransportError>(::std::move(*reason), wire.code(), wire.message());
    }
    case ::rosa::behavior::grpc::SkillExecutionGatewayReportProgressError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::behavior::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError, ::rosa::behavior::SkillReportingError,
                               ::rosa::TransportError>(::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::behavior::grpc::SkillExecutionGatewayReportProgressError encodeSkillExecutionGatewayReportProgressError(
    const ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError, ::rosa::behavior::SkillReportingError,
                          ::rosa::TransportError>& domain) {
    ::rosa::behavior::grpc::SkillExecutionGatewayReportProgressError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::behavior::detail::SkillHostSessionError>()) {
        wire.set_skill_host_session_error(
            encodeSkillHostSessionError(*domain.getIf<::rosa::behavior::detail::SkillHostSessionError>()));
    }
    if (domain.holds<::rosa::behavior::SkillReportingError>()) {
        wire.set_skill_reporting_error(
            encodeSkillReportingError(*domain.getIf<::rosa::behavior::SkillReportingError>()));
    }
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<SkillExecutionGatewayReportProgressRequestArguments, TransportFailure>
decodeSkillExecutionGatewayReportProgressRequest(
    const ::rosa::behavior::grpc::SkillExecutionGatewayReportProgressRequest& wire) {
    SkillExecutionGatewayReportProgressRequestArguments decoded;
    decoded.executionId = wire.execution_id();
    decoded.progress = wire.progress();
    decoded.sessionId = wire.session_id();
    return decoded;
}

::rosa::behavior::grpc::SkillExecutionGatewayReportProgressRequest encodeSkillExecutionGatewayReportProgressRequest(
    const SkillExecutionGatewayReportProgressRequestArguments& domain) {
    ::rosa::behavior::grpc::SkillExecutionGatewayReportProgressRequest wire;
    wire.set_execution_id(domain.executionId);
    wire.set_progress(domain.progress);
    wire.set_session_id(domain.sessionId);
    return wire;
}

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                    ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>,
               TransportFailure>
decodeSkillExecutionGatewayReportProgressResponse(
    const ::rosa::behavior::grpc::SkillExecutionGatewayReportProgressResponse& wire) {
    if (wire.result_case() == ::rosa::behavior::grpc::SkillExecutionGatewayReportProgressResponse::kError) {
        auto decoded = decodeSkillExecutionGatewayReportProgressError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                    ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>(
            ::tl::unexpected(::std::move(*decoded)));
    }
    return ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>();
}

::rosa::behavior::grpc::SkillExecutionGatewayReportProgressResponse encodeSkillExecutionGatewayReportProgressResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                               ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>&
        domain) {
    ::rosa::behavior::grpc::SkillExecutionGatewayReportProgressResponse wire;
    if (domain.has_value()) {
        // A void success sets no arm.
    } else {
        *wire.mutable_error() = encodeSkillExecutionGatewayReportProgressError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError, ::rosa::behavior::SkillReportingError,
                               ::rosa::TransportError>,
               TransportFailure>
decodeSkillExecutionGatewayReportResumeInterventionError(
    const ::rosa::behavior::grpc::SkillExecutionGatewayReportResumeInterventionError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::behavior::grpc::SkillExecutionGatewayReportResumeInterventionError::kSkillHostSessionError: {
        auto reason = decodeSkillHostSessionError(
            static_cast<::rosa::behavior::grpc::SkillHostSessionError>(wire.skill_host_session_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError, ::rosa::behavior::SkillReportingError,
                               ::rosa::TransportError>(::std::move(*reason), wire.code(), wire.message());
    }
    case ::rosa::behavior::grpc::SkillExecutionGatewayReportResumeInterventionError::kSkillReportingError: {
        auto reason = decodeSkillReportingError(
            static_cast<::rosa::behavior::grpc::SkillReportingError>(wire.skill_reporting_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError, ::rosa::behavior::SkillReportingError,
                               ::rosa::TransportError>(::std::move(*reason), wire.code(), wire.message());
    }
    case ::rosa::behavior::grpc::SkillExecutionGatewayReportResumeInterventionError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::behavior::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError, ::rosa::behavior::SkillReportingError,
                               ::rosa::TransportError>(::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::behavior::grpc::SkillExecutionGatewayReportResumeInterventionError
encodeSkillExecutionGatewayReportResumeInterventionError(
    const ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError, ::rosa::behavior::SkillReportingError,
                          ::rosa::TransportError>& domain) {
    ::rosa::behavior::grpc::SkillExecutionGatewayReportResumeInterventionError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::behavior::detail::SkillHostSessionError>()) {
        wire.set_skill_host_session_error(
            encodeSkillHostSessionError(*domain.getIf<::rosa::behavior::detail::SkillHostSessionError>()));
    }
    if (domain.holds<::rosa::behavior::SkillReportingError>()) {
        wire.set_skill_reporting_error(
            encodeSkillReportingError(*domain.getIf<::rosa::behavior::SkillReportingError>()));
    }
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<SkillExecutionGatewayReportResumeInterventionRequestArguments, TransportFailure>
decodeSkillExecutionGatewayReportResumeInterventionRequest(
    const ::rosa::behavior::grpc::SkillExecutionGatewayReportResumeInterventionRequest& wire) {
    SkillExecutionGatewayReportResumeInterventionRequestArguments decoded;
    decoded.executionId = wire.execution_id();
    decoded.sessionId = wire.session_id();
    return decoded;
}

::rosa::behavior::grpc::SkillExecutionGatewayReportResumeInterventionRequest
encodeSkillExecutionGatewayReportResumeInterventionRequest(
    const SkillExecutionGatewayReportResumeInterventionRequestArguments& domain) {
    ::rosa::behavior::grpc::SkillExecutionGatewayReportResumeInterventionRequest wire;
    wire.set_execution_id(domain.executionId);
    wire.set_session_id(domain.sessionId);
    return wire;
}

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                    ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>,
               TransportFailure>
decodeSkillExecutionGatewayReportResumeInterventionResponse(
    const ::rosa::behavior::grpc::SkillExecutionGatewayReportResumeInterventionResponse& wire) {
    if (wire.result_case() == ::rosa::behavior::grpc::SkillExecutionGatewayReportResumeInterventionResponse::kError) {
        auto decoded = decodeSkillExecutionGatewayReportResumeInterventionError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                    ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>(
            ::tl::unexpected(::std::move(*decoded)));
    }
    return ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>();
}

::rosa::behavior::grpc::SkillExecutionGatewayReportResumeInterventionResponse
encodeSkillExecutionGatewayReportResumeInterventionResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                               ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>&
        domain) {
    ::rosa::behavior::grpc::SkillExecutionGatewayReportResumeInterventionResponse wire;
    if (domain.has_value()) {
        // A void success sets no arm.
    } else {
        *wire.mutable_error() = encodeSkillExecutionGatewayReportResumeInterventionError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError, ::rosa::behavior::SkillReportingError,
                               ::rosa::TransportError>,
               TransportFailure>
decodeSkillExecutionGatewayReportStoppedError(
    const ::rosa::behavior::grpc::SkillExecutionGatewayReportStoppedError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::behavior::grpc::SkillExecutionGatewayReportStoppedError::kSkillHostSessionError: {
        auto reason = decodeSkillHostSessionError(
            static_cast<::rosa::behavior::grpc::SkillHostSessionError>(wire.skill_host_session_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError, ::rosa::behavior::SkillReportingError,
                               ::rosa::TransportError>(::std::move(*reason), wire.code(), wire.message());
    }
    case ::rosa::behavior::grpc::SkillExecutionGatewayReportStoppedError::kSkillReportingError: {
        auto reason = decodeSkillReportingError(
            static_cast<::rosa::behavior::grpc::SkillReportingError>(wire.skill_reporting_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError, ::rosa::behavior::SkillReportingError,
                               ::rosa::TransportError>(::std::move(*reason), wire.code(), wire.message());
    }
    case ::rosa::behavior::grpc::SkillExecutionGatewayReportStoppedError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::behavior::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError, ::rosa::behavior::SkillReportingError,
                               ::rosa::TransportError>(::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::behavior::grpc::SkillExecutionGatewayReportStoppedError encodeSkillExecutionGatewayReportStoppedError(
    const ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError, ::rosa::behavior::SkillReportingError,
                          ::rosa::TransportError>& domain) {
    ::rosa::behavior::grpc::SkillExecutionGatewayReportStoppedError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::behavior::detail::SkillHostSessionError>()) {
        wire.set_skill_host_session_error(
            encodeSkillHostSessionError(*domain.getIf<::rosa::behavior::detail::SkillHostSessionError>()));
    }
    if (domain.holds<::rosa::behavior::SkillReportingError>()) {
        wire.set_skill_reporting_error(
            encodeSkillReportingError(*domain.getIf<::rosa::behavior::SkillReportingError>()));
    }
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<SkillExecutionGatewayReportStoppedRequestArguments, TransportFailure>
decodeSkillExecutionGatewayReportStoppedRequest(
    const ::rosa::behavior::grpc::SkillExecutionGatewayReportStoppedRequest& wire) {
    SkillExecutionGatewayReportStoppedRequestArguments decoded;
    decoded.executionId = wire.execution_id();
    decoded.sessionId = wire.session_id();
    return decoded;
}

::rosa::behavior::grpc::SkillExecutionGatewayReportStoppedRequest encodeSkillExecutionGatewayReportStoppedRequest(
    const SkillExecutionGatewayReportStoppedRequestArguments& domain) {
    ::rosa::behavior::grpc::SkillExecutionGatewayReportStoppedRequest wire;
    wire.set_execution_id(domain.executionId);
    wire.set_session_id(domain.sessionId);
    return wire;
}

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                    ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>,
               TransportFailure>
decodeSkillExecutionGatewayReportStoppedResponse(
    const ::rosa::behavior::grpc::SkillExecutionGatewayReportStoppedResponse& wire) {
    if (wire.result_case() == ::rosa::behavior::grpc::SkillExecutionGatewayReportStoppedResponse::kError) {
        auto decoded = decodeSkillExecutionGatewayReportStoppedError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                    ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>(
            ::tl::unexpected(::std::move(*decoded)));
    }
    return ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>();
}

::rosa::behavior::grpc::SkillExecutionGatewayReportStoppedResponse encodeSkillExecutionGatewayReportStoppedResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                               ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>&
        domain) {
    ::rosa::behavior::grpc::SkillExecutionGatewayReportStoppedResponse wire;
    if (domain.has_value()) {
        // A void success sets no arm.
    } else {
        *wire.mutable_error() = encodeSkillExecutionGatewayReportStoppedError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError, ::rosa::behavior::SkillReportingError,
                               ::rosa::TransportError>,
               TransportFailure>
decodeSkillExecutionGatewayReportSucceededError(
    const ::rosa::behavior::grpc::SkillExecutionGatewayReportSucceededError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::behavior::grpc::SkillExecutionGatewayReportSucceededError::kSkillHostSessionError: {
        auto reason = decodeSkillHostSessionError(
            static_cast<::rosa::behavior::grpc::SkillHostSessionError>(wire.skill_host_session_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError, ::rosa::behavior::SkillReportingError,
                               ::rosa::TransportError>(::std::move(*reason), wire.code(), wire.message());
    }
    case ::rosa::behavior::grpc::SkillExecutionGatewayReportSucceededError::kSkillReportingError: {
        auto reason = decodeSkillReportingError(
            static_cast<::rosa::behavior::grpc::SkillReportingError>(wire.skill_reporting_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError, ::rosa::behavior::SkillReportingError,
                               ::rosa::TransportError>(::std::move(*reason), wire.code(), wire.message());
    }
    case ::rosa::behavior::grpc::SkillExecutionGatewayReportSucceededError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::behavior::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError, ::rosa::behavior::SkillReportingError,
                               ::rosa::TransportError>(::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::behavior::grpc::SkillExecutionGatewayReportSucceededError encodeSkillExecutionGatewayReportSucceededError(
    const ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError, ::rosa::behavior::SkillReportingError,
                          ::rosa::TransportError>& domain) {
    ::rosa::behavior::grpc::SkillExecutionGatewayReportSucceededError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::behavior::detail::SkillHostSessionError>()) {
        wire.set_skill_host_session_error(
            encodeSkillHostSessionError(*domain.getIf<::rosa::behavior::detail::SkillHostSessionError>()));
    }
    if (domain.holds<::rosa::behavior::SkillReportingError>()) {
        wire.set_skill_reporting_error(
            encodeSkillReportingError(*domain.getIf<::rosa::behavior::SkillReportingError>()));
    }
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<SkillExecutionGatewayReportSucceededRequestArguments, TransportFailure>
decodeSkillExecutionGatewayReportSucceededRequest(
    const ::rosa::behavior::grpc::SkillExecutionGatewayReportSucceededRequest& wire) {
    SkillExecutionGatewayReportSucceededRequestArguments decoded;
    decoded.executionId = wire.execution_id();
    if (wire.has_result()) {
        decoded.result = wire.result();
    }
    decoded.sessionId = wire.session_id();
    return decoded;
}

::rosa::behavior::grpc::SkillExecutionGatewayReportSucceededRequest encodeSkillExecutionGatewayReportSucceededRequest(
    const SkillExecutionGatewayReportSucceededRequestArguments& domain) {
    ::rosa::behavior::grpc::SkillExecutionGatewayReportSucceededRequest wire;
    wire.set_execution_id(domain.executionId);
    if (domain.result) {
        wire.set_result(*domain.result);
    }
    wire.set_session_id(domain.sessionId);
    return wire;
}

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                    ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>,
               TransportFailure>
decodeSkillExecutionGatewayReportSucceededResponse(
    const ::rosa::behavior::grpc::SkillExecutionGatewayReportSucceededResponse& wire) {
    if (wire.result_case() == ::rosa::behavior::grpc::SkillExecutionGatewayReportSucceededResponse::kError) {
        auto decoded = decodeSkillExecutionGatewayReportSucceededError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                    ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>(
            ::tl::unexpected(::std::move(*decoded)));
    }
    return ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>();
}

::rosa::behavior::grpc::SkillExecutionGatewayReportSucceededResponse encodeSkillExecutionGatewayReportSucceededResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                               ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>&
        domain) {
    ::rosa::behavior::grpc::SkillExecutionGatewayReportSucceededResponse wire;
    if (domain.has_value()) {
        // A void success sets no arm.
    } else {
        *wire.mutable_error() = encodeSkillExecutionGatewayReportSucceededError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError,
                               ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>,
               TransportFailure>
decodeSkillExecutionGatewayResumeChildError(const ::rosa::behavior::grpc::SkillExecutionGatewayResumeChildError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::behavior::grpc::SkillExecutionGatewayResumeChildError::kChildSkillSchedulingError: {
        auto reason = decodeChildSkillSchedulingError(
            static_cast<::rosa::behavior::grpc::ChildSkillSchedulingError>(wire.child_skill_scheduling_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError,
                               ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    case ::rosa::behavior::grpc::SkillExecutionGatewayResumeChildError::kSkillHostSessionError: {
        auto reason = decodeSkillHostSessionError(
            static_cast<::rosa::behavior::grpc::SkillHostSessionError>(wire.skill_host_session_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError,
                               ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    case ::rosa::behavior::grpc::SkillExecutionGatewayResumeChildError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::behavior::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError,
                               ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::behavior::grpc::SkillExecutionGatewayResumeChildError encodeSkillExecutionGatewayResumeChildError(
    const ::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError, ::rosa::behavior::detail::SkillHostSessionError,
                          ::rosa::TransportError>& domain) {
    ::rosa::behavior::grpc::SkillExecutionGatewayResumeChildError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::behavior::ChildSkillSchedulingError>()) {
        wire.set_child_skill_scheduling_error(
            encodeChildSkillSchedulingError(*domain.getIf<::rosa::behavior::ChildSkillSchedulingError>()));
    }
    if (domain.holds<::rosa::behavior::detail::SkillHostSessionError>()) {
        wire.set_skill_host_session_error(
            encodeSkillHostSessionError(*domain.getIf<::rosa::behavior::detail::SkillHostSessionError>()));
    }
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<SkillExecutionGatewayResumeChildRequestArguments, TransportFailure>
decodeSkillExecutionGatewayResumeChildRequest(
    const ::rosa::behavior::grpc::SkillExecutionGatewayResumeChildRequest& wire) {
    SkillExecutionGatewayResumeChildRequestArguments decoded;
    decoded.childExecutionId = wire.child_execution_id();
    decoded.parentExecutionId = wire.parent_execution_id();
    decoded.sessionId = wire.session_id();
    return decoded;
}

::rosa::behavior::grpc::SkillExecutionGatewayResumeChildRequest encodeSkillExecutionGatewayResumeChildRequest(
    const SkillExecutionGatewayResumeChildRequestArguments& domain) {
    ::rosa::behavior::grpc::SkillExecutionGatewayResumeChildRequest wire;
    wire.set_child_execution_id(domain.childExecutionId);
    wire.set_parent_execution_id(domain.parentExecutionId);
    wire.set_session_id(domain.sessionId);
    return wire;
}

::tl::expected<
    ::tl::expected<void, ::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError,
                                         ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>,
    TransportFailure>
decodeSkillExecutionGatewayResumeChildResponse(
    const ::rosa::behavior::grpc::SkillExecutionGatewayResumeChildResponse& wire) {
    if (wire.result_case() == ::rosa::behavior::grpc::SkillExecutionGatewayResumeChildResponse::kError) {
        auto decoded = decodeSkillExecutionGatewayResumeChildError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<void,
                              ::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError,
                                              ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>(
            ::tl::unexpected(::std::move(*decoded)));
    }
    return ::tl::expected<void,
                          ::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError,
                                          ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>();
}

::rosa::behavior::grpc::SkillExecutionGatewayResumeChildResponse encodeSkillExecutionGatewayResumeChildResponse(
    const ::tl::expected<
        void, ::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError,
                              ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>& domain) {
    ::rosa::behavior::grpc::SkillExecutionGatewayResumeChildResponse wire;
    if (domain.has_value()) {
        // A void success sets no arm.
    } else {
        *wire.mutable_error() = encodeSkillExecutionGatewayResumeChildError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError, ::rosa::behavior::StartChildSkillError,
                               ::rosa::TransportError>,
               TransportFailure>
decodeSkillExecutionGatewayStartChildError(const ::rosa::behavior::grpc::SkillExecutionGatewayStartChildError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::behavior::grpc::SkillExecutionGatewayStartChildError::kSkillHostSessionError: {
        auto reason = decodeSkillHostSessionError(
            static_cast<::rosa::behavior::grpc::SkillHostSessionError>(wire.skill_host_session_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError, ::rosa::behavior::StartChildSkillError,
                               ::rosa::TransportError>(::std::move(*reason), wire.code(), wire.message());
    }
    case ::rosa::behavior::grpc::SkillExecutionGatewayStartChildError::kStartChildSkillError: {
        auto reason = decodeStartChildSkillError(
            static_cast<::rosa::behavior::grpc::StartChildSkillError>(wire.start_child_skill_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError, ::rosa::behavior::StartChildSkillError,
                               ::rosa::TransportError>(::std::move(*reason), wire.code(), wire.message());
    }
    case ::rosa::behavior::grpc::SkillExecutionGatewayStartChildError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::behavior::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError, ::rosa::behavior::StartChildSkillError,
                               ::rosa::TransportError>(::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::behavior::grpc::SkillExecutionGatewayStartChildError encodeSkillExecutionGatewayStartChildError(
    const ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError, ::rosa::behavior::StartChildSkillError,
                          ::rosa::TransportError>& domain) {
    ::rosa::behavior::grpc::SkillExecutionGatewayStartChildError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::behavior::detail::SkillHostSessionError>()) {
        wire.set_skill_host_session_error(
            encodeSkillHostSessionError(*domain.getIf<::rosa::behavior::detail::SkillHostSessionError>()));
    }
    if (domain.holds<::rosa::behavior::StartChildSkillError>()) {
        wire.set_start_child_skill_error(
            encodeStartChildSkillError(*domain.getIf<::rosa::behavior::StartChildSkillError>()));
    }
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<SkillExecutionGatewayStartChildRequestArguments, TransportFailure>
decodeSkillExecutionGatewayStartChildRequest(
    const ::rosa::behavior::grpc::SkillExecutionGatewayStartChildRequest& wire) {
    SkillExecutionGatewayStartChildRequestArguments decoded;
    if (wire.has_instruction()) {
        decoded.instruction = wire.instruction();
    }
    decoded.parentExecutionId = wire.parent_execution_id();
    decoded.sessionId = wire.session_id();
    if (!wire.has_skill_ref()) {
        return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field skill_ref"));
    }
    auto skill_ref_value = decodeSkillRef(wire.skill_ref());
    if (!skill_ref_value) {
        return ::tl::unexpected(decodeAt(skill_ref_value.error(), "skill_ref"));
    }
    decoded.skillRef = ::std::move(*skill_ref_value);
    return decoded;
}

::rosa::behavior::grpc::SkillExecutionGatewayStartChildRequest encodeSkillExecutionGatewayStartChildRequest(
    const SkillExecutionGatewayStartChildRequestArguments& domain) {
    ::rosa::behavior::grpc::SkillExecutionGatewayStartChildRequest wire;
    if (domain.instruction) {
        wire.set_instruction(*domain.instruction);
    }
    wire.set_parent_execution_id(domain.parentExecutionId);
    wire.set_session_id(domain.sessionId);
    *wire.mutable_skill_ref() = encodeSkillRef(domain.skillRef);
    return wire;
}

::tl::expected<::tl::expected<::rosa::behavior::SkillExecution,
                              ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                              ::rosa::behavior::StartChildSkillError, ::rosa::TransportError>>,
               TransportFailure>
decodeSkillExecutionGatewayStartChildResponse(
    const ::rosa::behavior::grpc::SkillExecutionGatewayStartChildResponse& wire) {
    if (wire.result_case() == ::rosa::behavior::grpc::SkillExecutionGatewayStartChildResponse::kError) {
        auto decoded = decodeSkillExecutionGatewayStartChildError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<::rosa::behavior::SkillExecution,
                              ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                              ::rosa::behavior::StartChildSkillError, ::rosa::TransportError>>(
            ::tl::unexpected(::std::move(*decoded)));
    }
    ::rosa::behavior::SkillExecution decoded;
    if (!wire.has_ok()) {
        return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field ok"));
    }
    auto ok_value = decodeSkillExecution(wire.ok());
    if (!ok_value) {
        return ::tl::unexpected(decodeAt(ok_value.error(), "ok"));
    }
    decoded = ::std::move(*ok_value);
    return ::tl::expected<::rosa::behavior::SkillExecution,
                          ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                          ::rosa::behavior::StartChildSkillError, ::rosa::TransportError>>(
        ::std::move(decoded));
}

::rosa::behavior::grpc::SkillExecutionGatewayStartChildResponse encodeSkillExecutionGatewayStartChildResponse(
    const ::tl::expected<::rosa::behavior::SkillExecution,
                         ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                         ::rosa::behavior::StartChildSkillError, ::rosa::TransportError>>& domain) {
    ::rosa::behavior::grpc::SkillExecutionGatewayStartChildResponse wire;
    if (domain.has_value()) {
        *wire.mutable_ok() = encodeSkillExecution(domain.value());
    } else {
        *wire.mutable_error() = encodeSkillExecutionGatewayStartChildError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError,
                               ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>,
               TransportFailure>
decodeSkillExecutionGatewayStopChildError(const ::rosa::behavior::grpc::SkillExecutionGatewayStopChildError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::behavior::grpc::SkillExecutionGatewayStopChildError::kChildSkillSchedulingError: {
        auto reason = decodeChildSkillSchedulingError(
            static_cast<::rosa::behavior::grpc::ChildSkillSchedulingError>(wire.child_skill_scheduling_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError,
                               ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    case ::rosa::behavior::grpc::SkillExecutionGatewayStopChildError::kSkillHostSessionError: {
        auto reason = decodeSkillHostSessionError(
            static_cast<::rosa::behavior::grpc::SkillHostSessionError>(wire.skill_host_session_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError,
                               ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    case ::rosa::behavior::grpc::SkillExecutionGatewayStopChildError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::behavior::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError,
                               ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::behavior::grpc::SkillExecutionGatewayStopChildError encodeSkillExecutionGatewayStopChildError(
    const ::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError, ::rosa::behavior::detail::SkillHostSessionError,
                          ::rosa::TransportError>& domain) {
    ::rosa::behavior::grpc::SkillExecutionGatewayStopChildError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::behavior::ChildSkillSchedulingError>()) {
        wire.set_child_skill_scheduling_error(
            encodeChildSkillSchedulingError(*domain.getIf<::rosa::behavior::ChildSkillSchedulingError>()));
    }
    if (domain.holds<::rosa::behavior::detail::SkillHostSessionError>()) {
        wire.set_skill_host_session_error(
            encodeSkillHostSessionError(*domain.getIf<::rosa::behavior::detail::SkillHostSessionError>()));
    }
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<SkillExecutionGatewayStopChildRequestArguments, TransportFailure>
decodeSkillExecutionGatewayStopChildRequest(const ::rosa::behavior::grpc::SkillExecutionGatewayStopChildRequest& wire) {
    SkillExecutionGatewayStopChildRequestArguments decoded;
    decoded.childExecutionId = wire.child_execution_id();
    decoded.parentExecutionId = wire.parent_execution_id();
    decoded.sessionId = wire.session_id();
    return decoded;
}

::rosa::behavior::grpc::SkillExecutionGatewayStopChildRequest encodeSkillExecutionGatewayStopChildRequest(
    const SkillExecutionGatewayStopChildRequestArguments& domain) {
    ::rosa::behavior::grpc::SkillExecutionGatewayStopChildRequest wire;
    wire.set_child_execution_id(domain.childExecutionId);
    wire.set_parent_execution_id(domain.parentExecutionId);
    wire.set_session_id(domain.sessionId);
    return wire;
}

::tl::expected<
    ::tl::expected<void, ::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError,
                                         ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>,
    TransportFailure>
decodeSkillExecutionGatewayStopChildResponse(
    const ::rosa::behavior::grpc::SkillExecutionGatewayStopChildResponse& wire) {
    if (wire.result_case() == ::rosa::behavior::grpc::SkillExecutionGatewayStopChildResponse::kError) {
        auto decoded = decodeSkillExecutionGatewayStopChildError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<void,
                              ::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError,
                                              ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>(
            ::tl::unexpected(::std::move(*decoded)));
    }
    return ::tl::expected<void,
                          ::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError,
                                          ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>();
}

::rosa::behavior::grpc::SkillExecutionGatewayStopChildResponse encodeSkillExecutionGatewayStopChildResponse(
    const ::tl::expected<
        void, ::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError,
                              ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>& domain) {
    ::rosa::behavior::grpc::SkillExecutionGatewayStopChildResponse wire;
    if (domain.has_value()) {
        // A void success sets no arm.
    } else {
        *wire.mutable_error() = encodeSkillExecutionGatewayStopChildError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::behavior::SkillExecutionStarter, TransportFailure> decodeSkillExecutionStarter(
    const ::rosa::behavior::grpc::SkillExecutionStarter& wire) {
    ::rosa::behavior::SkillExecutionStarter decoded;
    if (wire.has_actor_id()) {
        decoded.actorId = wire.actor_id();
    }
    auto kind_value = decodeSkillStarterKind(static_cast<::rosa::behavior::grpc::SkillStarterKind>(wire.kind()));
    if (!kind_value) {
        return ::tl::unexpected(decodeAt(kind_value.error(), "kind"));
    }
    decoded.kind = ::std::move(*kind_value);
    return decoded;
}

::rosa::behavior::grpc::SkillExecutionStarter encodeSkillExecutionStarter(
    const ::rosa::behavior::SkillExecutionStarter& domain) {
    ::rosa::behavior::grpc::SkillExecutionStarter wire;
    if (domain.actorId) {
        wire.set_actor_id(*domain.actorId);
    }
    wire.set_kind(encodeSkillStarterKind(domain.kind));
    return wire;
}

::tl::expected<::rosa::behavior::SkillFailure, TransportFailure> decodeSkillFailure(
    const ::rosa::behavior::grpc::SkillFailure& wire) {
    ::rosa::behavior::SkillFailure decoded;
    auto kind_value = decodeSkillFailureKind(static_cast<::rosa::behavior::grpc::SkillFailureKind>(wire.kind()));
    if (!kind_value) {
        return ::tl::unexpected(decodeAt(kind_value.error(), "kind"));
    }
    decoded.kind = ::std::move(*kind_value);
    if (wire.has_skill_failure()) {
        decoded.skillFailure = wire.skill_failure();
    }
    if (wire.has_system_reason()) {
        auto system_reason_value = decodeSkillSystemFailureReason(
            static_cast<::rosa::behavior::grpc::SkillSystemFailureReason>(wire.system_reason()));
        if (!system_reason_value) {
            return ::tl::unexpected(decodeAt(system_reason_value.error(), "system_reason"));
        }
        decoded.systemReason = ::std::move(*system_reason_value);
    }
    return decoded;
}

::rosa::behavior::grpc::SkillFailure encodeSkillFailure(const ::rosa::behavior::SkillFailure& domain) {
    ::rosa::behavior::grpc::SkillFailure wire;
    wire.set_kind(encodeSkillFailureKind(domain.kind));
    if (domain.skillFailure) {
        wire.set_skill_failure(*domain.skillFailure);
    }
    if (domain.systemReason) {
        wire.set_system_reason(encodeSkillSystemFailureReason(*domain.systemReason));
    }
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                               ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>,
               TransportFailure>
decodeSkillHostNotifyEStopError(const ::rosa::behavior::grpc::SkillHostNotifyEStopError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::behavior::grpc::SkillHostNotifyEStopError::kControlSkillExecutionError: {
        auto reason = decodeControlSkillExecutionError(
            static_cast<::rosa::behavior::grpc::ControlSkillExecutionError>(wire.control_skill_execution_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                               ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    case ::rosa::behavior::grpc::SkillHostNotifyEStopError::kSkillHostSessionError: {
        auto reason = decodeSkillHostSessionError(
            static_cast<::rosa::behavior::grpc::SkillHostSessionError>(wire.skill_host_session_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                               ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    case ::rosa::behavior::grpc::SkillHostNotifyEStopError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::behavior::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                               ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::behavior::grpc::SkillHostNotifyEStopError encodeSkillHostNotifyEStopError(
    const ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                          ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>& domain) {
    ::rosa::behavior::grpc::SkillHostNotifyEStopError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::behavior::detail::ControlSkillExecutionError>()) {
        wire.set_control_skill_execution_error(
            encodeControlSkillExecutionError(*domain.getIf<::rosa::behavior::detail::ControlSkillExecutionError>()));
    }
    if (domain.holds<::rosa::behavior::detail::SkillHostSessionError>()) {
        wire.set_skill_host_session_error(
            encodeSkillHostSessionError(*domain.getIf<::rosa::behavior::detail::SkillHostSessionError>()));
    }
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<SkillHostNotifyEStopRequestArguments, TransportFailure> decodeSkillHostNotifyEStopRequest(
    const ::rosa::behavior::grpc::SkillHostNotifyEStopRequest& wire) {
    SkillHostNotifyEStopRequestArguments decoded;
    auto action_value = decodeEStopAction(static_cast<::rosa::behavior::grpc::EStopAction>(wire.action()));
    if (!action_value) {
        return ::tl::unexpected(decodeAt(action_value.error(), "action"));
    }
    decoded.action = ::std::move(*action_value);
    decoded.executionId = wire.execution_id();
    decoded.sessionId = wire.session_id();
    return decoded;
}

::rosa::behavior::grpc::SkillHostNotifyEStopRequest encodeSkillHostNotifyEStopRequest(
    const SkillHostNotifyEStopRequestArguments& domain) {
    ::rosa::behavior::grpc::SkillHostNotifyEStopRequest wire;
    wire.set_action(encodeEStopAction(domain.action));
    wire.set_execution_id(domain.executionId);
    wire.set_session_id(domain.sessionId);
    return wire;
}

::tl::expected<
    ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                                         ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>,
    TransportFailure>
decodeSkillHostNotifyEStopResponse(const ::rosa::behavior::grpc::SkillHostNotifyEStopResponse& wire) {
    if (wire.result_case() == ::rosa::behavior::grpc::SkillHostNotifyEStopResponse::kError) {
        auto decoded = decodeSkillHostNotifyEStopError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<void,
                              ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                                              ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>(
            ::tl::unexpected(::std::move(*decoded)));
    }
    return ::tl::expected<void,
                          ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                                          ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>();
}

::rosa::behavior::grpc::SkillHostNotifyEStopResponse encodeSkillHostNotifyEStopResponse(
    const ::tl::expected<
        void, ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                              ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>& domain) {
    ::rosa::behavior::grpc::SkillHostNotifyEStopResponse wire;
    if (domain.has_value()) {
        // A void success sets no arm.
    } else {
        *wire.mutable_error() = encodeSkillHostNotifyEStopError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                               ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>,
               TransportFailure>
decodeSkillHostPauseExecutionError(const ::rosa::behavior::grpc::SkillHostPauseExecutionError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::behavior::grpc::SkillHostPauseExecutionError::kControlSkillExecutionError: {
        auto reason = decodeControlSkillExecutionError(
            static_cast<::rosa::behavior::grpc::ControlSkillExecutionError>(wire.control_skill_execution_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                               ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    case ::rosa::behavior::grpc::SkillHostPauseExecutionError::kSkillHostSessionError: {
        auto reason = decodeSkillHostSessionError(
            static_cast<::rosa::behavior::grpc::SkillHostSessionError>(wire.skill_host_session_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                               ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    case ::rosa::behavior::grpc::SkillHostPauseExecutionError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::behavior::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                               ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::behavior::grpc::SkillHostPauseExecutionError encodeSkillHostPauseExecutionError(
    const ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                          ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>& domain) {
    ::rosa::behavior::grpc::SkillHostPauseExecutionError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::behavior::detail::ControlSkillExecutionError>()) {
        wire.set_control_skill_execution_error(
            encodeControlSkillExecutionError(*domain.getIf<::rosa::behavior::detail::ControlSkillExecutionError>()));
    }
    if (domain.holds<::rosa::behavior::detail::SkillHostSessionError>()) {
        wire.set_skill_host_session_error(
            encodeSkillHostSessionError(*domain.getIf<::rosa::behavior::detail::SkillHostSessionError>()));
    }
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<SkillHostPauseExecutionRequestArguments, TransportFailure> decodeSkillHostPauseExecutionRequest(
    const ::rosa::behavior::grpc::SkillHostPauseExecutionRequest& wire) {
    SkillHostPauseExecutionRequestArguments decoded;
    decoded.executionId = wire.execution_id();
    decoded.sessionId = wire.session_id();
    return decoded;
}

::rosa::behavior::grpc::SkillHostPauseExecutionRequest encodeSkillHostPauseExecutionRequest(
    const SkillHostPauseExecutionRequestArguments& domain) {
    ::rosa::behavior::grpc::SkillHostPauseExecutionRequest wire;
    wire.set_execution_id(domain.executionId);
    wire.set_session_id(domain.sessionId);
    return wire;
}

::tl::expected<::tl::expected<::std::chrono::duration<int64_t, ::std::nano>,
                              ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                                              ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>,
               TransportFailure>
decodeSkillHostPauseExecutionResponse(const ::rosa::behavior::grpc::SkillHostPauseExecutionResponse& wire) {
    if (wire.result_case() == ::rosa::behavior::grpc::SkillHostPauseExecutionResponse::kError) {
        auto decoded = decodeSkillHostPauseExecutionError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<::std::chrono::duration<int64_t, ::std::nano>,
                              ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                                              ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>(
            ::tl::unexpected(::std::move(*decoded)));
    }
    ::std::chrono::duration<int64_t, ::std::nano> decoded;
    if (!wire.has_ok()) {
        return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field ok"));
    }
    decoded = ::std::chrono::duration<int64_t, ::std::nano>(wire.ok());
    return ::tl::expected<::std::chrono::duration<int64_t, ::std::nano>,
                          ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                                          ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>(
        ::std::move(decoded));
}

::rosa::behavior::grpc::SkillHostPauseExecutionResponse encodeSkillHostPauseExecutionResponse(
    const ::tl::expected<::std::chrono::duration<int64_t, ::std::nano>,
                         ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                                         ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>&
        domain) {
    ::rosa::behavior::grpc::SkillHostPauseExecutionResponse wire;
    if (domain.has_value()) {
        wire.set_ok(::std::chrono::duration_cast<::std::chrono::nanoseconds>((domain.value())).count());
    } else {
        *wire.mutable_error() = encodeSkillHostPauseExecutionError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::behavior::detail::RestoreSkillExecutionError,
                               ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>,
               TransportFailure>
decodeSkillHostRestoreExecutionError(const ::rosa::behavior::grpc::SkillHostRestoreExecutionError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::behavior::grpc::SkillHostRestoreExecutionError::kRestoreSkillExecutionError: {
        auto reason = decodeRestoreSkillExecutionError(
            static_cast<::rosa::behavior::grpc::RestoreSkillExecutionError>(wire.restore_skill_execution_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::detail::RestoreSkillExecutionError,
                               ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    case ::rosa::behavior::grpc::SkillHostRestoreExecutionError::kSkillHostSessionError: {
        auto reason = decodeSkillHostSessionError(
            static_cast<::rosa::behavior::grpc::SkillHostSessionError>(wire.skill_host_session_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::detail::RestoreSkillExecutionError,
                               ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    case ::rosa::behavior::grpc::SkillHostRestoreExecutionError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::behavior::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::detail::RestoreSkillExecutionError,
                               ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::behavior::grpc::SkillHostRestoreExecutionError encodeSkillHostRestoreExecutionError(
    const ::rosa::Failure<::rosa::behavior::detail::RestoreSkillExecutionError,
                          ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>& domain) {
    ::rosa::behavior::grpc::SkillHostRestoreExecutionError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::behavior::detail::RestoreSkillExecutionError>()) {
        wire.set_restore_skill_execution_error(
            encodeRestoreSkillExecutionError(*domain.getIf<::rosa::behavior::detail::RestoreSkillExecutionError>()));
    }
    if (domain.holds<::rosa::behavior::detail::SkillHostSessionError>()) {
        wire.set_skill_host_session_error(
            encodeSkillHostSessionError(*domain.getIf<::rosa::behavior::detail::SkillHostSessionError>()));
    }
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<SkillHostRestoreExecutionRequestArguments, TransportFailure> decodeSkillHostRestoreExecutionRequest(
    const ::rosa::behavior::grpc::SkillHostRestoreExecutionRequest& wire) {
    SkillHostRestoreExecutionRequestArguments decoded;
    if (!wire.has_execution()) {
        return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field execution"));
    }
    auto execution_value = decodeSkillExecution(wire.execution());
    if (!execution_value) {
        return ::tl::unexpected(decodeAt(execution_value.error(), "execution"));
    }
    decoded.execution = ::std::move(*execution_value);
    decoded.sessionId = wire.session_id();
    return decoded;
}

::rosa::behavior::grpc::SkillHostRestoreExecutionRequest encodeSkillHostRestoreExecutionRequest(
    const SkillHostRestoreExecutionRequestArguments& domain) {
    ::rosa::behavior::grpc::SkillHostRestoreExecutionRequest wire;
    *wire.mutable_execution() = encodeSkillExecution(domain.execution);
    wire.set_session_id(domain.sessionId);
    return wire;
}

::tl::expected<
    ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::RestoreSkillExecutionError,
                                         ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>,
    TransportFailure>
decodeSkillHostRestoreExecutionResponse(const ::rosa::behavior::grpc::SkillHostRestoreExecutionResponse& wire) {
    if (wire.result_case() == ::rosa::behavior::grpc::SkillHostRestoreExecutionResponse::kError) {
        auto decoded = decodeSkillHostRestoreExecutionError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<void,
                              ::rosa::Failure<::rosa::behavior::detail::RestoreSkillExecutionError,
                                              ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>(
            ::tl::unexpected(::std::move(*decoded)));
    }
    return ::tl::expected<void,
                          ::rosa::Failure<::rosa::behavior::detail::RestoreSkillExecutionError,
                                          ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>();
}

::rosa::behavior::grpc::SkillHostRestoreExecutionResponse encodeSkillHostRestoreExecutionResponse(
    const ::tl::expected<
        void, ::rosa::Failure<::rosa::behavior::detail::RestoreSkillExecutionError,
                              ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>& domain) {
    ::rosa::behavior::grpc::SkillHostRestoreExecutionResponse wire;
    if (domain.has_value()) {
        // A void success sets no arm.
    } else {
        *wire.mutable_error() = encodeSkillHostRestoreExecutionError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                               ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>,
               TransportFailure>
decodeSkillHostResumeExecutionError(const ::rosa::behavior::grpc::SkillHostResumeExecutionError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::behavior::grpc::SkillHostResumeExecutionError::kControlSkillExecutionError: {
        auto reason = decodeControlSkillExecutionError(
            static_cast<::rosa::behavior::grpc::ControlSkillExecutionError>(wire.control_skill_execution_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                               ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    case ::rosa::behavior::grpc::SkillHostResumeExecutionError::kSkillHostSessionError: {
        auto reason = decodeSkillHostSessionError(
            static_cast<::rosa::behavior::grpc::SkillHostSessionError>(wire.skill_host_session_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                               ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    case ::rosa::behavior::grpc::SkillHostResumeExecutionError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::behavior::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                               ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::behavior::grpc::SkillHostResumeExecutionError encodeSkillHostResumeExecutionError(
    const ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                          ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>& domain) {
    ::rosa::behavior::grpc::SkillHostResumeExecutionError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::behavior::detail::ControlSkillExecutionError>()) {
        wire.set_control_skill_execution_error(
            encodeControlSkillExecutionError(*domain.getIf<::rosa::behavior::detail::ControlSkillExecutionError>()));
    }
    if (domain.holds<::rosa::behavior::detail::SkillHostSessionError>()) {
        wire.set_skill_host_session_error(
            encodeSkillHostSessionError(*domain.getIf<::rosa::behavior::detail::SkillHostSessionError>()));
    }
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<SkillHostResumeExecutionRequestArguments, TransportFailure> decodeSkillHostResumeExecutionRequest(
    const ::rosa::behavior::grpc::SkillHostResumeExecutionRequest& wire) {
    SkillHostResumeExecutionRequestArguments decoded;
    decoded.executionId = wire.execution_id();
    decoded.sessionId = wire.session_id();
    return decoded;
}

::rosa::behavior::grpc::SkillHostResumeExecutionRequest encodeSkillHostResumeExecutionRequest(
    const SkillHostResumeExecutionRequestArguments& domain) {
    ::rosa::behavior::grpc::SkillHostResumeExecutionRequest wire;
    wire.set_execution_id(domain.executionId);
    wire.set_session_id(domain.sessionId);
    return wire;
}

::tl::expected<
    ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                                         ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>,
    TransportFailure>
decodeSkillHostResumeExecutionResponse(const ::rosa::behavior::grpc::SkillHostResumeExecutionResponse& wire) {
    if (wire.result_case() == ::rosa::behavior::grpc::SkillHostResumeExecutionResponse::kError) {
        auto decoded = decodeSkillHostResumeExecutionError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<void,
                              ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                                              ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>(
            ::tl::unexpected(::std::move(*decoded)));
    }
    return ::tl::expected<void,
                          ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                                          ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>();
}

::rosa::behavior::grpc::SkillHostResumeExecutionResponse encodeSkillHostResumeExecutionResponse(
    const ::tl::expected<
        void, ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                              ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>& domain) {
    ::rosa::behavior::grpc::SkillHostResumeExecutionResponse wire;
    if (domain.has_value()) {
        // A void success sets no arm.
    } else {
        *wire.mutable_error() = encodeSkillHostResumeExecutionError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                               ::rosa::behavior::detail::StartSkillExecutionError, ::rosa::TransportError>,
               TransportFailure>
decodeSkillHostStartExecutionError(const ::rosa::behavior::grpc::SkillHostStartExecutionError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::behavior::grpc::SkillHostStartExecutionError::kSkillHostSessionError: {
        auto reason = decodeSkillHostSessionError(
            static_cast<::rosa::behavior::grpc::SkillHostSessionError>(wire.skill_host_session_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                               ::rosa::behavior::detail::StartSkillExecutionError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    case ::rosa::behavior::grpc::SkillHostStartExecutionError::kStartSkillExecutionError: {
        auto reason = decodeStartSkillExecutionError(
            static_cast<::rosa::behavior::grpc::StartSkillExecutionError>(wire.start_skill_execution_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                               ::rosa::behavior::detail::StartSkillExecutionError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    case ::rosa::behavior::grpc::SkillHostStartExecutionError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::behavior::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                               ::rosa::behavior::detail::StartSkillExecutionError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::behavior::grpc::SkillHostStartExecutionError encodeSkillHostStartExecutionError(
    const ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                          ::rosa::behavior::detail::StartSkillExecutionError, ::rosa::TransportError>& domain) {
    ::rosa::behavior::grpc::SkillHostStartExecutionError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::behavior::detail::SkillHostSessionError>()) {
        wire.set_skill_host_session_error(
            encodeSkillHostSessionError(*domain.getIf<::rosa::behavior::detail::SkillHostSessionError>()));
    }
    if (domain.holds<::rosa::behavior::detail::StartSkillExecutionError>()) {
        wire.set_start_skill_execution_error(
            encodeStartSkillExecutionError(*domain.getIf<::rosa::behavior::detail::StartSkillExecutionError>()));
    }
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<SkillHostStartExecutionRequestArguments, TransportFailure> decodeSkillHostStartExecutionRequest(
    const ::rosa::behavior::grpc::SkillHostStartExecutionRequest& wire) {
    SkillHostStartExecutionRequestArguments decoded;
    if (!wire.has_execution()) {
        return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field execution"));
    }
    auto execution_value = decodeSkillExecution(wire.execution());
    if (!execution_value) {
        return ::tl::unexpected(decodeAt(execution_value.error(), "execution"));
    }
    decoded.execution = ::std::move(*execution_value);
    decoded.sessionId = wire.session_id();
    return decoded;
}

::rosa::behavior::grpc::SkillHostStartExecutionRequest encodeSkillHostStartExecutionRequest(
    const SkillHostStartExecutionRequestArguments& domain) {
    ::rosa::behavior::grpc::SkillHostStartExecutionRequest wire;
    *wire.mutable_execution() = encodeSkillExecution(domain.execution);
    wire.set_session_id(domain.sessionId);
    return wire;
}

::tl::expected<
    ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                         ::rosa::behavior::detail::StartSkillExecutionError, ::rosa::TransportError>>,
    TransportFailure>
decodeSkillHostStartExecutionResponse(const ::rosa::behavior::grpc::SkillHostStartExecutionResponse& wire) {
    if (wire.result_case() == ::rosa::behavior::grpc::SkillHostStartExecutionResponse::kError) {
        auto decoded = decodeSkillHostStartExecutionError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<
            void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                  ::rosa::behavior::detail::StartSkillExecutionError, ::rosa::TransportError>>(
            ::tl::unexpected(::std::move(*decoded)));
    }
    return ::tl::expected<
        void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                              ::rosa::behavior::detail::StartSkillExecutionError, ::rosa::TransportError>>();
}

::rosa::behavior::grpc::SkillHostStartExecutionResponse encodeSkillHostStartExecutionResponse(
    const ::tl::expected<
        void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                              ::rosa::behavior::detail::StartSkillExecutionError, ::rosa::TransportError>>& domain) {
    ::rosa::behavior::grpc::SkillHostStartExecutionResponse wire;
    if (domain.has_value()) {
        // A void success sets no arm.
    } else {
        *wire.mutable_error() = encodeSkillHostStartExecutionError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                               ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>,
               TransportFailure>
decodeSkillHostStopExecutionError(const ::rosa::behavior::grpc::SkillHostStopExecutionError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::behavior::grpc::SkillHostStopExecutionError::kControlSkillExecutionError: {
        auto reason = decodeControlSkillExecutionError(
            static_cast<::rosa::behavior::grpc::ControlSkillExecutionError>(wire.control_skill_execution_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                               ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    case ::rosa::behavior::grpc::SkillHostStopExecutionError::kSkillHostSessionError: {
        auto reason = decodeSkillHostSessionError(
            static_cast<::rosa::behavior::grpc::SkillHostSessionError>(wire.skill_host_session_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                               ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    case ::rosa::behavior::grpc::SkillHostStopExecutionError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::behavior::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                               ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::behavior::grpc::SkillHostStopExecutionError encodeSkillHostStopExecutionError(
    const ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                          ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>& domain) {
    ::rosa::behavior::grpc::SkillHostStopExecutionError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::behavior::detail::ControlSkillExecutionError>()) {
        wire.set_control_skill_execution_error(
            encodeControlSkillExecutionError(*domain.getIf<::rosa::behavior::detail::ControlSkillExecutionError>()));
    }
    if (domain.holds<::rosa::behavior::detail::SkillHostSessionError>()) {
        wire.set_skill_host_session_error(
            encodeSkillHostSessionError(*domain.getIf<::rosa::behavior::detail::SkillHostSessionError>()));
    }
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<SkillHostStopExecutionRequestArguments, TransportFailure> decodeSkillHostStopExecutionRequest(
    const ::rosa::behavior::grpc::SkillHostStopExecutionRequest& wire) {
    SkillHostStopExecutionRequestArguments decoded;
    decoded.executionId = wire.execution_id();
    decoded.sessionId = wire.session_id();
    return decoded;
}

::rosa::behavior::grpc::SkillHostStopExecutionRequest encodeSkillHostStopExecutionRequest(
    const SkillHostStopExecutionRequestArguments& domain) {
    ::rosa::behavior::grpc::SkillHostStopExecutionRequest wire;
    wire.set_execution_id(domain.executionId);
    wire.set_session_id(domain.sessionId);
    return wire;
}

::tl::expected<::tl::expected<::std::chrono::duration<int64_t, ::std::nano>,
                              ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                                              ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>,
               TransportFailure>
decodeSkillHostStopExecutionResponse(const ::rosa::behavior::grpc::SkillHostStopExecutionResponse& wire) {
    if (wire.result_case() == ::rosa::behavior::grpc::SkillHostStopExecutionResponse::kError) {
        auto decoded = decodeSkillHostStopExecutionError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<::std::chrono::duration<int64_t, ::std::nano>,
                              ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                                              ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>(
            ::tl::unexpected(::std::move(*decoded)));
    }
    ::std::chrono::duration<int64_t, ::std::nano> decoded;
    if (!wire.has_ok()) {
        return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field ok"));
    }
    decoded = ::std::chrono::duration<int64_t, ::std::nano>(wire.ok());
    return ::tl::expected<::std::chrono::duration<int64_t, ::std::nano>,
                          ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                                          ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>(
        ::std::move(decoded));
}

::rosa::behavior::grpc::SkillHostStopExecutionResponse encodeSkillHostStopExecutionResponse(
    const ::tl::expected<::std::chrono::duration<int64_t, ::std::nano>,
                         ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                                         ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>&
        domain) {
    ::rosa::behavior::grpc::SkillHostStopExecutionResponse wire;
    if (domain.has_value()) {
        wire.set_ok(::std::chrono::duration_cast<::std::chrono::nanoseconds>((domain.value())).count());
    } else {
        *wire.mutable_error() = encodeSkillHostStopExecutionError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::behavior::SkillKey, TransportFailure> decodeSkillKey(
    const ::rosa::behavior::grpc::SkillKey& wire) {
    ::rosa::behavior::SkillKey decoded;
    decoded.packageId = wire.package_id();
    decoded.skillId = wire.skill_id();
    return decoded;
}

::rosa::behavior::grpc::SkillKey encodeSkillKey(const ::rosa::behavior::SkillKey& domain) {
    ::rosa::behavior::grpc::SkillKey wire;
    wire.set_package_id(domain.packageId);
    wire.set_skill_id(domain.skillId);
    return wire;
}

::tl::expected<::rosa::behavior::SkillMetadata, TransportFailure> decodeSkillMetadata(
    const ::rosa::behavior::grpc::SkillMetadata& wire) {
    ::rosa::behavior::SkillMetadata decoded;
    if (wire.has_failure_result_schema()) {
        decoded.failureResultSchema = wire.failure_result_schema();
    }
    if (wire.has_instruction_schema()) {
        decoded.instructionSchema = wire.instruction_schema();
    }
    if (wire.has_maximum_instances()) {
        decoded.maximumInstances = wire.maximum_instances();
    }
    if (wire.has_progress_schema()) {
        decoded.progressSchema = wire.progress_schema();
    }
    decoded.skillId = wire.skill_id();
    if (wire.has_success_result_schema()) {
        decoded.successResultSchema = wire.success_result_schema();
    }
    decoded.supportsPause = wire.supports_pause();
    decoded.supportsRestore = wire.supports_restore();
    {
        auto checked = decodeSetChecked<::std::string>(
            wire.tags(), [](const ::std::string& value) -> ::tl::expected<::std::string, TransportFailure> {
                return ::tl::expected<::std::string, TransportFailure>(value);
            });
        if (!checked) {
            return ::tl::unexpected(decodeAt(checked.error(), "tags"));
        }
        decoded.tags = ::std::move(*checked);
    }
    if (wire.has_version()) {
        decoded.version = wire.version();
    }
    if (wire.has_view_route()) {
        decoded.viewRoute = wire.view_route();
    }
    return decoded;
}

::rosa::behavior::grpc::SkillMetadata encodeSkillMetadata(const ::rosa::behavior::SkillMetadata& domain) {
    ::rosa::behavior::grpc::SkillMetadata wire;
    if (domain.failureResultSchema) {
        wire.set_failure_result_schema(*domain.failureResultSchema);
    }
    if (domain.instructionSchema) {
        wire.set_instruction_schema(*domain.instructionSchema);
    }
    if (domain.maximumInstances) {
        wire.set_maximum_instances(*domain.maximumInstances);
    }
    if (domain.progressSchema) {
        wire.set_progress_schema(*domain.progressSchema);
    }
    wire.set_skill_id(domain.skillId);
    if (domain.successResultSchema) {
        wire.set_success_result_schema(*domain.successResultSchema);
    }
    wire.set_supports_pause(domain.supportsPause);
    wire.set_supports_restore(domain.supportsRestore);
    for (const auto& item : domain.tags) {
        wire.add_tags(item);
    }
    if (domain.version) {
        wire.set_version(*domain.version);
    }
    if (domain.viewRoute) {
        wire.set_view_route(*domain.viewRoute);
    }
    return wire;
}

::tl::expected<::rosa::behavior::SkillRef, TransportFailure> decodeSkillRef(
    const ::rosa::behavior::grpc::SkillRef& wire) {
    ::rosa::behavior::SkillRef decoded;
    decoded.packageId = wire.package_id();
    decoded.skillId = wire.skill_id();
    if (wire.has_version()) {
        decoded.version = wire.version();
    }
    return decoded;
}

::rosa::behavior::grpc::SkillRef encodeSkillRef(const ::rosa::behavior::SkillRef& domain) {
    ::rosa::behavior::grpc::SkillRef wire;
    wire.set_package_id(domain.packageId);
    wire.set_skill_id(domain.skillId);
    if (domain.version) {
        wire.set_version(*domain.version);
    }
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::behavior::detail::RegisterSkillsError, ::rosa::TransportError>, TransportFailure>
decodeSkillRegistryRegisterSkillsError(const ::rosa::behavior::grpc::SkillRegistryRegisterSkillsError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::behavior::grpc::SkillRegistryRegisterSkillsError::kRegisterSkillsError: {
        auto reason = decodeRegisterSkillsError(
            static_cast<::rosa::behavior::grpc::RegisterSkillsError>(wire.register_skills_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::detail::RegisterSkillsError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    case ::rosa::behavior::grpc::SkillRegistryRegisterSkillsError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::behavior::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::detail::RegisterSkillsError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::behavior::grpc::SkillRegistryRegisterSkillsError encodeSkillRegistryRegisterSkillsError(
    const ::rosa::Failure<::rosa::behavior::detail::RegisterSkillsError, ::rosa::TransportError>& domain) {
    ::rosa::behavior::grpc::SkillRegistryRegisterSkillsError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::behavior::detail::RegisterSkillsError>()) {
        wire.set_register_skills_error(
            encodeRegisterSkillsError(*domain.getIf<::rosa::behavior::detail::RegisterSkillsError>()));
    }
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<SkillRegistryRegisterSkillsRequestArguments, TransportFailure> decodeSkillRegistryRegisterSkillsRequest(
    const ::rosa::behavior::grpc::SkillRegistryRegisterSkillsRequest& wire) {
    SkillRegistryRegisterSkillsRequestArguments decoded;
    {
        ::std::vector<::rosa::behavior::QualifiedSkillMetadata> collected;
        for (const auto& element : wire.skills()) {
            auto leaf_value = decodeQualifiedSkillMetadata(element);
            if (!leaf_value) {
                return ::tl::unexpected(
                    decodeAt(leaf_value.error(), "skills[" + ::std::to_string(collected.size()) + "]"));
            }
            collected.push_back(::std::move(*leaf_value));
        }
        decoded.skills = ::std::move(collected);
    }
    return decoded;
}

::rosa::behavior::grpc::SkillRegistryRegisterSkillsRequest encodeSkillRegistryRegisterSkillsRequest(
    const SkillRegistryRegisterSkillsRequestArguments& domain) {
    ::rosa::behavior::grpc::SkillRegistryRegisterSkillsRequest wire;
    for (const auto& item : domain.skills) {
        *wire.add_skills() = encodeQualifiedSkillMetadata(item);
    }
    return wire;
}

::tl::expected<::tl::expected<::std::string,
                              ::rosa::Failure<::rosa::behavior::detail::RegisterSkillsError, ::rosa::TransportError>>,
               TransportFailure>
decodeSkillRegistryRegisterSkillsResponse(const ::rosa::behavior::grpc::SkillRegistryRegisterSkillsResponse& wire) {
    if (wire.result_case() == ::rosa::behavior::grpc::SkillRegistryRegisterSkillsResponse::kError) {
        auto decoded = decodeSkillRegistryRegisterSkillsError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<::std::string,
                              ::rosa::Failure<::rosa::behavior::detail::RegisterSkillsError, ::rosa::TransportError>>(
            ::tl::unexpected(::std::move(*decoded)));
    }
    ::std::string decoded;
    if (!wire.has_ok()) {
        return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field ok"));
    }
    decoded = wire.ok();
    return ::tl::expected<::std::string,
                          ::rosa::Failure<::rosa::behavior::detail::RegisterSkillsError, ::rosa::TransportError>>(
        ::std::move(decoded));
}

::rosa::behavior::grpc::SkillRegistryRegisterSkillsResponse encodeSkillRegistryRegisterSkillsResponse(
    const ::tl::expected<::std::string,
                         ::rosa::Failure<::rosa::behavior::detail::RegisterSkillsError, ::rosa::TransportError>>&
        domain) {
    ::rosa::behavior::grpc::SkillRegistryRegisterSkillsResponse wire;
    if (domain.has_value()) {
        wire.set_ok(domain.value());
    } else {
        *wire.mutable_error() = encodeSkillRegistryRegisterSkillsError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::behavior::detail::ResumeSkillHostSessionError, ::rosa::TransportError>,
               TransportFailure>
decodeSkillRegistryResumeSessionError(const ::rosa::behavior::grpc::SkillRegistryResumeSessionError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::behavior::grpc::SkillRegistryResumeSessionError::kResumeSkillHostSessionError: {
        auto reason = decodeResumeSkillHostSessionError(
            static_cast<::rosa::behavior::grpc::ResumeSkillHostSessionError>(wire.resume_skill_host_session_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::detail::ResumeSkillHostSessionError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    case ::rosa::behavior::grpc::SkillRegistryResumeSessionError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::behavior::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::detail::ResumeSkillHostSessionError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::behavior::grpc::SkillRegistryResumeSessionError encodeSkillRegistryResumeSessionError(
    const ::rosa::Failure<::rosa::behavior::detail::ResumeSkillHostSessionError, ::rosa::TransportError>& domain) {
    ::rosa::behavior::grpc::SkillRegistryResumeSessionError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::behavior::detail::ResumeSkillHostSessionError>()) {
        wire.set_resume_skill_host_session_error(
            encodeResumeSkillHostSessionError(*domain.getIf<::rosa::behavior::detail::ResumeSkillHostSessionError>()));
    }
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<SkillRegistryResumeSessionRequestArguments, TransportFailure> decodeSkillRegistryResumeSessionRequest(
    const ::rosa::behavior::grpc::SkillRegistryResumeSessionRequest& wire) {
    SkillRegistryResumeSessionRequestArguments decoded;
    decoded.sessionId = wire.session_id();
    return decoded;
}

::rosa::behavior::grpc::SkillRegistryResumeSessionRequest encodeSkillRegistryResumeSessionRequest(
    const SkillRegistryResumeSessionRequestArguments& domain) {
    ::rosa::behavior::grpc::SkillRegistryResumeSessionRequest wire;
    wire.set_session_id(domain.sessionId);
    return wire;
}

::tl::expected<::tl::expected<::std::string, ::rosa::Failure<::rosa::behavior::detail::ResumeSkillHostSessionError,
                                                             ::rosa::TransportError>>,
               TransportFailure>
decodeSkillRegistryResumeSessionResponse(const ::rosa::behavior::grpc::SkillRegistryResumeSessionResponse& wire) {
    if (wire.result_case() == ::rosa::behavior::grpc::SkillRegistryResumeSessionResponse::kError) {
        auto decoded = decodeSkillRegistryResumeSessionError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<::std::string, ::rosa::Failure<::rosa::behavior::detail::ResumeSkillHostSessionError,
                                                             ::rosa::TransportError>>(
            ::tl::unexpected(::std::move(*decoded)));
    }
    ::std::string decoded;
    if (!wire.has_ok()) {
        return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field ok"));
    }
    decoded = wire.ok();
    return ::tl::expected<
        ::std::string, ::rosa::Failure<::rosa::behavior::detail::ResumeSkillHostSessionError, ::rosa::TransportError>>(
        ::std::move(decoded));
}

::rosa::behavior::grpc::SkillRegistryResumeSessionResponse encodeSkillRegistryResumeSessionResponse(
    const ::tl::expected<::std::string, ::rosa::Failure<::rosa::behavior::detail::ResumeSkillHostSessionError,
                                                        ::rosa::TransportError>>& domain) {
    ::rosa::behavior::grpc::SkillRegistryResumeSessionResponse wire;
    if (domain.has_value()) {
        wire.set_ok(domain.value());
    } else {
        *wire.mutable_error() = encodeSkillRegistryResumeSessionError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::behavior::detail::UnregisterSkillsError, ::rosa::TransportError>,
               TransportFailure>
decodeSkillRegistryUnregisterSkillsError(const ::rosa::behavior::grpc::SkillRegistryUnregisterSkillsError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::behavior::grpc::SkillRegistryUnregisterSkillsError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::behavior::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::detail::UnregisterSkillsError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    case ::rosa::behavior::grpc::SkillRegistryUnregisterSkillsError::kUnregisterSkillsError: {
        auto reason = decodeUnregisterSkillsError(
            static_cast<::rosa::behavior::grpc::UnregisterSkillsError>(wire.unregister_skills_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::detail::UnregisterSkillsError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::behavior::grpc::SkillRegistryUnregisterSkillsError encodeSkillRegistryUnregisterSkillsError(
    const ::rosa::Failure<::rosa::behavior::detail::UnregisterSkillsError, ::rosa::TransportError>& domain) {
    ::rosa::behavior::grpc::SkillRegistryUnregisterSkillsError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    if (domain.holds<::rosa::behavior::detail::UnregisterSkillsError>()) {
        wire.set_unregister_skills_error(
            encodeUnregisterSkillsError(*domain.getIf<::rosa::behavior::detail::UnregisterSkillsError>()));
    }
    return wire;
}

::tl::expected<SkillRegistryUnregisterSkillsRequestArguments, TransportFailure>
decodeSkillRegistryUnregisterSkillsRequest(const ::rosa::behavior::grpc::SkillRegistryUnregisterSkillsRequest& wire) {
    SkillRegistryUnregisterSkillsRequestArguments decoded;
    decoded.sessionId = wire.session_id();
    return decoded;
}

::rosa::behavior::grpc::SkillRegistryUnregisterSkillsRequest encodeSkillRegistryUnregisterSkillsRequest(
    const SkillRegistryUnregisterSkillsRequestArguments& domain) {
    ::rosa::behavior::grpc::SkillRegistryUnregisterSkillsRequest wire;
    wire.set_session_id(domain.sessionId);
    return wire;
}

::tl::expected<
    ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::UnregisterSkillsError, ::rosa::TransportError>>,
    TransportFailure>
decodeSkillRegistryUnregisterSkillsResponse(const ::rosa::behavior::grpc::SkillRegistryUnregisterSkillsResponse& wire) {
    if (wire.result_case() == ::rosa::behavior::grpc::SkillRegistryUnregisterSkillsResponse::kError) {
        auto decoded = decodeSkillRegistryUnregisterSkillsError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<void,
                              ::rosa::Failure<::rosa::behavior::detail::UnregisterSkillsError, ::rosa::TransportError>>(
            ::tl::unexpected(::std::move(*decoded)));
    }
    return ::tl::expected<void,
                          ::rosa::Failure<::rosa::behavior::detail::UnregisterSkillsError, ::rosa::TransportError>>();
}

::rosa::behavior::grpc::SkillRegistryUnregisterSkillsResponse encodeSkillRegistryUnregisterSkillsResponse(
    const ::tl::expected<
        void, ::rosa::Failure<::rosa::behavior::detail::UnregisterSkillsError, ::rosa::TransportError>>& domain) {
    ::rosa::behavior::grpc::SkillRegistryUnregisterSkillsResponse wire;
    if (domain.has_value()) {
        // A void success sets no arm.
    } else {
        *wire.mutable_error() = encodeSkillRegistryUnregisterSkillsError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::behavior::SkillStatus, TransportFailure> decodeSkillStatus(
    const ::rosa::behavior::grpc::SkillStatus& wire) {
    ::rosa::behavior::SkillStatus decoded;
    if (wire.has_e_stop_action()) {
        auto e_stop_action_value =
            decodeEStopAction(static_cast<::rosa::behavior::grpc::EStopAction>(wire.e_stop_action()));
        if (!e_stop_action_value) {
            return ::tl::unexpected(decodeAt(e_stop_action_value.error(), "e_stop_action"));
        }
        decoded.eStopAction = ::std::move(*e_stop_action_value);
    }
    decoded.executionId = wire.execution_id();
    if (wire.has_failure()) {
        auto failure_value = decodeSkillFailure(wire.failure());
        if (!failure_value) {
            return ::tl::unexpected(decodeAt(failure_value.error(), "failure"));
        }
        decoded.failure = ::std::move(*failure_value);
    }
    if (wire.has_progress()) {
        decoded.progress = wire.progress();
    }
    decoded.resumeInterventionRequired = wire.resume_intervention_required();
    if (!wire.has_skill_ref()) {
        return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field skill_ref"));
    }
    auto skill_ref_value = decodeSkillRef(wire.skill_ref());
    if (!skill_ref_value) {
        return ::tl::unexpected(decodeAt(skill_ref_value.error(), "skill_ref"));
    }
    decoded.skillRef = ::std::move(*skill_ref_value);
    auto state_value = decodeSkillState(static_cast<::rosa::behavior::grpc::SkillState>(wire.state()));
    if (!state_value) {
        return ::tl::unexpected(decodeAt(state_value.error(), "state"));
    }
    decoded.state = ::std::move(*state_value);
    if (wire.has_success_result()) {
        decoded.successResult = wire.success_result();
    }
    return decoded;
}

::rosa::behavior::grpc::SkillStatus encodeSkillStatus(const ::rosa::behavior::SkillStatus& domain) {
    ::rosa::behavior::grpc::SkillStatus wire;
    if (domain.eStopAction) {
        wire.set_e_stop_action(encodeEStopAction(*domain.eStopAction));
    }
    wire.set_execution_id(domain.executionId);
    if (domain.failure) {
        *wire.mutable_failure() = encodeSkillFailure(*domain.failure);
    }
    if (domain.progress) {
        wire.set_progress(*domain.progress);
    }
    wire.set_resume_intervention_required(domain.resumeInterventionRequired);
    *wire.mutable_skill_ref() = encodeSkillRef(domain.skillRef);
    wire.set_state(encodeSkillState(domain.state));
    if (domain.successResult) {
        wire.set_success_result(*domain.successResult);
    }
    return wire;
}

::tl::expected<::rosa::behavior::UpdateWorkflowInput, TransportFailure> decodeUpdateWorkflowInput(
    const ::rosa::behavior::grpc::UpdateWorkflowInput& wire) {
    ::rosa::behavior::UpdateWorkflowInput decoded;
    if (wire.has_description()) {
        decoded.description = wire.description();
    }
    if (wire.has_icon()) {
        decoded.icon = wire.icon();
    }
    decoded.name = wire.name();
    if (!wire.has_spec()) {
        return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field spec"));
    }
    auto spec_value = decodeUpdateWorkflowSpec(wire.spec());
    if (!spec_value) {
        return ::tl::unexpected(decodeAt(spec_value.error(), "spec"));
    }
    decoded.spec = ::std::move(*spec_value);
    return decoded;
}

::rosa::behavior::grpc::UpdateWorkflowInput encodeUpdateWorkflowInput(
    const ::rosa::behavior::UpdateWorkflowInput& domain) {
    ::rosa::behavior::grpc::UpdateWorkflowInput wire;
    if (domain.description) {
        wire.set_description(*domain.description);
    }
    if (domain.icon) {
        wire.set_icon(*domain.icon);
    }
    wire.set_name(domain.name);
    *wire.mutable_spec() = encodeUpdateWorkflowSpec(domain.spec);
    return wire;
}

::tl::expected<::rosa::behavior::UpdateWorkflowSpec, TransportFailure> decodeUpdateWorkflowSpec(
    const ::rosa::behavior::grpc::UpdateWorkflowSpec& wire) {
    ::rosa::behavior::UpdateWorkflowSpec decoded;
    if (wire.has_orchestrated()) {
        auto orchestrated_value = decodeOrchestratedWorkflowSpec(wire.orchestrated());
        if (!orchestrated_value) {
            return ::tl::unexpected(decodeAt(orchestrated_value.error(), "orchestrated"));
        }
        decoded.orchestrated = ::std::move(*orchestrated_value);
    }
    if (wire.has_single_skill_preset_instruction()) {
        decoded.singleSkillPresetInstruction = wire.single_skill_preset_instruction();
    }
    return decoded;
}

::rosa::behavior::grpc::UpdateWorkflowSpec encodeUpdateWorkflowSpec(
    const ::rosa::behavior::UpdateWorkflowSpec& domain) {
    ::rosa::behavior::grpc::UpdateWorkflowSpec wire;
    if (domain.orchestrated) {
        *wire.mutable_orchestrated() = encodeOrchestratedWorkflowSpec(*domain.orchestrated);
    }
    if (domain.singleSkillPresetInstruction) {
        wire.set_single_skill_preset_instruction(*domain.singleSkillPresetInstruction);
    }
    return wire;
}

::tl::expected<::rosa::behavior::Workflow, TransportFailure> decodeWorkflow(
    const ::rosa::behavior::grpc::Workflow& wire) {
    ::rosa::behavior::Workflow decoded;
    decoded.createdAt = ::std::chrono::time_point<::std::chrono::system_clock, ::std::chrono::nanoseconds>(
        ::std::chrono::nanoseconds(wire.created_at()));
    if (wire.has_description()) {
        decoded.description = wire.description();
    }
    if (wire.has_icon()) {
        decoded.icon = wire.icon();
    }
    decoded.id = wire.id();
    decoded.name = wire.name();
    if (wire.has_remote_id()) {
        decoded.remoteId = wire.remote_id();
    }
    if (!wire.has_spec()) {
        return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field spec"));
    }
    auto spec_value = decodeWorkflowSpec(wire.spec());
    if (!spec_value) {
        return ::tl::unexpected(decodeAt(spec_value.error(), "spec"));
    }
    decoded.spec = ::std::move(*spec_value);
    decoded.updatedAt = ::std::chrono::time_point<::std::chrono::system_clock, ::std::chrono::nanoseconds>(
        ::std::chrono::nanoseconds(wire.updated_at()));
    return decoded;
}

::rosa::behavior::grpc::Workflow encodeWorkflow(const ::rosa::behavior::Workflow& domain) {
    ::rosa::behavior::grpc::Workflow wire;
    wire.set_created_at(
        ::std::chrono::duration_cast<::std::chrono::nanoseconds>((domain.createdAt).time_since_epoch()).count());
    if (domain.description) {
        wire.set_description(*domain.description);
    }
    if (domain.icon) {
        wire.set_icon(*domain.icon);
    }
    wire.set_id(domain.id);
    wire.set_name(domain.name);
    if (domain.remoteId) {
        wire.set_remote_id(*domain.remoteId);
    }
    *wire.mutable_spec() = encodeWorkflowSpec(domain.spec);
    wire.set_updated_at(
        ::std::chrono::duration_cast<::std::chrono::nanoseconds>((domain.updatedAt).time_since_epoch()).count());
    return wire;
}

::tl::expected<::rosa::behavior::WorkflowChangeEvent, TransportFailure> decodeWorkflowChangeEvent(
    const ::rosa::behavior::grpc::WorkflowChangeEvent& wire) {
    ::rosa::behavior::WorkflowChangeEvent decoded;
    auto kind_value = decodeWorkflowChangeKind(static_cast<::rosa::behavior::grpc::WorkflowChangeKind>(wire.kind()));
    if (!kind_value) {
        return ::tl::unexpected(decodeAt(kind_value.error(), "kind"));
    }
    decoded.kind = ::std::move(*kind_value);
    decoded.occurredAt = ::std::chrono::time_point<::std::chrono::system_clock, ::std::chrono::nanoseconds>(
        ::std::chrono::nanoseconds(wire.occurred_at()));
    {
        ::std::vector<::std::string> collected;
        for (const auto& element : wire.workflow_ids()) {
            collected.push_back(element);
        }
        decoded.workflowIds = ::std::move(collected);
    }
    return decoded;
}

::rosa::behavior::grpc::WorkflowChangeEvent encodeWorkflowChangeEvent(
    const ::rosa::behavior::WorkflowChangeEvent& domain) {
    ::rosa::behavior::grpc::WorkflowChangeEvent wire;
    wire.set_kind(encodeWorkflowChangeKind(domain.kind));
    wire.set_occurred_at(
        ::std::chrono::duration_cast<::std::chrono::nanoseconds>((domain.occurredAt).time_since_epoch()).count());
    for (const auto& item : domain.workflowIds) {
        wire.add_workflow_ids(item);
    }
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>, TransportFailure>
decodeWorkflowSchedulerClearWorkflowResumeInterventionError(
    const ::rosa::behavior::grpc::WorkflowSchedulerClearWorkflowResumeInterventionError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::behavior::grpc::WorkflowSchedulerClearWorkflowResumeInterventionError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::behavior::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    case ::rosa::behavior::grpc::WorkflowSchedulerClearWorkflowResumeInterventionError::kWorkflowSchedulingError: {
        auto reason = decodeWorkflowSchedulingError(
            static_cast<::rosa::behavior::grpc::WorkflowSchedulingError>(wire.workflow_scheduling_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::behavior::grpc::WorkflowSchedulerClearWorkflowResumeInterventionError
encodeWorkflowSchedulerClearWorkflowResumeInterventionError(
    const ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>& domain) {
    ::rosa::behavior::grpc::WorkflowSchedulerClearWorkflowResumeInterventionError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    if (domain.holds<::rosa::behavior::WorkflowSchedulingError>()) {
        wire.set_workflow_scheduling_error(
            encodeWorkflowSchedulingError(*domain.getIf<::rosa::behavior::WorkflowSchedulingError>()));
    }
    return wire;
}

::tl::expected<WorkflowSchedulerClearWorkflowResumeInterventionRequestArguments, TransportFailure>
decodeWorkflowSchedulerClearWorkflowResumeInterventionRequest(
    const ::rosa::behavior::grpc::WorkflowSchedulerClearWorkflowResumeInterventionRequest& wire) {
    WorkflowSchedulerClearWorkflowResumeInterventionRequestArguments decoded;
    decoded.workflowId = wire.workflow_id();
    return decoded;
}

::rosa::behavior::grpc::WorkflowSchedulerClearWorkflowResumeInterventionRequest
encodeWorkflowSchedulerClearWorkflowResumeInterventionRequest(
    const WorkflowSchedulerClearWorkflowResumeInterventionRequestArguments& domain) {
    ::rosa::behavior::grpc::WorkflowSchedulerClearWorkflowResumeInterventionRequest wire;
    wire.set_workflow_id(domain.workflowId);
    return wire;
}

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>,
               TransportFailure>
decodeWorkflowSchedulerClearWorkflowResumeInterventionResponse(
    const ::rosa::behavior::grpc::WorkflowSchedulerClearWorkflowResumeInterventionResponse& wire) {
    if (wire.result_case() ==
        ::rosa::behavior::grpc::WorkflowSchedulerClearWorkflowResumeInterventionResponse::kError) {
        auto decoded = decodeWorkflowSchedulerClearWorkflowResumeInterventionError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<void, ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>(
            ::tl::unexpected(::std::move(*decoded)));
    }
    return ::tl::expected<void, ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>();
}

::rosa::behavior::grpc::WorkflowSchedulerClearWorkflowResumeInterventionResponse
encodeWorkflowSchedulerClearWorkflowResumeInterventionResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>&
        domain) {
    ::rosa::behavior::grpc::WorkflowSchedulerClearWorkflowResumeInterventionResponse wire;
    if (domain.has_value()) {
        // A void success sets no arm.
    } else {
        *wire.mutable_error() = encodeWorkflowSchedulerClearWorkflowResumeInterventionError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::Issue<::rosa::TransportError>, TransportFailure>
decodeWorkflowSchedulerInFlightWorkflowStatusIssue(
    const ::rosa::behavior::grpc::WorkflowSchedulerInFlightWorkflowStatusIssue& wire) {
    switch (wire.reason_case()) {
    case ::rosa::behavior::grpc::WorkflowSchedulerInFlightWorkflowStatusIssue::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::behavior::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Issue<::rosa::TransportError>(::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::behavior::grpc::WorkflowSchedulerInFlightWorkflowStatusIssue encodeWorkflowSchedulerInFlightWorkflowStatusIssue(
    const ::rosa::Issue<::rosa::TransportError>& domain) {
    ::rosa::behavior::grpc::WorkflowSchedulerInFlightWorkflowStatusIssue wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<
    ::rosa::StateSnapshot<::tl::optional<::rosa::behavior::WorkflowStatus>, ::rosa::Issue<::rosa::TransportError>>,
    TransportFailure>
decodeWorkflowSchedulerInFlightWorkflowStatusNotification(
    const ::rosa::behavior::grpc::WorkflowSchedulerInFlightWorkflowStatusNotification& wire) {
    if (wire.snapshot_case() == ::rosa::behavior::grpc::WorkflowSchedulerInFlightWorkflowStatusNotification::kCurrent) {
        ::tl::optional<::rosa::behavior::WorkflowStatus> decoded;
        if (wire.has_current()) {
            auto current_value = decodeWorkflowStatus(wire.current());
            if (!current_value) {
                return ::tl::unexpected(decodeAt(current_value.error(), "current"));
            }
            decoded = ::std::move(*current_value);
        }
        return ::rosa::StateSnapshot<::tl::optional<::rosa::behavior::WorkflowStatus>,
                                     ::rosa::Issue<::rosa::TransportError>>::current(::std::move(decoded));
    }
    if (wire.snapshot_case() ==
        ::rosa::behavior::grpc::WorkflowSchedulerInFlightWorkflowStatusNotification::kCurrentNone) {
        return ::rosa::StateSnapshot<::tl::optional<::rosa::behavior::WorkflowStatus>,
                                     ::rosa::Issue<::rosa::TransportError>>::current(::tl::nullopt);
    }
    if (wire.snapshot_case() == ::rosa::behavior::grpc::WorkflowSchedulerInFlightWorkflowStatusNotification::kStale) {
        const ::rosa::behavior::grpc::WorkflowSchedulerInFlightWorkflowStatusNotificationStale& snapshot = wire.stale();
        if (snapshot.has_last() && snapshot.has_last_none()) {
            return ::tl::unexpected(
                TransportFailure(::rosa::TransportError::kInternal, 0, "state carries both last and last_none"));
        }
        auto stale_issue = decodeWorkflowSchedulerInFlightWorkflowStatusIssue(snapshot.issue());
        if (!stale_issue) {
            return ::tl::unexpected(stale_issue.error());
        }
        if (snapshot.has_last_none()) {
            return ::rosa::StateSnapshot<::tl::optional<::rosa::behavior::WorkflowStatus>,
                                         ::rosa::Issue<::rosa::TransportError>>::stale(::tl::nullopt,
                                                                                       ::std::move(*stale_issue));
        }
        if (snapshot.has_last()) {
            ::tl::optional<::rosa::behavior::WorkflowStatus> stale_last;
            if (snapshot.has_last()) {
                auto last_value = decodeWorkflowStatus(snapshot.last());
                if (!last_value) {
                    return ::tl::unexpected(decodeAt(last_value.error(), "last"));
                }
                stale_last = ::std::move(*last_value);
            }
            return ::rosa::StateSnapshot<::tl::optional<::rosa::behavior::WorkflowStatus>,
                                         ::rosa::Issue<::rosa::TransportError>>::stale(::std::move(stale_last),
                                                                                       ::std::move(*stale_issue));
        }
        return ::rosa::StateSnapshot<::tl::optional<::rosa::behavior::WorkflowStatus>,
                                     ::rosa::Issue<::rosa::TransportError>>::unavailable(::std::move(*stale_issue));
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing snapshot"));
}

::rosa::behavior::grpc::WorkflowSchedulerInFlightWorkflowStatusNotification
encodeWorkflowSchedulerInFlightWorkflowStatusNotificationCurrent(
    const ::tl::optional<::rosa::behavior::WorkflowStatus>& domain) {
    ::rosa::behavior::grpc::WorkflowSchedulerInFlightWorkflowStatusNotification wire;
    if (!domain) {
        wire.mutable_current_none();
        return wire;
    }
    if (domain) {
        *wire.mutable_current() = encodeWorkflowStatus(*domain);
    }
    return wire;
}

::rosa::behavior::grpc::WorkflowSchedulerInFlightWorkflowStatusNotification
encodeWorkflowSchedulerInFlightWorkflowStatusNotificationStale(
    const ::tl::optional<::rosa::behavior::WorkflowStatus>& last, const ::rosa::Issue<::rosa::TransportError>& issue) {
    ::rosa::behavior::grpc::WorkflowSchedulerInFlightWorkflowStatusNotification wire;
    auto& snapshot = *wire.mutable_stale();
    if (!last) {
        snapshot.mutable_last_none();
    }
    if (last) {
        *snapshot.mutable_last() = encodeWorkflowStatus(*last);
    }
    *snapshot.mutable_issue() = encodeWorkflowSchedulerInFlightWorkflowStatusIssue(issue);
    return wire;
}

::rosa::behavior::grpc::WorkflowSchedulerInFlightWorkflowStatusNotification
encodeWorkflowSchedulerInFlightWorkflowStatusNotificationUnavailable(
    const ::rosa::Issue<::rosa::TransportError>& issue) {
    ::rosa::behavior::grpc::WorkflowSchedulerInFlightWorkflowStatusNotification wire;
    auto& snapshot = *wire.mutable_stale();
    *snapshot.mutable_issue() = encodeWorkflowSchedulerInFlightWorkflowStatusIssue(issue);
    return wire;
}

::tl::expected<WorkflowSchedulerInFlightWorkflowStatusRequestArguments, TransportFailure>
decodeWorkflowSchedulerInFlightWorkflowStatusRequest(
    const ::rosa::behavior::grpc::WorkflowSchedulerInFlightWorkflowStatusRequest&) {
    WorkflowSchedulerInFlightWorkflowStatusRequestArguments decoded;
    return decoded;
}

::rosa::behavior::grpc::WorkflowSchedulerInFlightWorkflowStatusRequest
encodeWorkflowSchedulerInFlightWorkflowStatusRequest(const WorkflowSchedulerInFlightWorkflowStatusRequestArguments&) {
    ::rosa::behavior::grpc::WorkflowSchedulerInFlightWorkflowStatusRequest wire;
    return wire;
}

::tl::expected<::rosa::Issue<::rosa::behavior::WorkflowObservationError, ::rosa::TransportError>, TransportFailure>
decodeWorkflowSchedulerObserveWorkflowStatusIssue(
    const ::rosa::behavior::grpc::WorkflowSchedulerObserveWorkflowStatusIssue& wire) {
    switch (wire.reason_case()) {
    case ::rosa::behavior::grpc::WorkflowSchedulerObserveWorkflowStatusIssue::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::behavior::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Issue<::rosa::behavior::WorkflowObservationError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    case ::rosa::behavior::grpc::WorkflowSchedulerObserveWorkflowStatusIssue::kWorkflowObservationError: {
        auto reason = decodeWorkflowObservationError(
            static_cast<::rosa::behavior::grpc::WorkflowObservationError>(wire.workflow_observation_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Issue<::rosa::behavior::WorkflowObservationError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::behavior::grpc::WorkflowSchedulerObserveWorkflowStatusIssue encodeWorkflowSchedulerObserveWorkflowStatusIssue(
    const ::rosa::Issue<::rosa::behavior::WorkflowObservationError, ::rosa::TransportError>& domain) {
    ::rosa::behavior::grpc::WorkflowSchedulerObserveWorkflowStatusIssue wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    if (domain.holds<::rosa::behavior::WorkflowObservationError>()) {
        wire.set_workflow_observation_error(
            encodeWorkflowObservationError(*domain.getIf<::rosa::behavior::WorkflowObservationError>()));
    }
    return wire;
}

::tl::expected<::rosa::StateSnapshot<::rosa::behavior::WorkflowStatus,
                                     ::rosa::Issue<::rosa::behavior::WorkflowObservationError, ::rosa::TransportError>>,
               TransportFailure>
decodeWorkflowSchedulerObserveWorkflowStatusNotification(
    const ::rosa::behavior::grpc::WorkflowSchedulerObserveWorkflowStatusNotification& wire) {
    if (wire.snapshot_case() == ::rosa::behavior::grpc::WorkflowSchedulerObserveWorkflowStatusNotification::kCurrent) {
        ::rosa::behavior::WorkflowStatus decoded;
        if (!wire.has_current()) {
            return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field current"));
        }
        auto current_value = decodeWorkflowStatus(wire.current());
        if (!current_value) {
            return ::tl::unexpected(decodeAt(current_value.error(), "current"));
        }
        decoded = ::std::move(*current_value);
        return ::rosa::StateSnapshot<::rosa::behavior::WorkflowStatus,
                                     ::rosa::Issue<::rosa::behavior::WorkflowObservationError,
                                                   ::rosa::TransportError>>::current(::std::move(decoded));
    }
    if (wire.snapshot_case() == ::rosa::behavior::grpc::WorkflowSchedulerObserveWorkflowStatusNotification::kStale) {
        const ::rosa::behavior::grpc::WorkflowSchedulerObserveWorkflowStatusNotificationStale& snapshot = wire.stale();
        auto stale_issue = decodeWorkflowSchedulerObserveWorkflowStatusIssue(snapshot.issue());
        if (!stale_issue) {
            return ::tl::unexpected(stale_issue.error());
        }
        if (snapshot.has_last()) {
            ::rosa::behavior::WorkflowStatus stale_last;
            if (!snapshot.has_last()) {
                return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field last"));
            }
            auto last_value = decodeWorkflowStatus(snapshot.last());
            if (!last_value) {
                return ::tl::unexpected(decodeAt(last_value.error(), "last"));
            }
            stale_last = ::std::move(*last_value);
            return ::rosa::StateSnapshot<::rosa::behavior::WorkflowStatus,
                                         ::rosa::Issue<::rosa::behavior::WorkflowObservationError,
                                                       ::rosa::TransportError>>::stale(::std::move(stale_last),
                                                                                       ::std::move(*stale_issue));
        }
        return ::rosa::StateSnapshot<::rosa::behavior::WorkflowStatus,
                                     ::rosa::Issue<::rosa::behavior::WorkflowObservationError,
                                                   ::rosa::TransportError>>::unavailable(::std::move(*stale_issue));
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing snapshot"));
}

::rosa::behavior::grpc::WorkflowSchedulerObserveWorkflowStatusNotification
encodeWorkflowSchedulerObserveWorkflowStatusNotificationCurrent(const ::rosa::behavior::WorkflowStatus& domain) {
    ::rosa::behavior::grpc::WorkflowSchedulerObserveWorkflowStatusNotification wire;
    *wire.mutable_current() = encodeWorkflowStatus(domain);
    return wire;
}

::rosa::behavior::grpc::WorkflowSchedulerObserveWorkflowStatusNotification
encodeWorkflowSchedulerObserveWorkflowStatusNotificationStale(
    const ::rosa::behavior::WorkflowStatus& last,
    const ::rosa::Issue<::rosa::behavior::WorkflowObservationError, ::rosa::TransportError>& issue) {
    ::rosa::behavior::grpc::WorkflowSchedulerObserveWorkflowStatusNotification wire;
    auto& snapshot = *wire.mutable_stale();
    *snapshot.mutable_last() = encodeWorkflowStatus(last);
    *snapshot.mutable_issue() = encodeWorkflowSchedulerObserveWorkflowStatusIssue(issue);
    return wire;
}

::rosa::behavior::grpc::WorkflowSchedulerObserveWorkflowStatusNotification
encodeWorkflowSchedulerObserveWorkflowStatusNotificationUnavailable(
    const ::rosa::Issue<::rosa::behavior::WorkflowObservationError, ::rosa::TransportError>& issue) {
    ::rosa::behavior::grpc::WorkflowSchedulerObserveWorkflowStatusNotification wire;
    auto& snapshot = *wire.mutable_stale();
    *snapshot.mutable_issue() = encodeWorkflowSchedulerObserveWorkflowStatusIssue(issue);
    return wire;
}

::tl::expected<WorkflowSchedulerObserveWorkflowStatusRequestArguments, TransportFailure>
decodeWorkflowSchedulerObserveWorkflowStatusRequest(
    const ::rosa::behavior::grpc::WorkflowSchedulerObserveWorkflowStatusRequest& wire) {
    WorkflowSchedulerObserveWorkflowStatusRequestArguments decoded;
    decoded.workflowId = wire.workflow_id();
    return decoded;
}

::rosa::behavior::grpc::WorkflowSchedulerObserveWorkflowStatusRequest
encodeWorkflowSchedulerObserveWorkflowStatusRequest(
    const WorkflowSchedulerObserveWorkflowStatusRequestArguments& domain) {
    ::rosa::behavior::grpc::WorkflowSchedulerObserveWorkflowStatusRequest wire;
    wire.set_workflow_id(domain.workflowId);
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>, TransportFailure>
decodeWorkflowSchedulerPauseWorkflowError(const ::rosa::behavior::grpc::WorkflowSchedulerPauseWorkflowError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::behavior::grpc::WorkflowSchedulerPauseWorkflowError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::behavior::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    case ::rosa::behavior::grpc::WorkflowSchedulerPauseWorkflowError::kWorkflowSchedulingError: {
        auto reason = decodeWorkflowSchedulingError(
            static_cast<::rosa::behavior::grpc::WorkflowSchedulingError>(wire.workflow_scheduling_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::behavior::grpc::WorkflowSchedulerPauseWorkflowError encodeWorkflowSchedulerPauseWorkflowError(
    const ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>& domain) {
    ::rosa::behavior::grpc::WorkflowSchedulerPauseWorkflowError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    if (domain.holds<::rosa::behavior::WorkflowSchedulingError>()) {
        wire.set_workflow_scheduling_error(
            encodeWorkflowSchedulingError(*domain.getIf<::rosa::behavior::WorkflowSchedulingError>()));
    }
    return wire;
}

::tl::expected<WorkflowSchedulerPauseWorkflowRequestArguments, TransportFailure>
decodeWorkflowSchedulerPauseWorkflowRequest(const ::rosa::behavior::grpc::WorkflowSchedulerPauseWorkflowRequest& wire) {
    WorkflowSchedulerPauseWorkflowRequestArguments decoded;
    decoded.workflowId = wire.workflow_id();
    return decoded;
}

::rosa::behavior::grpc::WorkflowSchedulerPauseWorkflowRequest encodeWorkflowSchedulerPauseWorkflowRequest(
    const WorkflowSchedulerPauseWorkflowRequestArguments& domain) {
    ::rosa::behavior::grpc::WorkflowSchedulerPauseWorkflowRequest wire;
    wire.set_workflow_id(domain.workflowId);
    return wire;
}

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>,
               TransportFailure>
decodeWorkflowSchedulerPauseWorkflowResponse(
    const ::rosa::behavior::grpc::WorkflowSchedulerPauseWorkflowResponse& wire) {
    if (wire.result_case() == ::rosa::behavior::grpc::WorkflowSchedulerPauseWorkflowResponse::kError) {
        auto decoded = decodeWorkflowSchedulerPauseWorkflowError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<void, ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>(
            ::tl::unexpected(::std::move(*decoded)));
    }
    return ::tl::expected<void, ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>();
}

::rosa::behavior::grpc::WorkflowSchedulerPauseWorkflowResponse encodeWorkflowSchedulerPauseWorkflowResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>&
        domain) {
    ::rosa::behavior::grpc::WorkflowSchedulerPauseWorkflowResponse wire;
    if (domain.has_value()) {
        // A void success sets no arm.
    } else {
        *wire.mutable_error() = encodeWorkflowSchedulerPauseWorkflowError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>, TransportFailure>
decodeWorkflowSchedulerRestoreWorkflowError(const ::rosa::behavior::grpc::WorkflowSchedulerRestoreWorkflowError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::behavior::grpc::WorkflowSchedulerRestoreWorkflowError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::behavior::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    case ::rosa::behavior::grpc::WorkflowSchedulerRestoreWorkflowError::kWorkflowSchedulingError: {
        auto reason = decodeWorkflowSchedulingError(
            static_cast<::rosa::behavior::grpc::WorkflowSchedulingError>(wire.workflow_scheduling_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::behavior::grpc::WorkflowSchedulerRestoreWorkflowError encodeWorkflowSchedulerRestoreWorkflowError(
    const ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>& domain) {
    ::rosa::behavior::grpc::WorkflowSchedulerRestoreWorkflowError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    if (domain.holds<::rosa::behavior::WorkflowSchedulingError>()) {
        wire.set_workflow_scheduling_error(
            encodeWorkflowSchedulingError(*domain.getIf<::rosa::behavior::WorkflowSchedulingError>()));
    }
    return wire;
}

::tl::expected<WorkflowSchedulerRestoreWorkflowRequestArguments, TransportFailure>
decodeWorkflowSchedulerRestoreWorkflowRequest(
    const ::rosa::behavior::grpc::WorkflowSchedulerRestoreWorkflowRequest& wire) {
    WorkflowSchedulerRestoreWorkflowRequestArguments decoded;
    decoded.workflowId = wire.workflow_id();
    return decoded;
}

::rosa::behavior::grpc::WorkflowSchedulerRestoreWorkflowRequest encodeWorkflowSchedulerRestoreWorkflowRequest(
    const WorkflowSchedulerRestoreWorkflowRequestArguments& domain) {
    ::rosa::behavior::grpc::WorkflowSchedulerRestoreWorkflowRequest wire;
    wire.set_workflow_id(domain.workflowId);
    return wire;
}

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>,
               TransportFailure>
decodeWorkflowSchedulerRestoreWorkflowResponse(
    const ::rosa::behavior::grpc::WorkflowSchedulerRestoreWorkflowResponse& wire) {
    if (wire.result_case() == ::rosa::behavior::grpc::WorkflowSchedulerRestoreWorkflowResponse::kError) {
        auto decoded = decodeWorkflowSchedulerRestoreWorkflowError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<void, ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>(
            ::tl::unexpected(::std::move(*decoded)));
    }
    return ::tl::expected<void, ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>();
}

::rosa::behavior::grpc::WorkflowSchedulerRestoreWorkflowResponse encodeWorkflowSchedulerRestoreWorkflowResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>&
        domain) {
    ::rosa::behavior::grpc::WorkflowSchedulerRestoreWorkflowResponse wire;
    if (domain.has_value()) {
        // A void success sets no arm.
    } else {
        *wire.mutable_error() = encodeWorkflowSchedulerRestoreWorkflowError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>, TransportFailure>
decodeWorkflowSchedulerResumeWorkflowError(const ::rosa::behavior::grpc::WorkflowSchedulerResumeWorkflowError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::behavior::grpc::WorkflowSchedulerResumeWorkflowError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::behavior::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    case ::rosa::behavior::grpc::WorkflowSchedulerResumeWorkflowError::kWorkflowSchedulingError: {
        auto reason = decodeWorkflowSchedulingError(
            static_cast<::rosa::behavior::grpc::WorkflowSchedulingError>(wire.workflow_scheduling_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::behavior::grpc::WorkflowSchedulerResumeWorkflowError encodeWorkflowSchedulerResumeWorkflowError(
    const ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>& domain) {
    ::rosa::behavior::grpc::WorkflowSchedulerResumeWorkflowError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    if (domain.holds<::rosa::behavior::WorkflowSchedulingError>()) {
        wire.set_workflow_scheduling_error(
            encodeWorkflowSchedulingError(*domain.getIf<::rosa::behavior::WorkflowSchedulingError>()));
    }
    return wire;
}

::tl::expected<WorkflowSchedulerResumeWorkflowRequestArguments, TransportFailure>
decodeWorkflowSchedulerResumeWorkflowRequest(
    const ::rosa::behavior::grpc::WorkflowSchedulerResumeWorkflowRequest& wire) {
    WorkflowSchedulerResumeWorkflowRequestArguments decoded;
    decoded.workflowId = wire.workflow_id();
    return decoded;
}

::rosa::behavior::grpc::WorkflowSchedulerResumeWorkflowRequest encodeWorkflowSchedulerResumeWorkflowRequest(
    const WorkflowSchedulerResumeWorkflowRequestArguments& domain) {
    ::rosa::behavior::grpc::WorkflowSchedulerResumeWorkflowRequest wire;
    wire.set_workflow_id(domain.workflowId);
    return wire;
}

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>,
               TransportFailure>
decodeWorkflowSchedulerResumeWorkflowResponse(
    const ::rosa::behavior::grpc::WorkflowSchedulerResumeWorkflowResponse& wire) {
    if (wire.result_case() == ::rosa::behavior::grpc::WorkflowSchedulerResumeWorkflowResponse::kError) {
        auto decoded = decodeWorkflowSchedulerResumeWorkflowError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<void, ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>(
            ::tl::unexpected(::std::move(*decoded)));
    }
    return ::tl::expected<void, ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>();
}

::rosa::behavior::grpc::WorkflowSchedulerResumeWorkflowResponse encodeWorkflowSchedulerResumeWorkflowResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>&
        domain) {
    ::rosa::behavior::grpc::WorkflowSchedulerResumeWorkflowResponse wire;
    if (domain.has_value()) {
        // A void success sets no arm.
    } else {
        *wire.mutable_error() = encodeWorkflowSchedulerResumeWorkflowError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::behavior::StartWorkflowError, ::rosa::TransportError>, TransportFailure>
decodeWorkflowSchedulerStartWorkflowError(const ::rosa::behavior::grpc::WorkflowSchedulerStartWorkflowError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::behavior::grpc::WorkflowSchedulerStartWorkflowError::kStartWorkflowError: {
        auto reason = decodeStartWorkflowError(
            static_cast<::rosa::behavior::grpc::StartWorkflowError>(wire.start_workflow_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::StartWorkflowError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    case ::rosa::behavior::grpc::WorkflowSchedulerStartWorkflowError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::behavior::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::StartWorkflowError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::behavior::grpc::WorkflowSchedulerStartWorkflowError encodeWorkflowSchedulerStartWorkflowError(
    const ::rosa::Failure<::rosa::behavior::StartWorkflowError, ::rosa::TransportError>& domain) {
    ::rosa::behavior::grpc::WorkflowSchedulerStartWorkflowError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::behavior::StartWorkflowError>()) {
        wire.set_start_workflow_error(encodeStartWorkflowError(*domain.getIf<::rosa::behavior::StartWorkflowError>()));
    }
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<WorkflowSchedulerStartWorkflowRequestArguments, TransportFailure>
decodeWorkflowSchedulerStartWorkflowRequest(const ::rosa::behavior::grpc::WorkflowSchedulerStartWorkflowRequest& wire) {
    WorkflowSchedulerStartWorkflowRequestArguments decoded;
    decoded.workflowId = wire.workflow_id();
    return decoded;
}

::rosa::behavior::grpc::WorkflowSchedulerStartWorkflowRequest encodeWorkflowSchedulerStartWorkflowRequest(
    const WorkflowSchedulerStartWorkflowRequestArguments& domain) {
    ::rosa::behavior::grpc::WorkflowSchedulerStartWorkflowRequest wire;
    wire.set_workflow_id(domain.workflowId);
    return wire;
}

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::behavior::StartWorkflowError, ::rosa::TransportError>>,
               TransportFailure>
decodeWorkflowSchedulerStartWorkflowResponse(
    const ::rosa::behavior::grpc::WorkflowSchedulerStartWorkflowResponse& wire) {
    if (wire.result_case() == ::rosa::behavior::grpc::WorkflowSchedulerStartWorkflowResponse::kError) {
        auto decoded = decodeWorkflowSchedulerStartWorkflowError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<void, ::rosa::Failure<::rosa::behavior::StartWorkflowError, ::rosa::TransportError>>(
            ::tl::unexpected(::std::move(*decoded)));
    }
    return ::tl::expected<void, ::rosa::Failure<::rosa::behavior::StartWorkflowError, ::rosa::TransportError>>();
}

::rosa::behavior::grpc::WorkflowSchedulerStartWorkflowResponse encodeWorkflowSchedulerStartWorkflowResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::behavior::StartWorkflowError, ::rosa::TransportError>>& domain) {
    ::rosa::behavior::grpc::WorkflowSchedulerStartWorkflowResponse wire;
    if (domain.has_value()) {
        // A void success sets no arm.
    } else {
        *wire.mutable_error() = encodeWorkflowSchedulerStartWorkflowError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>, TransportFailure>
decodeWorkflowSchedulerStopWorkflowError(const ::rosa::behavior::grpc::WorkflowSchedulerStopWorkflowError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::behavior::grpc::WorkflowSchedulerStopWorkflowError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::behavior::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    case ::rosa::behavior::grpc::WorkflowSchedulerStopWorkflowError::kWorkflowSchedulingError: {
        auto reason = decodeWorkflowSchedulingError(
            static_cast<::rosa::behavior::grpc::WorkflowSchedulingError>(wire.workflow_scheduling_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::behavior::grpc::WorkflowSchedulerStopWorkflowError encodeWorkflowSchedulerStopWorkflowError(
    const ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>& domain) {
    ::rosa::behavior::grpc::WorkflowSchedulerStopWorkflowError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    if (domain.holds<::rosa::behavior::WorkflowSchedulingError>()) {
        wire.set_workflow_scheduling_error(
            encodeWorkflowSchedulingError(*domain.getIf<::rosa::behavior::WorkflowSchedulingError>()));
    }
    return wire;
}

::tl::expected<WorkflowSchedulerStopWorkflowRequestArguments, TransportFailure>
decodeWorkflowSchedulerStopWorkflowRequest(const ::rosa::behavior::grpc::WorkflowSchedulerStopWorkflowRequest& wire) {
    WorkflowSchedulerStopWorkflowRequestArguments decoded;
    decoded.workflowId = wire.workflow_id();
    return decoded;
}

::rosa::behavior::grpc::WorkflowSchedulerStopWorkflowRequest encodeWorkflowSchedulerStopWorkflowRequest(
    const WorkflowSchedulerStopWorkflowRequestArguments& domain) {
    ::rosa::behavior::grpc::WorkflowSchedulerStopWorkflowRequest wire;
    wire.set_workflow_id(domain.workflowId);
    return wire;
}

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>,
               TransportFailure>
decodeWorkflowSchedulerStopWorkflowResponse(const ::rosa::behavior::grpc::WorkflowSchedulerStopWorkflowResponse& wire) {
    if (wire.result_case() == ::rosa::behavior::grpc::WorkflowSchedulerStopWorkflowResponse::kError) {
        auto decoded = decodeWorkflowSchedulerStopWorkflowError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<void, ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>(
            ::tl::unexpected(::std::move(*decoded)));
    }
    return ::tl::expected<void, ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>();
}

::rosa::behavior::grpc::WorkflowSchedulerStopWorkflowResponse encodeWorkflowSchedulerStopWorkflowResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>&
        domain) {
    ::rosa::behavior::grpc::WorkflowSchedulerStopWorkflowResponse wire;
    if (domain.has_value()) {
        // A void success sets no arm.
    } else {
        *wire.mutable_error() = encodeWorkflowSchedulerStopWorkflowError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::behavior::WorkflowSpec, TransportFailure> decodeWorkflowSpec(
    const ::rosa::behavior::grpc::WorkflowSpec& wire) {
    ::rosa::behavior::WorkflowSpec decoded;
    auto mode_value = decodeWorkflowMode(static_cast<::rosa::behavior::grpc::WorkflowMode>(wire.mode()));
    if (!mode_value) {
        return ::tl::unexpected(decodeAt(mode_value.error(), "mode"));
    }
    decoded.mode = ::std::move(*mode_value);
    if (wire.has_orchestrated()) {
        auto orchestrated_value = decodeOrchestratedWorkflowSpec(wire.orchestrated());
        if (!orchestrated_value) {
            return ::tl::unexpected(decodeAt(orchestrated_value.error(), "orchestrated"));
        }
        decoded.orchestrated = ::std::move(*orchestrated_value);
    }
    if (wire.has_single_skill()) {
        auto single_skill_value = decodeSingleSkillWorkflowSpec(wire.single_skill());
        if (!single_skill_value) {
            return ::tl::unexpected(decodeAt(single_skill_value.error(), "single_skill"));
        }
        decoded.singleSkill = ::std::move(*single_skill_value);
    }
    return decoded;
}

::rosa::behavior::grpc::WorkflowSpec encodeWorkflowSpec(const ::rosa::behavior::WorkflowSpec& domain) {
    ::rosa::behavior::grpc::WorkflowSpec wire;
    wire.set_mode(encodeWorkflowMode(domain.mode));
    if (domain.orchestrated) {
        *wire.mutable_orchestrated() = encodeOrchestratedWorkflowSpec(*domain.orchestrated);
    }
    if (domain.singleSkill) {
        *wire.mutable_single_skill() = encodeSingleSkillWorkflowSpec(*domain.singleSkill);
    }
    return wire;
}

::tl::expected<::rosa::behavior::WorkflowStatus, TransportFailure> decodeWorkflowStatus(
    const ::rosa::behavior::grpc::WorkflowStatus& wire) {
    ::rosa::behavior::WorkflowStatus decoded;
    if (wire.has_active_skill_status()) {
        auto active_skill_status_value = decodeSkillStatus(wire.active_skill_status());
        if (!active_skill_status_value) {
            return ::tl::unexpected(decodeAt(active_skill_status_value.error(), "active_skill_status"));
        }
        decoded.activeSkillStatus = ::std::move(*active_skill_status_value);
    }
    if (wire.has_failure()) {
        auto failure_value = decodeSkillFailure(wire.failure());
        if (!failure_value) {
            return ::tl::unexpected(decodeAt(failure_value.error(), "failure"));
        }
        decoded.failure = ::std::move(*failure_value);
    }
    decoded.resumeInterventionRequired = wire.resume_intervention_required();
    auto state_value = decodeWorkflowState(static_cast<::rosa::behavior::grpc::WorkflowState>(wire.state()));
    if (!state_value) {
        return ::tl::unexpected(decodeAt(state_value.error(), "state"));
    }
    decoded.state = ::std::move(*state_value);
    decoded.workflowId = wire.workflow_id();
    return decoded;
}

::rosa::behavior::grpc::WorkflowStatus encodeWorkflowStatus(const ::rosa::behavior::WorkflowStatus& domain) {
    ::rosa::behavior::grpc::WorkflowStatus wire;
    if (domain.activeSkillStatus) {
        *wire.mutable_active_skill_status() = encodeSkillStatus(*domain.activeSkillStatus);
    }
    if (domain.failure) {
        *wire.mutable_failure() = encodeSkillFailure(*domain.failure);
    }
    wire.set_resume_intervention_required(domain.resumeInterventionRequired);
    wire.set_state(encodeWorkflowState(domain.state));
    wire.set_workflow_id(domain.workflowId);
    return wire;
}

::tl::expected<::rosa::Issue<::rosa::TransportError>, TransportFailure> decodeWorkflowStoreChangeEventsIssue(
    const ::rosa::behavior::grpc::WorkflowStoreChangeEventsIssue& wire) {
    switch (wire.reason_case()) {
    case ::rosa::behavior::grpc::WorkflowStoreChangeEventsIssue::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::behavior::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Issue<::rosa::TransportError>(::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::behavior::grpc::WorkflowStoreChangeEventsIssue encodeWorkflowStoreChangeEventsIssue(
    const ::rosa::Issue<::rosa::TransportError>& domain) {
    ::rosa::behavior::grpc::WorkflowStoreChangeEventsIssue wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

bool is_WorkflowStoreChangeEventsNotification_gap(
    const ::rosa::behavior::grpc::WorkflowStoreChangeEventsNotification& wire) {
    return wire.notification_case() == ::rosa::behavior::grpc::WorkflowStoreChangeEventsNotification::kDiscontinuity;
}

::tl::expected<::tl::expected<::rosa::behavior::WorkflowChangeEvent, ::rosa::Issue<::rosa::TransportError>>,
               TransportFailure>
decodeWorkflowStoreChangeEventsNotification(const ::rosa::behavior::grpc::WorkflowStoreChangeEventsNotification& wire) {
    if (wire.notification_case() == ::rosa::behavior::grpc::WorkflowStoreChangeEventsNotification::kEvent) {
        ::rosa::behavior::WorkflowChangeEvent decoded;
        if (!wire.has_event()) {
            return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field event"));
        }
        auto event_value = decodeWorkflowChangeEvent(wire.event());
        if (!event_value) {
            return ::tl::unexpected(decodeAt(event_value.error(), "event"));
        }
        decoded = ::std::move(*event_value);
        return ::tl::expected<::rosa::behavior::WorkflowChangeEvent, ::rosa::Issue<::rosa::TransportError>>(
            ::std::move(decoded));
    }
    if (wire.notification_case() == ::rosa::behavior::grpc::WorkflowStoreChangeEventsNotification::kIssue) {
        auto decoded = decodeWorkflowStoreChangeEventsIssue(wire.issue());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<::rosa::behavior::WorkflowChangeEvent, ::rosa::Issue<::rosa::TransportError>>(
            ::tl::unexpected(::std::move(*decoded)));
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing notification"));
}

::rosa::behavior::grpc::WorkflowStoreChangeEventsNotification encodeWorkflowStoreChangeEventsNotificationEvent(
    const ::rosa::behavior::WorkflowChangeEvent& domain) {
    ::rosa::behavior::grpc::WorkflowStoreChangeEventsNotification wire;
    *wire.mutable_event() = encodeWorkflowChangeEvent(domain);
    return wire;
}

::rosa::behavior::grpc::WorkflowStoreChangeEventsNotification
encodeWorkflowStoreChangeEventsNotificationDiscontinuity() {
    ::rosa::behavior::grpc::WorkflowStoreChangeEventsNotification wire;
    wire.mutable_discontinuity();
    return wire;
}

::rosa::behavior::grpc::WorkflowStoreChangeEventsNotification encodeWorkflowStoreChangeEventsNotificationIssue(
    const ::rosa::Issue<::rosa::TransportError>& domain) {
    ::rosa::behavior::grpc::WorkflowStoreChangeEventsNotification wire;
    *wire.mutable_issue() = encodeWorkflowStoreChangeEventsIssue(domain);
    return wire;
}

::tl::expected<WorkflowStoreChangeEventsRequestArguments, TransportFailure> decodeWorkflowStoreChangeEventsRequest(
    const ::rosa::behavior::grpc::WorkflowStoreChangeEventsRequest&) {
    WorkflowStoreChangeEventsRequestArguments decoded;
    return decoded;
}

::rosa::behavior::grpc::WorkflowStoreChangeEventsRequest encodeWorkflowStoreChangeEventsRequest(
    const WorkflowStoreChangeEventsRequestArguments&) {
    ::rosa::behavior::grpc::WorkflowStoreChangeEventsRequest wire;
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::behavior::CreateWorkflowError, ::rosa::TransportError>, TransportFailure>
decodeWorkflowStoreCreateWorkflowError(const ::rosa::behavior::grpc::WorkflowStoreCreateWorkflowError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::behavior::grpc::WorkflowStoreCreateWorkflowError::kCreateWorkflowError: {
        auto reason = decodeCreateWorkflowError(
            static_cast<::rosa::behavior::grpc::CreateWorkflowError>(wire.create_workflow_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::CreateWorkflowError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    case ::rosa::behavior::grpc::WorkflowStoreCreateWorkflowError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::behavior::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::CreateWorkflowError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::behavior::grpc::WorkflowStoreCreateWorkflowError encodeWorkflowStoreCreateWorkflowError(
    const ::rosa::Failure<::rosa::behavior::CreateWorkflowError, ::rosa::TransportError>& domain) {
    ::rosa::behavior::grpc::WorkflowStoreCreateWorkflowError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::behavior::CreateWorkflowError>()) {
        wire.set_create_workflow_error(
            encodeCreateWorkflowError(*domain.getIf<::rosa::behavior::CreateWorkflowError>()));
    }
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<WorkflowStoreCreateWorkflowRequestArguments, TransportFailure> decodeWorkflowStoreCreateWorkflowRequest(
    const ::rosa::behavior::grpc::WorkflowStoreCreateWorkflowRequest& wire) {
    WorkflowStoreCreateWorkflowRequestArguments decoded;
    if (!wire.has_input()) {
        return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field input"));
    }
    auto input_value = decodeCreateWorkflowInput(wire.input());
    if (!input_value) {
        return ::tl::unexpected(decodeAt(input_value.error(), "input"));
    }
    decoded.input = ::std::move(*input_value);
    return decoded;
}

::rosa::behavior::grpc::WorkflowStoreCreateWorkflowRequest encodeWorkflowStoreCreateWorkflowRequest(
    const WorkflowStoreCreateWorkflowRequestArguments& domain) {
    ::rosa::behavior::grpc::WorkflowStoreCreateWorkflowRequest wire;
    *wire.mutable_input() = encodeCreateWorkflowInput(domain.input);
    return wire;
}

::tl::expected<::tl::expected<::rosa::behavior::Workflow,
                              ::rosa::Failure<::rosa::behavior::CreateWorkflowError, ::rosa::TransportError>>,
               TransportFailure>
decodeWorkflowStoreCreateWorkflowResponse(const ::rosa::behavior::grpc::WorkflowStoreCreateWorkflowResponse& wire) {
    if (wire.result_case() == ::rosa::behavior::grpc::WorkflowStoreCreateWorkflowResponse::kError) {
        auto decoded = decodeWorkflowStoreCreateWorkflowError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<::rosa::behavior::Workflow,
                              ::rosa::Failure<::rosa::behavior::CreateWorkflowError, ::rosa::TransportError>>(
            ::tl::unexpected(::std::move(*decoded)));
    }
    ::rosa::behavior::Workflow decoded;
    if (!wire.has_ok()) {
        return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field ok"));
    }
    auto ok_value = decodeWorkflow(wire.ok());
    if (!ok_value) {
        return ::tl::unexpected(decodeAt(ok_value.error(), "ok"));
    }
    decoded = ::std::move(*ok_value);
    return ::tl::expected<::rosa::behavior::Workflow,
                          ::rosa::Failure<::rosa::behavior::CreateWorkflowError, ::rosa::TransportError>>(
        ::std::move(decoded));
}

::rosa::behavior::grpc::WorkflowStoreCreateWorkflowResponse encodeWorkflowStoreCreateWorkflowResponse(
    const ::tl::expected<::rosa::behavior::Workflow,
                         ::rosa::Failure<::rosa::behavior::CreateWorkflowError, ::rosa::TransportError>>& domain) {
    ::rosa::behavior::grpc::WorkflowStoreCreateWorkflowResponse wire;
    if (domain.has_value()) {
        *wire.mutable_ok() = encodeWorkflow(domain.value());
    } else {
        *wire.mutable_error() = encodeWorkflowStoreCreateWorkflowError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::behavior::DeleteWorkflowError, ::rosa::TransportError>, TransportFailure>
decodeWorkflowStoreDeleteWorkflowsError(const ::rosa::behavior::grpc::WorkflowStoreDeleteWorkflowsError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::behavior::grpc::WorkflowStoreDeleteWorkflowsError::kDeleteWorkflowError: {
        auto reason = decodeDeleteWorkflowError(
            static_cast<::rosa::behavior::grpc::DeleteWorkflowError>(wire.delete_workflow_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::DeleteWorkflowError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    case ::rosa::behavior::grpc::WorkflowStoreDeleteWorkflowsError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::behavior::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::DeleteWorkflowError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::behavior::grpc::WorkflowStoreDeleteWorkflowsError encodeWorkflowStoreDeleteWorkflowsError(
    const ::rosa::Failure<::rosa::behavior::DeleteWorkflowError, ::rosa::TransportError>& domain) {
    ::rosa::behavior::grpc::WorkflowStoreDeleteWorkflowsError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::behavior::DeleteWorkflowError>()) {
        wire.set_delete_workflow_error(
            encodeDeleteWorkflowError(*domain.getIf<::rosa::behavior::DeleteWorkflowError>()));
    }
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<WorkflowStoreDeleteWorkflowsRequestArguments, TransportFailure>
decodeWorkflowStoreDeleteWorkflowsRequest(const ::rosa::behavior::grpc::WorkflowStoreDeleteWorkflowsRequest& wire) {
    WorkflowStoreDeleteWorkflowsRequestArguments decoded;
    {
        auto checked = decodeSetChecked<::std::string>(
            wire.workflow_ids(), [](const ::std::string& value) -> ::tl::expected<::std::string, TransportFailure> {
                return ::tl::expected<::std::string, TransportFailure>(value);
            });
        if (!checked) {
            return ::tl::unexpected(decodeAt(checked.error(), "workflow_ids"));
        }
        decoded.workflowIds = ::std::move(*checked);
    }
    return decoded;
}

::rosa::behavior::grpc::WorkflowStoreDeleteWorkflowsRequest encodeWorkflowStoreDeleteWorkflowsRequest(
    const WorkflowStoreDeleteWorkflowsRequestArguments& domain) {
    ::rosa::behavior::grpc::WorkflowStoreDeleteWorkflowsRequest wire;
    for (const auto& item : domain.workflowIds) {
        wire.add_workflow_ids(item);
    }
    return wire;
}

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::behavior::DeleteWorkflowError, ::rosa::TransportError>>,
               TransportFailure>
decodeWorkflowStoreDeleteWorkflowsResponse(const ::rosa::behavior::grpc::WorkflowStoreDeleteWorkflowsResponse& wire) {
    if (wire.result_case() == ::rosa::behavior::grpc::WorkflowStoreDeleteWorkflowsResponse::kError) {
        auto decoded = decodeWorkflowStoreDeleteWorkflowsError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<void, ::rosa::Failure<::rosa::behavior::DeleteWorkflowError, ::rosa::TransportError>>(
            ::tl::unexpected(::std::move(*decoded)));
    }
    return ::tl::expected<void, ::rosa::Failure<::rosa::behavior::DeleteWorkflowError, ::rosa::TransportError>>();
}

::rosa::behavior::grpc::WorkflowStoreDeleteWorkflowsResponse encodeWorkflowStoreDeleteWorkflowsResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::behavior::DeleteWorkflowError, ::rosa::TransportError>>&
        domain) {
    ::rosa::behavior::grpc::WorkflowStoreDeleteWorkflowsResponse wire;
    if (domain.has_value()) {
        // A void success sets no arm.
    } else {
        *wire.mutable_error() = encodeWorkflowStoreDeleteWorkflowsError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::TransportError>, TransportFailure> decodeWorkflowStoreGetWorkflowError(
    const ::rosa::behavior::grpc::WorkflowStoreGetWorkflowError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::behavior::grpc::WorkflowStoreGetWorkflowError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::behavior::grpc::TransportError>(wire.transport_error()));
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

::rosa::behavior::grpc::WorkflowStoreGetWorkflowError encodeWorkflowStoreGetWorkflowError(
    const ::rosa::Failure<::rosa::TransportError>& domain) {
    ::rosa::behavior::grpc::WorkflowStoreGetWorkflowError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<WorkflowStoreGetWorkflowRequestArguments, TransportFailure> decodeWorkflowStoreGetWorkflowRequest(
    const ::rosa::behavior::grpc::WorkflowStoreGetWorkflowRequest& wire) {
    WorkflowStoreGetWorkflowRequestArguments decoded;
    decoded.workflowId = wire.workflow_id();
    return decoded;
}

::rosa::behavior::grpc::WorkflowStoreGetWorkflowRequest encodeWorkflowStoreGetWorkflowRequest(
    const WorkflowStoreGetWorkflowRequestArguments& domain) {
    ::rosa::behavior::grpc::WorkflowStoreGetWorkflowRequest wire;
    wire.set_workflow_id(domain.workflowId);
    return wire;
}

::tl::expected<::tl::expected<::tl::optional<::rosa::behavior::Workflow>, ::rosa::Failure<::rosa::TransportError>>,
               TransportFailure>
decodeWorkflowStoreGetWorkflowResponse(const ::rosa::behavior::grpc::WorkflowStoreGetWorkflowResponse& wire) {
    if (wire.result_case() == ::rosa::behavior::grpc::WorkflowStoreGetWorkflowResponse::kError) {
        auto decoded = decodeWorkflowStoreGetWorkflowError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<::tl::optional<::rosa::behavior::Workflow>, ::rosa::Failure<::rosa::TransportError>>(
            ::tl::unexpected(::std::move(*decoded)));
    }
    ::tl::optional<::rosa::behavior::Workflow> decoded;
    if (wire.has_ok()) {
        auto ok_value = decodeWorkflow(wire.ok());
        if (!ok_value) {
            return ::tl::unexpected(decodeAt(ok_value.error(), "ok"));
        }
        decoded = ::std::move(*ok_value);
    }
    return ::tl::expected<::tl::optional<::rosa::behavior::Workflow>, ::rosa::Failure<::rosa::TransportError>>(
        ::std::move(decoded));
}

::rosa::behavior::grpc::WorkflowStoreGetWorkflowResponse encodeWorkflowStoreGetWorkflowResponse(
    const ::tl::expected<::tl::optional<::rosa::behavior::Workflow>, ::rosa::Failure<::rosa::TransportError>>& domain) {
    ::rosa::behavior::grpc::WorkflowStoreGetWorkflowResponse wire;
    if (domain.has_value()) {
        if (domain.value()) {
            *wire.mutable_ok() = encodeWorkflow(*domain.value());
        }
    } else {
        *wire.mutable_error() = encodeWorkflowStoreGetWorkflowError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::TransportError>, TransportFailure> decodeWorkflowStoreListWorkflowsError(
    const ::rosa::behavior::grpc::WorkflowStoreListWorkflowsError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::behavior::grpc::WorkflowStoreListWorkflowsError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::behavior::grpc::TransportError>(wire.transport_error()));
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

::rosa::behavior::grpc::WorkflowStoreListWorkflowsError encodeWorkflowStoreListWorkflowsError(
    const ::rosa::Failure<::rosa::TransportError>& domain) {
    ::rosa::behavior::grpc::WorkflowStoreListWorkflowsError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<WorkflowStoreListWorkflowsRequestArguments, TransportFailure> decodeWorkflowStoreListWorkflowsRequest(
    const ::rosa::behavior::grpc::WorkflowStoreListWorkflowsRequest&) {
    WorkflowStoreListWorkflowsRequestArguments decoded;
    return decoded;
}

::rosa::behavior::grpc::WorkflowStoreListWorkflowsRequest encodeWorkflowStoreListWorkflowsRequest(
    const WorkflowStoreListWorkflowsRequestArguments&) {
    ::rosa::behavior::grpc::WorkflowStoreListWorkflowsRequest wire;
    return wire;
}

::tl::expected<::tl::expected<::std::vector<::rosa::behavior::Workflow>, ::rosa::Failure<::rosa::TransportError>>,
               TransportFailure>
decodeWorkflowStoreListWorkflowsResponse(const ::rosa::behavior::grpc::WorkflowStoreListWorkflowsResponse& wire) {
    if (wire.result_case() == ::rosa::behavior::grpc::WorkflowStoreListWorkflowsResponse::kError) {
        auto decoded = decodeWorkflowStoreListWorkflowsError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<::std::vector<::rosa::behavior::Workflow>, ::rosa::Failure<::rosa::TransportError>>(
            ::tl::unexpected(::std::move(*decoded)));
    }
    ::std::vector<::rosa::behavior::Workflow> decoded;
    if (!wire.has_ok()) {
        return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field ok"));
    }
    {
        ::std::vector<::rosa::behavior::Workflow> collected;
        for (const auto& element : wire.ok().value()) {
            auto leaf_value = decodeWorkflow(element);
            if (!leaf_value) {
                return ::tl::unexpected(
                    decodeAt(leaf_value.error(), "value[" + ::std::to_string(collected.size()) + "]"));
            }
            collected.push_back(::std::move(*leaf_value));
        }
        decoded = ::std::move(collected);
    }
    return ::tl::expected<::std::vector<::rosa::behavior::Workflow>, ::rosa::Failure<::rosa::TransportError>>(
        ::std::move(decoded));
}

::rosa::behavior::grpc::WorkflowStoreListWorkflowsResponse encodeWorkflowStoreListWorkflowsResponse(
    const ::tl::expected<::std::vector<::rosa::behavior::Workflow>, ::rosa::Failure<::rosa::TransportError>>& domain) {
    ::rosa::behavior::grpc::WorkflowStoreListWorkflowsResponse wire;
    if (domain.has_value()) {
        wire.mutable_ok();
        for (const auto& item : domain.value()) {
            *(*wire.mutable_ok()).add_value() = encodeWorkflow(item);
        }
    } else {
        *wire.mutable_error() = encodeWorkflowStoreListWorkflowsError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::behavior::UpdateWorkflowError, ::rosa::TransportError>, TransportFailure>
decodeWorkflowStoreUpdateWorkflowError(const ::rosa::behavior::grpc::WorkflowStoreUpdateWorkflowError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::behavior::grpc::WorkflowStoreUpdateWorkflowError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::behavior::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::UpdateWorkflowError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    case ::rosa::behavior::grpc::WorkflowStoreUpdateWorkflowError::kUpdateWorkflowError: {
        auto reason = decodeUpdateWorkflowError(
            static_cast<::rosa::behavior::grpc::UpdateWorkflowError>(wire.update_workflow_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::UpdateWorkflowError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::behavior::grpc::WorkflowStoreUpdateWorkflowError encodeWorkflowStoreUpdateWorkflowError(
    const ::rosa::Failure<::rosa::behavior::UpdateWorkflowError, ::rosa::TransportError>& domain) {
    ::rosa::behavior::grpc::WorkflowStoreUpdateWorkflowError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    if (domain.holds<::rosa::behavior::UpdateWorkflowError>()) {
        wire.set_update_workflow_error(
            encodeUpdateWorkflowError(*domain.getIf<::rosa::behavior::UpdateWorkflowError>()));
    }
    return wire;
}

::tl::expected<WorkflowStoreUpdateWorkflowRequestArguments, TransportFailure> decodeWorkflowStoreUpdateWorkflowRequest(
    const ::rosa::behavior::grpc::WorkflowStoreUpdateWorkflowRequest& wire) {
    WorkflowStoreUpdateWorkflowRequestArguments decoded;
    if (!wire.has_input()) {
        return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field input"));
    }
    auto input_value = decodeUpdateWorkflowInput(wire.input());
    if (!input_value) {
        return ::tl::unexpected(decodeAt(input_value.error(), "input"));
    }
    decoded.input = ::std::move(*input_value);
    decoded.workflowId = wire.workflow_id();
    return decoded;
}

::rosa::behavior::grpc::WorkflowStoreUpdateWorkflowRequest encodeWorkflowStoreUpdateWorkflowRequest(
    const WorkflowStoreUpdateWorkflowRequestArguments& domain) {
    ::rosa::behavior::grpc::WorkflowStoreUpdateWorkflowRequest wire;
    *wire.mutable_input() = encodeUpdateWorkflowInput(domain.input);
    wire.set_workflow_id(domain.workflowId);
    return wire;
}

::tl::expected<::tl::expected<::rosa::behavior::Workflow,
                              ::rosa::Failure<::rosa::behavior::UpdateWorkflowError, ::rosa::TransportError>>,
               TransportFailure>
decodeWorkflowStoreUpdateWorkflowResponse(const ::rosa::behavior::grpc::WorkflowStoreUpdateWorkflowResponse& wire) {
    if (wire.result_case() == ::rosa::behavior::grpc::WorkflowStoreUpdateWorkflowResponse::kError) {
        auto decoded = decodeWorkflowStoreUpdateWorkflowError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<::rosa::behavior::Workflow,
                              ::rosa::Failure<::rosa::behavior::UpdateWorkflowError, ::rosa::TransportError>>(
            ::tl::unexpected(::std::move(*decoded)));
    }
    ::rosa::behavior::Workflow decoded;
    if (!wire.has_ok()) {
        return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field ok"));
    }
    auto ok_value = decodeWorkflow(wire.ok());
    if (!ok_value) {
        return ::tl::unexpected(decodeAt(ok_value.error(), "ok"));
    }
    decoded = ::std::move(*ok_value);
    return ::tl::expected<::rosa::behavior::Workflow,
                          ::rosa::Failure<::rosa::behavior::UpdateWorkflowError, ::rosa::TransportError>>(
        ::std::move(decoded));
}

::rosa::behavior::grpc::WorkflowStoreUpdateWorkflowResponse encodeWorkflowStoreUpdateWorkflowResponse(
    const ::tl::expected<::rosa::behavior::Workflow,
                         ::rosa::Failure<::rosa::behavior::UpdateWorkflowError, ::rosa::TransportError>>& domain) {
    ::rosa::behavior::grpc::WorkflowStoreUpdateWorkflowResponse wire;
    if (domain.has_value()) {
        *wire.mutable_ok() = encodeWorkflow(domain.value());
    } else {
        *wire.mutable_error() = encodeWorkflowStoreUpdateWorkflowError(domain.error());
    }
    return wire;
}

::rosa::behavior::grpc::ChildSkillObservationError encodeChildSkillObservationError(
    ::rosa::behavior::ChildSkillObservationError domain) {
    switch (domain) {
    case ::rosa::behavior::ChildSkillObservationError::kChildSkillExecutionNotFound:
        return ::rosa::behavior::grpc::ChildSkillObservationError::
            CHILD_SKILL_OBSERVATION_ERROR_CHILD_SKILL_EXECUTION_NOT_FOUND;
    }
    throw ::std::invalid_argument("unknown Domain enum value");
}

::tl::expected<::rosa::behavior::ChildSkillObservationError, TransportFailure> decodeChildSkillObservationError(
    ::rosa::behavior::grpc::ChildSkillObservationError wire) {
    return decodeEnumChecked(wire, ::rosa::behavior::grpc::ChildSkillObservationError_IsValid,
                             [](const ::rosa::behavior::grpc::ChildSkillObservationError value) {
                                 switch (value) {
                                 case ::rosa::behavior::grpc::ChildSkillObservationError::
                                     CHILD_SKILL_OBSERVATION_ERROR_CHILD_SKILL_EXECUTION_NOT_FOUND:
                                     return ::rosa::behavior::ChildSkillObservationError::kChildSkillExecutionNotFound;
                                 default:
                                     break;
                                 }
                                 return ::rosa::behavior::ChildSkillObservationError::kChildSkillExecutionNotFound;
                             });
}

::rosa::behavior::grpc::ChildSkillSchedulingError encodeChildSkillSchedulingError(
    ::rosa::behavior::ChildSkillSchedulingError domain) {
    switch (domain) {
    case ::rosa::behavior::ChildSkillSchedulingError::kChildSkillExecutionAlreadyTerminated:
        return ::rosa::behavior::grpc::ChildSkillSchedulingError::
            CHILD_SKILL_SCHEDULING_ERROR_CHILD_SKILL_EXECUTION_ALREADY_TERMINATED;
    case ::rosa::behavior::ChildSkillSchedulingError::kChildSkillNotFound:
        return ::rosa::behavior::grpc::ChildSkillSchedulingError::CHILD_SKILL_SCHEDULING_ERROR_CHILD_SKILL_NOT_FOUND;
    case ::rosa::behavior::ChildSkillSchedulingError::kInvalidChildSkillExecutionState:
        return ::rosa::behavior::grpc::ChildSkillSchedulingError::
            CHILD_SKILL_SCHEDULING_ERROR_INVALID_CHILD_SKILL_EXECUTION_STATE;
    case ::rosa::behavior::ChildSkillSchedulingError::kInvalidParentSkillExecutionState:
        return ::rosa::behavior::grpc::ChildSkillSchedulingError::
            CHILD_SKILL_SCHEDULING_ERROR_INVALID_PARENT_SKILL_EXECUTION_STATE;
    case ::rosa::behavior::ChildSkillSchedulingError::kPauseNotSupported:
        return ::rosa::behavior::grpc::ChildSkillSchedulingError::CHILD_SKILL_SCHEDULING_ERROR_PAUSE_NOT_SUPPORTED;
    case ::rosa::behavior::ChildSkillSchedulingError::kSkillExecutionAlreadyTerminated:
        return ::rosa::behavior::grpc::ChildSkillSchedulingError::
            CHILD_SKILL_SCHEDULING_ERROR_SKILL_EXECUTION_ALREADY_TERMINATED;
    }
    throw ::std::invalid_argument("unknown Domain enum value");
}

::tl::expected<::rosa::behavior::ChildSkillSchedulingError, TransportFailure> decodeChildSkillSchedulingError(
    ::rosa::behavior::grpc::ChildSkillSchedulingError wire) {
    return decodeEnumChecked(
        wire, ::rosa::behavior::grpc::ChildSkillSchedulingError_IsValid,
        [](const ::rosa::behavior::grpc::ChildSkillSchedulingError value) {
            switch (value) {
            case ::rosa::behavior::grpc::ChildSkillSchedulingError::
                CHILD_SKILL_SCHEDULING_ERROR_CHILD_SKILL_EXECUTION_ALREADY_TERMINATED:
                return ::rosa::behavior::ChildSkillSchedulingError::kChildSkillExecutionAlreadyTerminated;
            case ::rosa::behavior::grpc::ChildSkillSchedulingError::CHILD_SKILL_SCHEDULING_ERROR_CHILD_SKILL_NOT_FOUND:
                return ::rosa::behavior::ChildSkillSchedulingError::kChildSkillNotFound;
            case ::rosa::behavior::grpc::ChildSkillSchedulingError::
                CHILD_SKILL_SCHEDULING_ERROR_INVALID_CHILD_SKILL_EXECUTION_STATE:
                return ::rosa::behavior::ChildSkillSchedulingError::kInvalidChildSkillExecutionState;
            case ::rosa::behavior::grpc::ChildSkillSchedulingError::
                CHILD_SKILL_SCHEDULING_ERROR_INVALID_PARENT_SKILL_EXECUTION_STATE:
                return ::rosa::behavior::ChildSkillSchedulingError::kInvalidParentSkillExecutionState;
            case ::rosa::behavior::grpc::ChildSkillSchedulingError::CHILD_SKILL_SCHEDULING_ERROR_PAUSE_NOT_SUPPORTED:
                return ::rosa::behavior::ChildSkillSchedulingError::kPauseNotSupported;
            case ::rosa::behavior::grpc::ChildSkillSchedulingError::
                CHILD_SKILL_SCHEDULING_ERROR_SKILL_EXECUTION_ALREADY_TERMINATED:
                return ::rosa::behavior::ChildSkillSchedulingError::kSkillExecutionAlreadyTerminated;
            default:
                break;
            }
            return ::rosa::behavior::ChildSkillSchedulingError::kChildSkillExecutionAlreadyTerminated;
        });
}

::rosa::behavior::grpc::ControlSkillExecutionError encodeControlSkillExecutionError(
    ::rosa::behavior::detail::ControlSkillExecutionError domain) {
    switch (domain) {
    case ::rosa::behavior::detail::ControlSkillExecutionError::kInvalidSkillExecutionState:
        return ::rosa::behavior::grpc::ControlSkillExecutionError::
            CONTROL_SKILL_EXECUTION_ERROR_INVALID_SKILL_EXECUTION_STATE;
    case ::rosa::behavior::detail::ControlSkillExecutionError::kSkillExecutionControlFailed:
        return ::rosa::behavior::grpc::ControlSkillExecutionError::
            CONTROL_SKILL_EXECUTION_ERROR_SKILL_EXECUTION_CONTROL_FAILED;
    case ::rosa::behavior::detail::ControlSkillExecutionError::kSkillExecutionNotFound:
        return ::rosa::behavior::grpc::ControlSkillExecutionError::
            CONTROL_SKILL_EXECUTION_ERROR_SKILL_EXECUTION_NOT_FOUND;
    }
    throw ::std::invalid_argument("unknown Domain enum value");
}

::tl::expected<::rosa::behavior::detail::ControlSkillExecutionError, TransportFailure> decodeControlSkillExecutionError(
    ::rosa::behavior::grpc::ControlSkillExecutionError wire) {
    return decodeEnumChecked(
        wire, ::rosa::behavior::grpc::ControlSkillExecutionError_IsValid,
        [](const ::rosa::behavior::grpc::ControlSkillExecutionError value) {
            switch (value) {
            case ::rosa::behavior::grpc::ControlSkillExecutionError::
                CONTROL_SKILL_EXECUTION_ERROR_INVALID_SKILL_EXECUTION_STATE:
                return ::rosa::behavior::detail::ControlSkillExecutionError::kInvalidSkillExecutionState;
            case ::rosa::behavior::grpc::ControlSkillExecutionError::
                CONTROL_SKILL_EXECUTION_ERROR_SKILL_EXECUTION_CONTROL_FAILED:
                return ::rosa::behavior::detail::ControlSkillExecutionError::kSkillExecutionControlFailed;
            case ::rosa::behavior::grpc::ControlSkillExecutionError::
                CONTROL_SKILL_EXECUTION_ERROR_SKILL_EXECUTION_NOT_FOUND:
                return ::rosa::behavior::detail::ControlSkillExecutionError::kSkillExecutionNotFound;
            default:
                break;
            }
            return ::rosa::behavior::detail::ControlSkillExecutionError::kInvalidSkillExecutionState;
        });
}

::rosa::behavior::grpc::CreateWorkflowError encodeCreateWorkflowError(::rosa::behavior::CreateWorkflowError domain) {
    switch (domain) {
    case ::rosa::behavior::CreateWorkflowError::kInstructionValidationFailed:
        return ::rosa::behavior::grpc::CreateWorkflowError::CREATE_WORKFLOW_ERROR_INSTRUCTION_VALIDATION_FAILED;
    case ::rosa::behavior::CreateWorkflowError::kSkillNotAvailable:
        return ::rosa::behavior::grpc::CreateWorkflowError::CREATE_WORKFLOW_ERROR_SKILL_NOT_AVAILABLE;
    case ::rosa::behavior::CreateWorkflowError::kWorkflowValidationFailed:
        return ::rosa::behavior::grpc::CreateWorkflowError::CREATE_WORKFLOW_ERROR_WORKFLOW_VALIDATION_FAILED;
    }
    throw ::std::invalid_argument("unknown Domain enum value");
}

::tl::expected<::rosa::behavior::CreateWorkflowError, TransportFailure> decodeCreateWorkflowError(
    ::rosa::behavior::grpc::CreateWorkflowError wire) {
    return decodeEnumChecked(
        wire, ::rosa::behavior::grpc::CreateWorkflowError_IsValid,
        [](const ::rosa::behavior::grpc::CreateWorkflowError value) {
            switch (value) {
            case ::rosa::behavior::grpc::CreateWorkflowError::CREATE_WORKFLOW_ERROR_INSTRUCTION_VALIDATION_FAILED:
                return ::rosa::behavior::CreateWorkflowError::kInstructionValidationFailed;
            case ::rosa::behavior::grpc::CreateWorkflowError::CREATE_WORKFLOW_ERROR_SKILL_NOT_AVAILABLE:
                return ::rosa::behavior::CreateWorkflowError::kSkillNotAvailable;
            case ::rosa::behavior::grpc::CreateWorkflowError::CREATE_WORKFLOW_ERROR_WORKFLOW_VALIDATION_FAILED:
                return ::rosa::behavior::CreateWorkflowError::kWorkflowValidationFailed;
            default:
                break;
            }
            return ::rosa::behavior::CreateWorkflowError::kInstructionValidationFailed;
        });
}

::rosa::behavior::grpc::DeleteWorkflowError encodeDeleteWorkflowError(::rosa::behavior::DeleteWorkflowError domain) {
    switch (domain) {
    case ::rosa::behavior::DeleteWorkflowError::kWorkflowExecutionActivelyRunning:
        return ::rosa::behavior::grpc::DeleteWorkflowError::DELETE_WORKFLOW_ERROR_WORKFLOW_EXECUTION_ACTIVELY_RUNNING;
    }
    throw ::std::invalid_argument("unknown Domain enum value");
}

::tl::expected<::rosa::behavior::DeleteWorkflowError, TransportFailure> decodeDeleteWorkflowError(
    ::rosa::behavior::grpc::DeleteWorkflowError wire) {
    return decodeEnumChecked(
        wire, ::rosa::behavior::grpc::DeleteWorkflowError_IsValid,
        [](const ::rosa::behavior::grpc::DeleteWorkflowError value) {
            switch (value) {
            case ::rosa::behavior::grpc::DeleteWorkflowError::DELETE_WORKFLOW_ERROR_WORKFLOW_EXECUTION_ACTIVELY_RUNNING:
                return ::rosa::behavior::DeleteWorkflowError::kWorkflowExecutionActivelyRunning;
            default:
                break;
            }
            return ::rosa::behavior::DeleteWorkflowError::kWorkflowExecutionActivelyRunning;
        });
}

::rosa::behavior::grpc::EStopAction encodeEStopAction(::rosa::behavior::EStopAction domain) {
    switch (domain) {
    case ::rosa::behavior::EStopAction::kPaused:
        return ::rosa::behavior::grpc::EStopAction::ESTOP_ACTION_PAUSED;
    case ::rosa::behavior::EStopAction::kStopped:
        return ::rosa::behavior::grpc::EStopAction::ESTOP_ACTION_STOPPED;
    }
    throw ::std::invalid_argument("unknown Domain enum value");
}

::tl::expected<::rosa::behavior::EStopAction, TransportFailure> decodeEStopAction(
    ::rosa::behavior::grpc::EStopAction wire) {
    return decodeEnumChecked(wire, ::rosa::behavior::grpc::EStopAction_IsValid,
                             [](const ::rosa::behavior::grpc::EStopAction value) {
                                 switch (value) {
                                 case ::rosa::behavior::grpc::EStopAction::ESTOP_ACTION_PAUSED:
                                     return ::rosa::behavior::EStopAction::kPaused;
                                 case ::rosa::behavior::grpc::EStopAction::ESTOP_ACTION_STOPPED:
                                     return ::rosa::behavior::EStopAction::kStopped;
                                 default:
                                     break;
                                 }
                                 return ::rosa::behavior::EStopAction::kPaused;
                             });
}

::rosa::behavior::grpc::RegisterSkillsError encodeRegisterSkillsError(
    ::rosa::behavior::detail::RegisterSkillsError domain) {
    switch (domain) {
    case ::rosa::behavior::detail::RegisterSkillsError::kConflictingSkillMetadata:
        return ::rosa::behavior::grpc::RegisterSkillsError::REGISTER_SKILLS_ERROR_CONFLICTING_SKILL_METADATA;
    case ::rosa::behavior::detail::RegisterSkillsError::kDuplicateSkillMetadata:
        return ::rosa::behavior::grpc::RegisterSkillsError::REGISTER_SKILLS_ERROR_DUPLICATE_SKILL_METADATA;
    case ::rosa::behavior::detail::RegisterSkillsError::kInvalidMaximumInstances:
        return ::rosa::behavior::grpc::RegisterSkillsError::REGISTER_SKILLS_ERROR_INVALID_MAXIMUM_INSTANCES;
    case ::rosa::behavior::detail::RegisterSkillsError::kInvalidSkillMetadata:
        return ::rosa::behavior::grpc::RegisterSkillsError::REGISTER_SKILLS_ERROR_INVALID_SKILL_METADATA;
    case ::rosa::behavior::detail::RegisterSkillsError::kInvalidSkillSchema:
        return ::rosa::behavior::grpc::RegisterSkillsError::REGISTER_SKILLS_ERROR_INVALID_SKILL_SCHEMA;
    case ::rosa::behavior::detail::RegisterSkillsError::kSkillsAlreadyRegistered:
        return ::rosa::behavior::grpc::RegisterSkillsError::REGISTER_SKILLS_ERROR_SKILLS_ALREADY_REGISTERED;
    }
    throw ::std::invalid_argument("unknown Domain enum value");
}

::tl::expected<::rosa::behavior::detail::RegisterSkillsError, TransportFailure> decodeRegisterSkillsError(
    ::rosa::behavior::grpc::RegisterSkillsError wire) {
    return decodeEnumChecked(
        wire, ::rosa::behavior::grpc::RegisterSkillsError_IsValid,
        [](const ::rosa::behavior::grpc::RegisterSkillsError value) {
            switch (value) {
            case ::rosa::behavior::grpc::RegisterSkillsError::REGISTER_SKILLS_ERROR_CONFLICTING_SKILL_METADATA:
                return ::rosa::behavior::detail::RegisterSkillsError::kConflictingSkillMetadata;
            case ::rosa::behavior::grpc::RegisterSkillsError::REGISTER_SKILLS_ERROR_DUPLICATE_SKILL_METADATA:
                return ::rosa::behavior::detail::RegisterSkillsError::kDuplicateSkillMetadata;
            case ::rosa::behavior::grpc::RegisterSkillsError::REGISTER_SKILLS_ERROR_INVALID_MAXIMUM_INSTANCES:
                return ::rosa::behavior::detail::RegisterSkillsError::kInvalidMaximumInstances;
            case ::rosa::behavior::grpc::RegisterSkillsError::REGISTER_SKILLS_ERROR_INVALID_SKILL_METADATA:
                return ::rosa::behavior::detail::RegisterSkillsError::kInvalidSkillMetadata;
            case ::rosa::behavior::grpc::RegisterSkillsError::REGISTER_SKILLS_ERROR_INVALID_SKILL_SCHEMA:
                return ::rosa::behavior::detail::RegisterSkillsError::kInvalidSkillSchema;
            case ::rosa::behavior::grpc::RegisterSkillsError::REGISTER_SKILLS_ERROR_SKILLS_ALREADY_REGISTERED:
                return ::rosa::behavior::detail::RegisterSkillsError::kSkillsAlreadyRegistered;
            default:
                break;
            }
            return ::rosa::behavior::detail::RegisterSkillsError::kConflictingSkillMetadata;
        });
}

::rosa::behavior::grpc::RestoreSkillExecutionError encodeRestoreSkillExecutionError(
    ::rosa::behavior::detail::RestoreSkillExecutionError domain) {
    switch (domain) {
    case ::rosa::behavior::detail::RestoreSkillExecutionError::kSkillExecutionAlreadyExists:
        return ::rosa::behavior::grpc::RestoreSkillExecutionError::
            RESTORE_SKILL_EXECUTION_ERROR_SKILL_EXECUTION_ALREADY_EXISTS;
    case ::rosa::behavior::detail::RestoreSkillExecutionError::kSkillExecutionRestoreFailed:
        return ::rosa::behavior::grpc::RestoreSkillExecutionError::
            RESTORE_SKILL_EXECUTION_ERROR_SKILL_EXECUTION_RESTORE_FAILED;
    case ::rosa::behavior::detail::RestoreSkillExecutionError::kSkillNotHosted:
        return ::rosa::behavior::grpc::RestoreSkillExecutionError::RESTORE_SKILL_EXECUTION_ERROR_SKILL_NOT_HOSTED;
    }
    throw ::std::invalid_argument("unknown Domain enum value");
}

::tl::expected<::rosa::behavior::detail::RestoreSkillExecutionError, TransportFailure> decodeRestoreSkillExecutionError(
    ::rosa::behavior::grpc::RestoreSkillExecutionError wire) {
    return decodeEnumChecked(
        wire, ::rosa::behavior::grpc::RestoreSkillExecutionError_IsValid,
        [](const ::rosa::behavior::grpc::RestoreSkillExecutionError value) {
            switch (value) {
            case ::rosa::behavior::grpc::RestoreSkillExecutionError::
                RESTORE_SKILL_EXECUTION_ERROR_SKILL_EXECUTION_ALREADY_EXISTS:
                return ::rosa::behavior::detail::RestoreSkillExecutionError::kSkillExecutionAlreadyExists;
            case ::rosa::behavior::grpc::RestoreSkillExecutionError::
                RESTORE_SKILL_EXECUTION_ERROR_SKILL_EXECUTION_RESTORE_FAILED:
                return ::rosa::behavior::detail::RestoreSkillExecutionError::kSkillExecutionRestoreFailed;
            case ::rosa::behavior::grpc::RestoreSkillExecutionError::RESTORE_SKILL_EXECUTION_ERROR_SKILL_NOT_HOSTED:
                return ::rosa::behavior::detail::RestoreSkillExecutionError::kSkillNotHosted;
            default:
                break;
            }
            return ::rosa::behavior::detail::RestoreSkillExecutionError::kSkillExecutionAlreadyExists;
        });
}

::rosa::behavior::grpc::ResumeSkillHostSessionError encodeResumeSkillHostSessionError(
    ::rosa::behavior::detail::ResumeSkillHostSessionError domain) {
    switch (domain) {
    case ::rosa::behavior::detail::ResumeSkillHostSessionError::kInvalidControlPlaneEpoch:
        return ::rosa::behavior::grpc::ResumeSkillHostSessionError::
            RESUME_SKILL_HOST_SESSION_ERROR_INVALID_CONTROL_PLANE_EPOCH;
    case ::rosa::behavior::detail::ResumeSkillHostSessionError::kSkillHostSessionAlreadyActive:
        return ::rosa::behavior::grpc::ResumeSkillHostSessionError::
            RESUME_SKILL_HOST_SESSION_ERROR_SKILL_HOST_SESSION_ALREADY_ACTIVE;
    case ::rosa::behavior::detail::ResumeSkillHostSessionError::kSkillHostSessionNotFound:
        return ::rosa::behavior::grpc::ResumeSkillHostSessionError::
            RESUME_SKILL_HOST_SESSION_ERROR_SKILL_HOST_SESSION_NOT_FOUND;
    }
    throw ::std::invalid_argument("unknown Domain enum value");
}

::tl::expected<::rosa::behavior::detail::ResumeSkillHostSessionError, TransportFailure>
decodeResumeSkillHostSessionError(::rosa::behavior::grpc::ResumeSkillHostSessionError wire) {
    return decodeEnumChecked(
        wire, ::rosa::behavior::grpc::ResumeSkillHostSessionError_IsValid,
        [](const ::rosa::behavior::grpc::ResumeSkillHostSessionError value) {
            switch (value) {
            case ::rosa::behavior::grpc::ResumeSkillHostSessionError::
                RESUME_SKILL_HOST_SESSION_ERROR_INVALID_CONTROL_PLANE_EPOCH:
                return ::rosa::behavior::detail::ResumeSkillHostSessionError::kInvalidControlPlaneEpoch;
            case ::rosa::behavior::grpc::ResumeSkillHostSessionError::
                RESUME_SKILL_HOST_SESSION_ERROR_SKILL_HOST_SESSION_ALREADY_ACTIVE:
                return ::rosa::behavior::detail::ResumeSkillHostSessionError::kSkillHostSessionAlreadyActive;
            case ::rosa::behavior::grpc::ResumeSkillHostSessionError::
                RESUME_SKILL_HOST_SESSION_ERROR_SKILL_HOST_SESSION_NOT_FOUND:
                return ::rosa::behavior::detail::ResumeSkillHostSessionError::kSkillHostSessionNotFound;
            default:
                break;
            }
            return ::rosa::behavior::detail::ResumeSkillHostSessionError::kInvalidControlPlaneEpoch;
        });
}

::rosa::behavior::grpc::SkillFailureKind encodeSkillFailureKind(::rosa::behavior::SkillFailureKind domain) {
    switch (domain) {
    case ::rosa::behavior::SkillFailureKind::kSkill:
        return ::rosa::behavior::grpc::SkillFailureKind::SKILL_FAILURE_KIND_SKILL;
    case ::rosa::behavior::SkillFailureKind::kSystem:
        return ::rosa::behavior::grpc::SkillFailureKind::SKILL_FAILURE_KIND_SYSTEM;
    }
    throw ::std::invalid_argument("unknown Domain enum value");
}

::tl::expected<::rosa::behavior::SkillFailureKind, TransportFailure> decodeSkillFailureKind(
    ::rosa::behavior::grpc::SkillFailureKind wire) {
    return decodeEnumChecked(wire, ::rosa::behavior::grpc::SkillFailureKind_IsValid,
                             [](const ::rosa::behavior::grpc::SkillFailureKind value) {
                                 switch (value) {
                                 case ::rosa::behavior::grpc::SkillFailureKind::SKILL_FAILURE_KIND_SKILL:
                                     return ::rosa::behavior::SkillFailureKind::kSkill;
                                 case ::rosa::behavior::grpc::SkillFailureKind::SKILL_FAILURE_KIND_SYSTEM:
                                     return ::rosa::behavior::SkillFailureKind::kSystem;
                                 default:
                                     break;
                                 }
                                 return ::rosa::behavior::SkillFailureKind::kSkill;
                             });
}

::rosa::behavior::grpc::SkillHostSessionError encodeSkillHostSessionError(
    ::rosa::behavior::detail::SkillHostSessionError domain) {
    switch (domain) {
    case ::rosa::behavior::detail::SkillHostSessionError::kInvalidControlPlaneEpoch:
        return ::rosa::behavior::grpc::SkillHostSessionError::SKILL_HOST_SESSION_ERROR_INVALID_CONTROL_PLANE_EPOCH;
    case ::rosa::behavior::detail::SkillHostSessionError::kSkillHostSessionNotFound:
        return ::rosa::behavior::grpc::SkillHostSessionError::SKILL_HOST_SESSION_ERROR_SKILL_HOST_SESSION_NOT_FOUND;
    case ::rosa::behavior::detail::SkillHostSessionError::kStaleSkillHostSession:
        return ::rosa::behavior::grpc::SkillHostSessionError::SKILL_HOST_SESSION_ERROR_STALE_SKILL_HOST_SESSION;
    }
    throw ::std::invalid_argument("unknown Domain enum value");
}

::tl::expected<::rosa::behavior::detail::SkillHostSessionError, TransportFailure> decodeSkillHostSessionError(
    ::rosa::behavior::grpc::SkillHostSessionError wire) {
    return decodeEnumChecked(
        wire, ::rosa::behavior::grpc::SkillHostSessionError_IsValid,
        [](const ::rosa::behavior::grpc::SkillHostSessionError value) {
            switch (value) {
            case ::rosa::behavior::grpc::SkillHostSessionError::SKILL_HOST_SESSION_ERROR_INVALID_CONTROL_PLANE_EPOCH:
                return ::rosa::behavior::detail::SkillHostSessionError::kInvalidControlPlaneEpoch;
            case ::rosa::behavior::grpc::SkillHostSessionError::SKILL_HOST_SESSION_ERROR_SKILL_HOST_SESSION_NOT_FOUND:
                return ::rosa::behavior::detail::SkillHostSessionError::kSkillHostSessionNotFound;
            case ::rosa::behavior::grpc::SkillHostSessionError::SKILL_HOST_SESSION_ERROR_STALE_SKILL_HOST_SESSION:
                return ::rosa::behavior::detail::SkillHostSessionError::kStaleSkillHostSession;
            default:
                break;
            }
            return ::rosa::behavior::detail::SkillHostSessionError::kInvalidControlPlaneEpoch;
        });
}

::rosa::behavior::grpc::SkillReportingError encodeSkillReportingError(::rosa::behavior::SkillReportingError domain) {
    switch (domain) {
    case ::rosa::behavior::SkillReportingError::kInternalSystemError:
        return ::rosa::behavior::grpc::SkillReportingError::SKILL_REPORTING_ERROR_INTERNAL_SYSTEM_ERROR;
    case ::rosa::behavior::SkillReportingError::kInvalidSkillExecutionState:
        return ::rosa::behavior::grpc::SkillReportingError::SKILL_REPORTING_ERROR_INVALID_SKILL_EXECUTION_STATE;
    case ::rosa::behavior::SkillReportingError::kInFlightDescendantsRemaining:
        return ::rosa::behavior::grpc::SkillReportingError::SKILL_REPORTING_ERROR_IN_FLIGHT_DESCENDANTS_REMAINING;
    case ::rosa::behavior::SkillReportingError::kProtocolViolation:
        return ::rosa::behavior::grpc::SkillReportingError::SKILL_REPORTING_ERROR_PROTOCOL_VIOLATION;
    case ::rosa::behavior::SkillReportingError::kSkillExecutionAlreadyTerminated:
        return ::rosa::behavior::grpc::SkillReportingError::SKILL_REPORTING_ERROR_SKILL_EXECUTION_ALREADY_TERMINATED;
    }
    throw ::std::invalid_argument("unknown Domain enum value");
}

::tl::expected<::rosa::behavior::SkillReportingError, TransportFailure> decodeSkillReportingError(
    ::rosa::behavior::grpc::SkillReportingError wire) {
    return decodeEnumChecked(
        wire, ::rosa::behavior::grpc::SkillReportingError_IsValid,
        [](const ::rosa::behavior::grpc::SkillReportingError value) {
            switch (value) {
            case ::rosa::behavior::grpc::SkillReportingError::SKILL_REPORTING_ERROR_INTERNAL_SYSTEM_ERROR:
                return ::rosa::behavior::SkillReportingError::kInternalSystemError;
            case ::rosa::behavior::grpc::SkillReportingError::SKILL_REPORTING_ERROR_INVALID_SKILL_EXECUTION_STATE:
                return ::rosa::behavior::SkillReportingError::kInvalidSkillExecutionState;
            case ::rosa::behavior::grpc::SkillReportingError::SKILL_REPORTING_ERROR_IN_FLIGHT_DESCENDANTS_REMAINING:
                return ::rosa::behavior::SkillReportingError::kInFlightDescendantsRemaining;
            case ::rosa::behavior::grpc::SkillReportingError::SKILL_REPORTING_ERROR_PROTOCOL_VIOLATION:
                return ::rosa::behavior::SkillReportingError::kProtocolViolation;
            case ::rosa::behavior::grpc::SkillReportingError::SKILL_REPORTING_ERROR_SKILL_EXECUTION_ALREADY_TERMINATED:
                return ::rosa::behavior::SkillReportingError::kSkillExecutionAlreadyTerminated;
            default:
                break;
            }
            return ::rosa::behavior::SkillReportingError::kInternalSystemError;
        });
}

::rosa::behavior::grpc::SkillStarterKind encodeSkillStarterKind(::rosa::behavior::SkillStarterKind domain) {
    switch (domain) {
    case ::rosa::behavior::SkillStarterKind::kParentSkill:
        return ::rosa::behavior::grpc::SkillStarterKind::SKILL_STARTER_KIND_PARENT_SKILL;
    case ::rosa::behavior::SkillStarterKind::kSystem:
        return ::rosa::behavior::grpc::SkillStarterKind::SKILL_STARTER_KIND_SYSTEM;
    case ::rosa::behavior::SkillStarterKind::kWorkflow:
        return ::rosa::behavior::grpc::SkillStarterKind::SKILL_STARTER_KIND_WORKFLOW;
    }
    throw ::std::invalid_argument("unknown Domain enum value");
}

::tl::expected<::rosa::behavior::SkillStarterKind, TransportFailure> decodeSkillStarterKind(
    ::rosa::behavior::grpc::SkillStarterKind wire) {
    return decodeEnumChecked(wire, ::rosa::behavior::grpc::SkillStarterKind_IsValid,
                             [](const ::rosa::behavior::grpc::SkillStarterKind value) {
                                 switch (value) {
                                 case ::rosa::behavior::grpc::SkillStarterKind::SKILL_STARTER_KIND_PARENT_SKILL:
                                     return ::rosa::behavior::SkillStarterKind::kParentSkill;
                                 case ::rosa::behavior::grpc::SkillStarterKind::SKILL_STARTER_KIND_SYSTEM:
                                     return ::rosa::behavior::SkillStarterKind::kSystem;
                                 case ::rosa::behavior::grpc::SkillStarterKind::SKILL_STARTER_KIND_WORKFLOW:
                                     return ::rosa::behavior::SkillStarterKind::kWorkflow;
                                 default:
                                     break;
                                 }
                                 return ::rosa::behavior::SkillStarterKind::kParentSkill;
                             });
}

::rosa::behavior::grpc::SkillState encodeSkillState(::rosa::behavior::SkillState domain) {
    switch (domain) {
    case ::rosa::behavior::SkillState::kFailed:
        return ::rosa::behavior::grpc::SkillState::SKILL_STATE_FAILED;
    case ::rosa::behavior::SkillState::kPaused:
        return ::rosa::behavior::grpc::SkillState::SKILL_STATE_PAUSED;
    case ::rosa::behavior::SkillState::kPausing:
        return ::rosa::behavior::grpc::SkillState::SKILL_STATE_PAUSING;
    case ::rosa::behavior::SkillState::kPending:
        return ::rosa::behavior::grpc::SkillState::SKILL_STATE_PENDING;
    case ::rosa::behavior::SkillState::kRestoring:
        return ::rosa::behavior::grpc::SkillState::SKILL_STATE_RESTORING;
    case ::rosa::behavior::SkillState::kResuming:
        return ::rosa::behavior::grpc::SkillState::SKILL_STATE_RESUMING;
    case ::rosa::behavior::SkillState::kRunning:
        return ::rosa::behavior::grpc::SkillState::SKILL_STATE_RUNNING;
    case ::rosa::behavior::SkillState::kStopped:
        return ::rosa::behavior::grpc::SkillState::SKILL_STATE_STOPPED;
    case ::rosa::behavior::SkillState::kStopping:
        return ::rosa::behavior::grpc::SkillState::SKILL_STATE_STOPPING;
    case ::rosa::behavior::SkillState::kSucceeded:
        return ::rosa::behavior::grpc::SkillState::SKILL_STATE_SUCCEEDED;
    }
    throw ::std::invalid_argument("unknown Domain enum value");
}

::tl::expected<::rosa::behavior::SkillState, TransportFailure> decodeSkillState(
    ::rosa::behavior::grpc::SkillState wire) {
    return decodeEnumChecked(wire, ::rosa::behavior::grpc::SkillState_IsValid,
                             [](const ::rosa::behavior::grpc::SkillState value) {
                                 switch (value) {
                                 case ::rosa::behavior::grpc::SkillState::SKILL_STATE_FAILED:
                                     return ::rosa::behavior::SkillState::kFailed;
                                 case ::rosa::behavior::grpc::SkillState::SKILL_STATE_PAUSED:
                                     return ::rosa::behavior::SkillState::kPaused;
                                 case ::rosa::behavior::grpc::SkillState::SKILL_STATE_PAUSING:
                                     return ::rosa::behavior::SkillState::kPausing;
                                 case ::rosa::behavior::grpc::SkillState::SKILL_STATE_PENDING:
                                     return ::rosa::behavior::SkillState::kPending;
                                 case ::rosa::behavior::grpc::SkillState::SKILL_STATE_RESTORING:
                                     return ::rosa::behavior::SkillState::kRestoring;
                                 case ::rosa::behavior::grpc::SkillState::SKILL_STATE_RESUMING:
                                     return ::rosa::behavior::SkillState::kResuming;
                                 case ::rosa::behavior::grpc::SkillState::SKILL_STATE_RUNNING:
                                     return ::rosa::behavior::SkillState::kRunning;
                                 case ::rosa::behavior::grpc::SkillState::SKILL_STATE_STOPPED:
                                     return ::rosa::behavior::SkillState::kStopped;
                                 case ::rosa::behavior::grpc::SkillState::SKILL_STATE_STOPPING:
                                     return ::rosa::behavior::SkillState::kStopping;
                                 case ::rosa::behavior::grpc::SkillState::SKILL_STATE_SUCCEEDED:
                                     return ::rosa::behavior::SkillState::kSucceeded;
                                 default:
                                     break;
                                 }
                                 return ::rosa::behavior::SkillState::kFailed;
                             });
}

::rosa::behavior::grpc::SkillSystemFailureReason encodeSkillSystemFailureReason(
    ::rosa::behavior::SkillSystemFailureReason domain) {
    switch (domain) {
    case ::rosa::behavior::SkillSystemFailureReason::kPauseTimeout:
        return ::rosa::behavior::grpc::SkillSystemFailureReason::SKILL_SYSTEM_FAILURE_REASON_PAUSE_TIMEOUT;
    case ::rosa::behavior::SkillSystemFailureReason::kProtocolViolation:
        return ::rosa::behavior::grpc::SkillSystemFailureReason::SKILL_SYSTEM_FAILURE_REASON_PROTOCOL_VIOLATION;
    case ::rosa::behavior::SkillSystemFailureReason::kSkillHostUnavailable:
        return ::rosa::behavior::grpc::SkillSystemFailureReason::SKILL_SYSTEM_FAILURE_REASON_SKILL_HOST_UNAVAILABLE;
    case ::rosa::behavior::SkillSystemFailureReason::kSkillPackageUnavailable:
        return ::rosa::behavior::grpc::SkillSystemFailureReason::SKILL_SYSTEM_FAILURE_REASON_SKILL_PACKAGE_UNAVAILABLE;
    case ::rosa::behavior::SkillSystemFailureReason::kStopTimeout:
        return ::rosa::behavior::grpc::SkillSystemFailureReason::SKILL_SYSTEM_FAILURE_REASON_STOP_TIMEOUT;
    }
    throw ::std::invalid_argument("unknown Domain enum value");
}

::tl::expected<::rosa::behavior::SkillSystemFailureReason, TransportFailure> decodeSkillSystemFailureReason(
    ::rosa::behavior::grpc::SkillSystemFailureReason wire) {
    return decodeEnumChecked(
        wire, ::rosa::behavior::grpc::SkillSystemFailureReason_IsValid,
        [](const ::rosa::behavior::grpc::SkillSystemFailureReason value) {
            switch (value) {
            case ::rosa::behavior::grpc::SkillSystemFailureReason::SKILL_SYSTEM_FAILURE_REASON_PAUSE_TIMEOUT:
                return ::rosa::behavior::SkillSystemFailureReason::kPauseTimeout;
            case ::rosa::behavior::grpc::SkillSystemFailureReason::SKILL_SYSTEM_FAILURE_REASON_PROTOCOL_VIOLATION:
                return ::rosa::behavior::SkillSystemFailureReason::kProtocolViolation;
            case ::rosa::behavior::grpc::SkillSystemFailureReason::SKILL_SYSTEM_FAILURE_REASON_SKILL_HOST_UNAVAILABLE:
                return ::rosa::behavior::SkillSystemFailureReason::kSkillHostUnavailable;
            case ::rosa::behavior::grpc::SkillSystemFailureReason::
                SKILL_SYSTEM_FAILURE_REASON_SKILL_PACKAGE_UNAVAILABLE:
                return ::rosa::behavior::SkillSystemFailureReason::kSkillPackageUnavailable;
            case ::rosa::behavior::grpc::SkillSystemFailureReason::SKILL_SYSTEM_FAILURE_REASON_STOP_TIMEOUT:
                return ::rosa::behavior::SkillSystemFailureReason::kStopTimeout;
            default:
                break;
            }
            return ::rosa::behavior::SkillSystemFailureReason::kPauseTimeout;
        });
}

::rosa::behavior::grpc::StartChildSkillError encodeStartChildSkillError(::rosa::behavior::StartChildSkillError domain) {
    switch (domain) {
    case ::rosa::behavior::StartChildSkillError::kInstructionValidationFailed:
        return ::rosa::behavior::grpc::StartChildSkillError::START_CHILD_SKILL_ERROR_INSTRUCTION_VALIDATION_FAILED;
    case ::rosa::behavior::StartChildSkillError::kInvalidParentSkillExecutionState:
        return ::rosa::behavior::grpc::StartChildSkillError::
            START_CHILD_SKILL_ERROR_INVALID_PARENT_SKILL_EXECUTION_STATE;
    case ::rosa::behavior::StartChildSkillError::kSkillCallCycleDetected:
        return ::rosa::behavior::grpc::StartChildSkillError::START_CHILD_SKILL_ERROR_SKILL_CALL_CYCLE_DETECTED;
    case ::rosa::behavior::StartChildSkillError::kSkillConcurrencyConflict:
        return ::rosa::behavior::grpc::StartChildSkillError::START_CHILD_SKILL_ERROR_SKILL_CONCURRENCY_CONFLICT;
    case ::rosa::behavior::StartChildSkillError::kSkillExecutionAlreadyTerminated:
        return ::rosa::behavior::grpc::StartChildSkillError::START_CHILD_SKILL_ERROR_SKILL_EXECUTION_ALREADY_TERMINATED;
    case ::rosa::behavior::StartChildSkillError::kSkillNotAvailable:
        return ::rosa::behavior::grpc::StartChildSkillError::START_CHILD_SKILL_ERROR_SKILL_NOT_AVAILABLE;
    }
    throw ::std::invalid_argument("unknown Domain enum value");
}

::tl::expected<::rosa::behavior::StartChildSkillError, TransportFailure> decodeStartChildSkillError(
    ::rosa::behavior::grpc::StartChildSkillError wire) {
    return decodeEnumChecked(
        wire, ::rosa::behavior::grpc::StartChildSkillError_IsValid,
        [](const ::rosa::behavior::grpc::StartChildSkillError value) {
            switch (value) {
            case ::rosa::behavior::grpc::StartChildSkillError::START_CHILD_SKILL_ERROR_INSTRUCTION_VALIDATION_FAILED:
                return ::rosa::behavior::StartChildSkillError::kInstructionValidationFailed;
            case ::rosa::behavior::grpc::StartChildSkillError::
                START_CHILD_SKILL_ERROR_INVALID_PARENT_SKILL_EXECUTION_STATE:
                return ::rosa::behavior::StartChildSkillError::kInvalidParentSkillExecutionState;
            case ::rosa::behavior::grpc::StartChildSkillError::START_CHILD_SKILL_ERROR_SKILL_CALL_CYCLE_DETECTED:
                return ::rosa::behavior::StartChildSkillError::kSkillCallCycleDetected;
            case ::rosa::behavior::grpc::StartChildSkillError::START_CHILD_SKILL_ERROR_SKILL_CONCURRENCY_CONFLICT:
                return ::rosa::behavior::StartChildSkillError::kSkillConcurrencyConflict;
            case ::rosa::behavior::grpc::StartChildSkillError::
                START_CHILD_SKILL_ERROR_SKILL_EXECUTION_ALREADY_TERMINATED:
                return ::rosa::behavior::StartChildSkillError::kSkillExecutionAlreadyTerminated;
            case ::rosa::behavior::grpc::StartChildSkillError::START_CHILD_SKILL_ERROR_SKILL_NOT_AVAILABLE:
                return ::rosa::behavior::StartChildSkillError::kSkillNotAvailable;
            default:
                break;
            }
            return ::rosa::behavior::StartChildSkillError::kInstructionValidationFailed;
        });
}

::rosa::behavior::grpc::StartSkillExecutionError encodeStartSkillExecutionError(
    ::rosa::behavior::detail::StartSkillExecutionError domain) {
    switch (domain) {
    case ::rosa::behavior::detail::StartSkillExecutionError::kSkillExecutionAlreadyExists:
        return ::rosa::behavior::grpc::StartSkillExecutionError::
            START_SKILL_EXECUTION_ERROR_SKILL_EXECUTION_ALREADY_EXISTS;
    case ::rosa::behavior::detail::StartSkillExecutionError::kSkillExecutionStartFailed:
        return ::rosa::behavior::grpc::StartSkillExecutionError::
            START_SKILL_EXECUTION_ERROR_SKILL_EXECUTION_START_FAILED;
    case ::rosa::behavior::detail::StartSkillExecutionError::kSkillNotHosted:
        return ::rosa::behavior::grpc::StartSkillExecutionError::START_SKILL_EXECUTION_ERROR_SKILL_NOT_HOSTED;
    }
    throw ::std::invalid_argument("unknown Domain enum value");
}

::tl::expected<::rosa::behavior::detail::StartSkillExecutionError, TransportFailure> decodeStartSkillExecutionError(
    ::rosa::behavior::grpc::StartSkillExecutionError wire) {
    return decodeEnumChecked(
        wire, ::rosa::behavior::grpc::StartSkillExecutionError_IsValid,
        [](const ::rosa::behavior::grpc::StartSkillExecutionError value) {
            switch (value) {
            case ::rosa::behavior::grpc::StartSkillExecutionError::
                START_SKILL_EXECUTION_ERROR_SKILL_EXECUTION_ALREADY_EXISTS:
                return ::rosa::behavior::detail::StartSkillExecutionError::kSkillExecutionAlreadyExists;
            case ::rosa::behavior::grpc::StartSkillExecutionError::
                START_SKILL_EXECUTION_ERROR_SKILL_EXECUTION_START_FAILED:
                return ::rosa::behavior::detail::StartSkillExecutionError::kSkillExecutionStartFailed;
            case ::rosa::behavior::grpc::StartSkillExecutionError::START_SKILL_EXECUTION_ERROR_SKILL_NOT_HOSTED:
                return ::rosa::behavior::detail::StartSkillExecutionError::kSkillNotHosted;
            default:
                break;
            }
            return ::rosa::behavior::detail::StartSkillExecutionError::kSkillExecutionAlreadyExists;
        });
}

::rosa::behavior::grpc::StartWorkflowError encodeStartWorkflowError(::rosa::behavior::StartWorkflowError domain) {
    switch (domain) {
    case ::rosa::behavior::StartWorkflowError::kInstructionValidationFailed:
        return ::rosa::behavior::grpc::StartWorkflowError::START_WORKFLOW_ERROR_INSTRUCTION_VALIDATION_FAILED;
    case ::rosa::behavior::StartWorkflowError::kSkillConcurrencyConflict:
        return ::rosa::behavior::grpc::StartWorkflowError::START_WORKFLOW_ERROR_SKILL_CONCURRENCY_CONFLICT;
    case ::rosa::behavior::StartWorkflowError::kSkillNotAvailable:
        return ::rosa::behavior::grpc::StartWorkflowError::START_WORKFLOW_ERROR_SKILL_NOT_AVAILABLE;
    case ::rosa::behavior::StartWorkflowError::kWorkflowExecutionConcurrencyConflict:
        return ::rosa::behavior::grpc::StartWorkflowError::START_WORKFLOW_ERROR_WORKFLOW_EXECUTION_CONCURRENCY_CONFLICT;
    case ::rosa::behavior::StartWorkflowError::kWorkflowNotFound:
        return ::rosa::behavior::grpc::StartWorkflowError::START_WORKFLOW_ERROR_WORKFLOW_NOT_FOUND;
    }
    throw ::std::invalid_argument("unknown Domain enum value");
}

::tl::expected<::rosa::behavior::StartWorkflowError, TransportFailure> decodeStartWorkflowError(
    ::rosa::behavior::grpc::StartWorkflowError wire) {
    return decodeEnumChecked(
        wire, ::rosa::behavior::grpc::StartWorkflowError_IsValid,
        [](const ::rosa::behavior::grpc::StartWorkflowError value) {
            switch (value) {
            case ::rosa::behavior::grpc::StartWorkflowError::START_WORKFLOW_ERROR_INSTRUCTION_VALIDATION_FAILED:
                return ::rosa::behavior::StartWorkflowError::kInstructionValidationFailed;
            case ::rosa::behavior::grpc::StartWorkflowError::START_WORKFLOW_ERROR_SKILL_CONCURRENCY_CONFLICT:
                return ::rosa::behavior::StartWorkflowError::kSkillConcurrencyConflict;
            case ::rosa::behavior::grpc::StartWorkflowError::START_WORKFLOW_ERROR_SKILL_NOT_AVAILABLE:
                return ::rosa::behavior::StartWorkflowError::kSkillNotAvailable;
            case ::rosa::behavior::grpc::StartWorkflowError::
                START_WORKFLOW_ERROR_WORKFLOW_EXECUTION_CONCURRENCY_CONFLICT:
                return ::rosa::behavior::StartWorkflowError::kWorkflowExecutionConcurrencyConflict;
            case ::rosa::behavior::grpc::StartWorkflowError::START_WORKFLOW_ERROR_WORKFLOW_NOT_FOUND:
                return ::rosa::behavior::StartWorkflowError::kWorkflowNotFound;
            default:
                break;
            }
            return ::rosa::behavior::StartWorkflowError::kInstructionValidationFailed;
        });
}

::rosa::behavior::grpc::TransportError encodeTransportError(::rosa::TransportError domain) {
    switch (domain) {
    case ::rosa::TransportError::kCancelled:
        return ::rosa::behavior::grpc::TransportError::TRANSPORT_ERROR_CANCELLED;
    case ::rosa::TransportError::kUnknown:
        return ::rosa::behavior::grpc::TransportError::TRANSPORT_ERROR_UNKNOWN;
    case ::rosa::TransportError::kInvalidArgument:
        return ::rosa::behavior::grpc::TransportError::TRANSPORT_ERROR_INVALID_ARGUMENT;
    case ::rosa::TransportError::kDeadlineExceeded:
        return ::rosa::behavior::grpc::TransportError::TRANSPORT_ERROR_DEADLINE_EXCEEDED;
    case ::rosa::TransportError::kNotFound:
        return ::rosa::behavior::grpc::TransportError::TRANSPORT_ERROR_NOT_FOUND;
    case ::rosa::TransportError::kAlreadyExists:
        return ::rosa::behavior::grpc::TransportError::TRANSPORT_ERROR_ALREADY_EXISTS;
    case ::rosa::TransportError::kPermissionDenied:
        return ::rosa::behavior::grpc::TransportError::TRANSPORT_ERROR_PERMISSION_DENIED;
    case ::rosa::TransportError::kResourceExhausted:
        return ::rosa::behavior::grpc::TransportError::TRANSPORT_ERROR_RESOURCE_EXHAUSTED;
    case ::rosa::TransportError::kFailedPrecondition:
        return ::rosa::behavior::grpc::TransportError::TRANSPORT_ERROR_FAILED_PRECONDITION;
    case ::rosa::TransportError::kAborted:
        return ::rosa::behavior::grpc::TransportError::TRANSPORT_ERROR_ABORTED;
    case ::rosa::TransportError::kOutOfRange:
        return ::rosa::behavior::grpc::TransportError::TRANSPORT_ERROR_OUT_OF_RANGE;
    case ::rosa::TransportError::kUnimplemented:
        return ::rosa::behavior::grpc::TransportError::TRANSPORT_ERROR_UNIMPLEMENTED;
    case ::rosa::TransportError::kInternal:
        return ::rosa::behavior::grpc::TransportError::TRANSPORT_ERROR_INTERNAL;
    case ::rosa::TransportError::kUnavailable:
        return ::rosa::behavior::grpc::TransportError::TRANSPORT_ERROR_UNAVAILABLE;
    case ::rosa::TransportError::kUnauthenticated:
        return ::rosa::behavior::grpc::TransportError::TRANSPORT_ERROR_UNAUTHENTICATED;
    }
    throw ::std::invalid_argument("unknown Domain enum value");
}

::tl::expected<::rosa::TransportError, TransportFailure> decodeTransportError(
    ::rosa::behavior::grpc::TransportError wire) {
    return decodeEnumChecked(wire, ::rosa::behavior::grpc::TransportError_IsValid,
                             [](const ::rosa::behavior::grpc::TransportError value) {
                                 switch (value) {
                                 case ::rosa::behavior::grpc::TransportError::TRANSPORT_ERROR_CANCELLED:
                                     return ::rosa::TransportError::kCancelled;
                                 case ::rosa::behavior::grpc::TransportError::TRANSPORT_ERROR_UNKNOWN:
                                     return ::rosa::TransportError::kUnknown;
                                 case ::rosa::behavior::grpc::TransportError::TRANSPORT_ERROR_INVALID_ARGUMENT:
                                     return ::rosa::TransportError::kInvalidArgument;
                                 case ::rosa::behavior::grpc::TransportError::TRANSPORT_ERROR_DEADLINE_EXCEEDED:
                                     return ::rosa::TransportError::kDeadlineExceeded;
                                 case ::rosa::behavior::grpc::TransportError::TRANSPORT_ERROR_NOT_FOUND:
                                     return ::rosa::TransportError::kNotFound;
                                 case ::rosa::behavior::grpc::TransportError::TRANSPORT_ERROR_ALREADY_EXISTS:
                                     return ::rosa::TransportError::kAlreadyExists;
                                 case ::rosa::behavior::grpc::TransportError::TRANSPORT_ERROR_PERMISSION_DENIED:
                                     return ::rosa::TransportError::kPermissionDenied;
                                 case ::rosa::behavior::grpc::TransportError::TRANSPORT_ERROR_RESOURCE_EXHAUSTED:
                                     return ::rosa::TransportError::kResourceExhausted;
                                 case ::rosa::behavior::grpc::TransportError::TRANSPORT_ERROR_FAILED_PRECONDITION:
                                     return ::rosa::TransportError::kFailedPrecondition;
                                 case ::rosa::behavior::grpc::TransportError::TRANSPORT_ERROR_ABORTED:
                                     return ::rosa::TransportError::kAborted;
                                 case ::rosa::behavior::grpc::TransportError::TRANSPORT_ERROR_OUT_OF_RANGE:
                                     return ::rosa::TransportError::kOutOfRange;
                                 case ::rosa::behavior::grpc::TransportError::TRANSPORT_ERROR_UNIMPLEMENTED:
                                     return ::rosa::TransportError::kUnimplemented;
                                 case ::rosa::behavior::grpc::TransportError::TRANSPORT_ERROR_INTERNAL:
                                     return ::rosa::TransportError::kInternal;
                                 case ::rosa::behavior::grpc::TransportError::TRANSPORT_ERROR_UNAVAILABLE:
                                     return ::rosa::TransportError::kUnavailable;
                                 case ::rosa::behavior::grpc::TransportError::TRANSPORT_ERROR_UNAUTHENTICATED:
                                     return ::rosa::TransportError::kUnauthenticated;
                                 default:
                                     break;
                                 }
                                 return ::rosa::TransportError::kCancelled;
                             });
}

::rosa::behavior::grpc::UnregisterSkillsError encodeUnregisterSkillsError(
    ::rosa::behavior::detail::UnregisterSkillsError domain) {
    switch (domain) {
    case ::rosa::behavior::detail::UnregisterSkillsError::kInvalidControlPlaneEpoch:
        return ::rosa::behavior::grpc::UnregisterSkillsError::UNREGISTER_SKILLS_ERROR_INVALID_CONTROL_PLANE_EPOCH;
    case ::rosa::behavior::detail::UnregisterSkillsError::kSkillHostSessionNotFound:
        return ::rosa::behavior::grpc::UnregisterSkillsError::UNREGISTER_SKILLS_ERROR_SKILL_HOST_SESSION_NOT_FOUND;
    }
    throw ::std::invalid_argument("unknown Domain enum value");
}

::tl::expected<::rosa::behavior::detail::UnregisterSkillsError, TransportFailure> decodeUnregisterSkillsError(
    ::rosa::behavior::grpc::UnregisterSkillsError wire) {
    return decodeEnumChecked(
        wire, ::rosa::behavior::grpc::UnregisterSkillsError_IsValid,
        [](const ::rosa::behavior::grpc::UnregisterSkillsError value) {
            switch (value) {
            case ::rosa::behavior::grpc::UnregisterSkillsError::UNREGISTER_SKILLS_ERROR_INVALID_CONTROL_PLANE_EPOCH:
                return ::rosa::behavior::detail::UnregisterSkillsError::kInvalidControlPlaneEpoch;
            case ::rosa::behavior::grpc::UnregisterSkillsError::UNREGISTER_SKILLS_ERROR_SKILL_HOST_SESSION_NOT_FOUND:
                return ::rosa::behavior::detail::UnregisterSkillsError::kSkillHostSessionNotFound;
            default:
                break;
            }
            return ::rosa::behavior::detail::UnregisterSkillsError::kInvalidControlPlaneEpoch;
        });
}

::rosa::behavior::grpc::UpdateWorkflowError encodeUpdateWorkflowError(::rosa::behavior::UpdateWorkflowError domain) {
    switch (domain) {
    case ::rosa::behavior::UpdateWorkflowError::kInstructionValidationFailed:
        return ::rosa::behavior::grpc::UpdateWorkflowError::UPDATE_WORKFLOW_ERROR_INSTRUCTION_VALIDATION_FAILED;
    case ::rosa::behavior::UpdateWorkflowError::kSkillNotAvailable:
        return ::rosa::behavior::grpc::UpdateWorkflowError::UPDATE_WORKFLOW_ERROR_SKILL_NOT_AVAILABLE;
    case ::rosa::behavior::UpdateWorkflowError::kWorkflowNotFound:
        return ::rosa::behavior::grpc::UpdateWorkflowError::UPDATE_WORKFLOW_ERROR_WORKFLOW_NOT_FOUND;
    case ::rosa::behavior::UpdateWorkflowError::kWorkflowValidationFailed:
        return ::rosa::behavior::grpc::UpdateWorkflowError::UPDATE_WORKFLOW_ERROR_WORKFLOW_VALIDATION_FAILED;
    }
    throw ::std::invalid_argument("unknown Domain enum value");
}

::tl::expected<::rosa::behavior::UpdateWorkflowError, TransportFailure> decodeUpdateWorkflowError(
    ::rosa::behavior::grpc::UpdateWorkflowError wire) {
    return decodeEnumChecked(
        wire, ::rosa::behavior::grpc::UpdateWorkflowError_IsValid,
        [](const ::rosa::behavior::grpc::UpdateWorkflowError value) {
            switch (value) {
            case ::rosa::behavior::grpc::UpdateWorkflowError::UPDATE_WORKFLOW_ERROR_INSTRUCTION_VALIDATION_FAILED:
                return ::rosa::behavior::UpdateWorkflowError::kInstructionValidationFailed;
            case ::rosa::behavior::grpc::UpdateWorkflowError::UPDATE_WORKFLOW_ERROR_SKILL_NOT_AVAILABLE:
                return ::rosa::behavior::UpdateWorkflowError::kSkillNotAvailable;
            case ::rosa::behavior::grpc::UpdateWorkflowError::UPDATE_WORKFLOW_ERROR_WORKFLOW_NOT_FOUND:
                return ::rosa::behavior::UpdateWorkflowError::kWorkflowNotFound;
            case ::rosa::behavior::grpc::UpdateWorkflowError::UPDATE_WORKFLOW_ERROR_WORKFLOW_VALIDATION_FAILED:
                return ::rosa::behavior::UpdateWorkflowError::kWorkflowValidationFailed;
            default:
                break;
            }
            return ::rosa::behavior::UpdateWorkflowError::kInstructionValidationFailed;
        });
}

::rosa::behavior::grpc::WorkflowChangeKind encodeWorkflowChangeKind(::rosa::behavior::WorkflowChangeKind domain) {
    switch (domain) {
    case ::rosa::behavior::WorkflowChangeKind::kCreated:
        return ::rosa::behavior::grpc::WorkflowChangeKind::WORKFLOW_CHANGE_KIND_CREATED;
    case ::rosa::behavior::WorkflowChangeKind::kDeleted:
        return ::rosa::behavior::grpc::WorkflowChangeKind::WORKFLOW_CHANGE_KIND_DELETED;
    case ::rosa::behavior::WorkflowChangeKind::kUpdated:
        return ::rosa::behavior::grpc::WorkflowChangeKind::WORKFLOW_CHANGE_KIND_UPDATED;
    }
    throw ::std::invalid_argument("unknown Domain enum value");
}

::tl::expected<::rosa::behavior::WorkflowChangeKind, TransportFailure> decodeWorkflowChangeKind(
    ::rosa::behavior::grpc::WorkflowChangeKind wire) {
    return decodeEnumChecked(wire, ::rosa::behavior::grpc::WorkflowChangeKind_IsValid,
                             [](const ::rosa::behavior::grpc::WorkflowChangeKind value) {
                                 switch (value) {
                                 case ::rosa::behavior::grpc::WorkflowChangeKind::WORKFLOW_CHANGE_KIND_CREATED:
                                     return ::rosa::behavior::WorkflowChangeKind::kCreated;
                                 case ::rosa::behavior::grpc::WorkflowChangeKind::WORKFLOW_CHANGE_KIND_DELETED:
                                     return ::rosa::behavior::WorkflowChangeKind::kDeleted;
                                 case ::rosa::behavior::grpc::WorkflowChangeKind::WORKFLOW_CHANGE_KIND_UPDATED:
                                     return ::rosa::behavior::WorkflowChangeKind::kUpdated;
                                 default:
                                     break;
                                 }
                                 return ::rosa::behavior::WorkflowChangeKind::kCreated;
                             });
}

::rosa::behavior::grpc::WorkflowMode encodeWorkflowMode(::rosa::behavior::WorkflowMode domain) {
    switch (domain) {
    case ::rosa::behavior::WorkflowMode::kOrchestrated:
        return ::rosa::behavior::grpc::WorkflowMode::WORKFLOW_MODE_ORCHESTRATED;
    case ::rosa::behavior::WorkflowMode::kSingleSkill:
        return ::rosa::behavior::grpc::WorkflowMode::WORKFLOW_MODE_SINGLE_SKILL;
    }
    throw ::std::invalid_argument("unknown Domain enum value");
}

::tl::expected<::rosa::behavior::WorkflowMode, TransportFailure> decodeWorkflowMode(
    ::rosa::behavior::grpc::WorkflowMode wire) {
    return decodeEnumChecked(wire, ::rosa::behavior::grpc::WorkflowMode_IsValid,
                             [](const ::rosa::behavior::grpc::WorkflowMode value) {
                                 switch (value) {
                                 case ::rosa::behavior::grpc::WorkflowMode::WORKFLOW_MODE_ORCHESTRATED:
                                     return ::rosa::behavior::WorkflowMode::kOrchestrated;
                                 case ::rosa::behavior::grpc::WorkflowMode::WORKFLOW_MODE_SINGLE_SKILL:
                                     return ::rosa::behavior::WorkflowMode::kSingleSkill;
                                 default:
                                     break;
                                 }
                                 return ::rosa::behavior::WorkflowMode::kOrchestrated;
                             });
}

::rosa::behavior::grpc::WorkflowObservationError encodeWorkflowObservationError(
    ::rosa::behavior::WorkflowObservationError domain) {
    switch (domain) {
    case ::rosa::behavior::WorkflowObservationError::kWorkflowNotFound:
        return ::rosa::behavior::grpc::WorkflowObservationError::WORKFLOW_OBSERVATION_ERROR_WORKFLOW_NOT_FOUND;
    }
    throw ::std::invalid_argument("unknown Domain enum value");
}

::tl::expected<::rosa::behavior::WorkflowObservationError, TransportFailure> decodeWorkflowObservationError(
    ::rosa::behavior::grpc::WorkflowObservationError wire) {
    return decodeEnumChecked(
        wire, ::rosa::behavior::grpc::WorkflowObservationError_IsValid,
        [](const ::rosa::behavior::grpc::WorkflowObservationError value) {
            switch (value) {
            case ::rosa::behavior::grpc::WorkflowObservationError::WORKFLOW_OBSERVATION_ERROR_WORKFLOW_NOT_FOUND:
                return ::rosa::behavior::WorkflowObservationError::kWorkflowNotFound;
            default:
                break;
            }
            return ::rosa::behavior::WorkflowObservationError::kWorkflowNotFound;
        });
}

::rosa::behavior::grpc::WorkflowSchedulingError encodeWorkflowSchedulingError(
    ::rosa::behavior::WorkflowSchedulingError domain) {
    switch (domain) {
    case ::rosa::behavior::WorkflowSchedulingError::kInvalidWorkflowExecutionState:
        return ::rosa::behavior::grpc::WorkflowSchedulingError::
            WORKFLOW_SCHEDULING_ERROR_INVALID_WORKFLOW_EXECUTION_STATE;
    case ::rosa::behavior::WorkflowSchedulingError::kOperationNotSupported:
        return ::rosa::behavior::grpc::WorkflowSchedulingError::WORKFLOW_SCHEDULING_ERROR_OPERATION_NOT_SUPPORTED;
    case ::rosa::behavior::WorkflowSchedulingError::kResumeInterventionRequired:
        return ::rosa::behavior::grpc::WorkflowSchedulingError::WORKFLOW_SCHEDULING_ERROR_RESUME_INTERVENTION_REQUIRED;
    case ::rosa::behavior::WorkflowSchedulingError::kSkillConcurrencyConflict:
        return ::rosa::behavior::grpc::WorkflowSchedulingError::WORKFLOW_SCHEDULING_ERROR_SKILL_CONCURRENCY_CONFLICT;
    case ::rosa::behavior::WorkflowSchedulingError::kSkillNotAvailable:
        return ::rosa::behavior::grpc::WorkflowSchedulingError::WORKFLOW_SCHEDULING_ERROR_SKILL_NOT_AVAILABLE;
    case ::rosa::behavior::WorkflowSchedulingError::kWorkflowExecutionNotFound:
        return ::rosa::behavior::grpc::WorkflowSchedulingError::WORKFLOW_SCHEDULING_ERROR_WORKFLOW_EXECUTION_NOT_FOUND;
    }
    throw ::std::invalid_argument("unknown Domain enum value");
}

::tl::expected<::rosa::behavior::WorkflowSchedulingError, TransportFailure> decodeWorkflowSchedulingError(
    ::rosa::behavior::grpc::WorkflowSchedulingError wire) {
    return decodeEnumChecked(
        wire, ::rosa::behavior::grpc::WorkflowSchedulingError_IsValid,
        [](const ::rosa::behavior::grpc::WorkflowSchedulingError value) {
            switch (value) {
            case ::rosa::behavior::grpc::WorkflowSchedulingError::
                WORKFLOW_SCHEDULING_ERROR_INVALID_WORKFLOW_EXECUTION_STATE:
                return ::rosa::behavior::WorkflowSchedulingError::kInvalidWorkflowExecutionState;
            case ::rosa::behavior::grpc::WorkflowSchedulingError::WORKFLOW_SCHEDULING_ERROR_OPERATION_NOT_SUPPORTED:
                return ::rosa::behavior::WorkflowSchedulingError::kOperationNotSupported;
            case ::rosa::behavior::grpc::WorkflowSchedulingError::
                WORKFLOW_SCHEDULING_ERROR_RESUME_INTERVENTION_REQUIRED:
                return ::rosa::behavior::WorkflowSchedulingError::kResumeInterventionRequired;
            case ::rosa::behavior::grpc::WorkflowSchedulingError::WORKFLOW_SCHEDULING_ERROR_SKILL_CONCURRENCY_CONFLICT:
                return ::rosa::behavior::WorkflowSchedulingError::kSkillConcurrencyConflict;
            case ::rosa::behavior::grpc::WorkflowSchedulingError::WORKFLOW_SCHEDULING_ERROR_SKILL_NOT_AVAILABLE:
                return ::rosa::behavior::WorkflowSchedulingError::kSkillNotAvailable;
            case ::rosa::behavior::grpc::WorkflowSchedulingError::
                WORKFLOW_SCHEDULING_ERROR_WORKFLOW_EXECUTION_NOT_FOUND:
                return ::rosa::behavior::WorkflowSchedulingError::kWorkflowExecutionNotFound;
            default:
                break;
            }
            return ::rosa::behavior::WorkflowSchedulingError::kInvalidWorkflowExecutionState;
        });
}

::rosa::behavior::grpc::WorkflowState encodeWorkflowState(::rosa::behavior::WorkflowState domain) {
    switch (domain) {
    case ::rosa::behavior::WorkflowState::kFailed:
        return ::rosa::behavior::grpc::WorkflowState::WORKFLOW_STATE_FAILED;
    case ::rosa::behavior::WorkflowState::kInterrupted:
        return ::rosa::behavior::grpc::WorkflowState::WORKFLOW_STATE_INTERRUPTED;
    case ::rosa::behavior::WorkflowState::kPaused:
        return ::rosa::behavior::grpc::WorkflowState::WORKFLOW_STATE_PAUSED;
    case ::rosa::behavior::WorkflowState::kPausing:
        return ::rosa::behavior::grpc::WorkflowState::WORKFLOW_STATE_PAUSING;
    case ::rosa::behavior::WorkflowState::kPending:
        return ::rosa::behavior::grpc::WorkflowState::WORKFLOW_STATE_PENDING;
    case ::rosa::behavior::WorkflowState::kRestoring:
        return ::rosa::behavior::grpc::WorkflowState::WORKFLOW_STATE_RESTORING;
    case ::rosa::behavior::WorkflowState::kResuming:
        return ::rosa::behavior::grpc::WorkflowState::WORKFLOW_STATE_RESUMING;
    case ::rosa::behavior::WorkflowState::kRunning:
        return ::rosa::behavior::grpc::WorkflowState::WORKFLOW_STATE_RUNNING;
    case ::rosa::behavior::WorkflowState::kStopped:
        return ::rosa::behavior::grpc::WorkflowState::WORKFLOW_STATE_STOPPED;
    case ::rosa::behavior::WorkflowState::kStopping:
        return ::rosa::behavior::grpc::WorkflowState::WORKFLOW_STATE_STOPPING;
    case ::rosa::behavior::WorkflowState::kSucceeded:
        return ::rosa::behavior::grpc::WorkflowState::WORKFLOW_STATE_SUCCEEDED;
    }
    throw ::std::invalid_argument("unknown Domain enum value");
}

::tl::expected<::rosa::behavior::WorkflowState, TransportFailure> decodeWorkflowState(
    ::rosa::behavior::grpc::WorkflowState wire) {
    return decodeEnumChecked(wire, ::rosa::behavior::grpc::WorkflowState_IsValid,
                             [](const ::rosa::behavior::grpc::WorkflowState value) {
                                 switch (value) {
                                 case ::rosa::behavior::grpc::WorkflowState::WORKFLOW_STATE_FAILED:
                                     return ::rosa::behavior::WorkflowState::kFailed;
                                 case ::rosa::behavior::grpc::WorkflowState::WORKFLOW_STATE_INTERRUPTED:
                                     return ::rosa::behavior::WorkflowState::kInterrupted;
                                 case ::rosa::behavior::grpc::WorkflowState::WORKFLOW_STATE_PAUSED:
                                     return ::rosa::behavior::WorkflowState::kPaused;
                                 case ::rosa::behavior::grpc::WorkflowState::WORKFLOW_STATE_PAUSING:
                                     return ::rosa::behavior::WorkflowState::kPausing;
                                 case ::rosa::behavior::grpc::WorkflowState::WORKFLOW_STATE_PENDING:
                                     return ::rosa::behavior::WorkflowState::kPending;
                                 case ::rosa::behavior::grpc::WorkflowState::WORKFLOW_STATE_RESTORING:
                                     return ::rosa::behavior::WorkflowState::kRestoring;
                                 case ::rosa::behavior::grpc::WorkflowState::WORKFLOW_STATE_RESUMING:
                                     return ::rosa::behavior::WorkflowState::kResuming;
                                 case ::rosa::behavior::grpc::WorkflowState::WORKFLOW_STATE_RUNNING:
                                     return ::rosa::behavior::WorkflowState::kRunning;
                                 case ::rosa::behavior::grpc::WorkflowState::WORKFLOW_STATE_STOPPED:
                                     return ::rosa::behavior::WorkflowState::kStopped;
                                 case ::rosa::behavior::grpc::WorkflowState::WORKFLOW_STATE_STOPPING:
                                     return ::rosa::behavior::WorkflowState::kStopping;
                                 case ::rosa::behavior::grpc::WorkflowState::WORKFLOW_STATE_SUCCEEDED:
                                     return ::rosa::behavior::WorkflowState::kSucceeded;
                                 default:
                                     break;
                                 }
                                 return ::rosa::behavior::WorkflowState::kFailed;
                             });
}

} // namespace detail
} // namespace rosa::behavior
