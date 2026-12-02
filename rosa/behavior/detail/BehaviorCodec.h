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

#include "rosa/behavior/SkillCatalog.h"
#include "rosa/behavior/SkillContext.h"
#include "rosa/behavior/SkillLifecycle.h"
#include "rosa/behavior/SkillTypes.h"
#include "rosa/behavior/WorkflowScheduler.h"
#include "rosa/behavior/WorkflowStore.h"
#include "rosa/behavior/detail/SkillExecutionGateway.h"
#include "rosa/behavior/detail/SkillHost.h"
#include "rosa/behavior/detail/SkillRegistry.h"
#include "rosa/behavior/grpc/behavior.pb.h"
namespace rosa::behavior {
namespace detail {

// The error a frame the Domain cannot represent reports.  It is a
// transport fault rather than a caller-visible reason.
using TransportFailure = ::rosa::Failure<::rosa::TransportError>;

::tl::expected<::rosa::behavior::CreateWorkflowInput, TransportFailure> decodeCreateWorkflowInput(
    const ::rosa::behavior::grpc::CreateWorkflowInput& wire);
::rosa::behavior::grpc::CreateWorkflowInput encodeCreateWorkflowInput(
    const ::rosa::behavior::CreateWorkflowInput& domain);

::tl::expected<::rosa::behavior::OrchestratedWorkflowSpec, TransportFailure> decodeOrchestratedWorkflowSpec(
    const ::rosa::behavior::grpc::OrchestratedWorkflowSpec& wire);
::rosa::behavior::grpc::OrchestratedWorkflowSpec encodeOrchestratedWorkflowSpec(
    const ::rosa::behavior::OrchestratedWorkflowSpec& domain);

::tl::expected<::rosa::behavior::QualifiedSkillMetadata, TransportFailure> decodeQualifiedSkillMetadata(
    const ::rosa::behavior::grpc::QualifiedSkillMetadata& wire);
::rosa::behavior::grpc::QualifiedSkillMetadata encodeQualifiedSkillMetadata(
    const ::rosa::behavior::QualifiedSkillMetadata& domain);

::tl::expected<::rosa::behavior::SingleSkillWorkflowSpec, TransportFailure> decodeSingleSkillWorkflowSpec(
    const ::rosa::behavior::grpc::SingleSkillWorkflowSpec& wire);
::rosa::behavior::grpc::SingleSkillWorkflowSpec encodeSingleSkillWorkflowSpec(
    const ::rosa::behavior::SingleSkillWorkflowSpec& domain);

::tl::expected<::rosa::Failure<::rosa::TransportError>, TransportFailure> decodeSkillCatalogGetSkillError(
    const ::rosa::behavior::grpc::SkillCatalogGetSkillError& wire);
::rosa::behavior::grpc::SkillCatalogGetSkillError encodeSkillCatalogGetSkillError(
    const ::rosa::Failure<::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct SkillCatalogGetSkillRequestArguments {
    ::rosa::behavior::SkillRef skillRef;
};

::rosa::behavior::grpc::SkillCatalogGetSkillRequest encodeSkillCatalogGetSkillRequest(
    const SkillCatalogGetSkillRequestArguments& domain);
::tl::expected<SkillCatalogGetSkillRequestArguments, TransportFailure> decodeSkillCatalogGetSkillRequest(
    const ::rosa::behavior::grpc::SkillCatalogGetSkillRequest& wire);

::tl::expected<
    ::tl::expected<::tl::optional<::rosa::behavior::QualifiedSkillMetadata>, ::rosa::Failure<::rosa::TransportError>>,
    TransportFailure>
decodeSkillCatalogGetSkillResponse(const ::rosa::behavior::grpc::SkillCatalogGetSkillResponse& wire);
::rosa::behavior::grpc::SkillCatalogGetSkillResponse encodeSkillCatalogGetSkillResponse(
    const ::tl::expected<::tl::optional<::rosa::behavior::QualifiedSkillMetadata>,
                         ::rosa::Failure<::rosa::TransportError>>& domain);

::tl::expected<::rosa::Failure<::rosa::TransportError>, TransportFailure> decodeSkillCatalogListSkillVersionsError(
    const ::rosa::behavior::grpc::SkillCatalogListSkillVersionsError& wire);
::rosa::behavior::grpc::SkillCatalogListSkillVersionsError encodeSkillCatalogListSkillVersionsError(
    const ::rosa::Failure<::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct SkillCatalogListSkillVersionsRequestArguments {
    ::rosa::behavior::SkillKey skillKey;
};

::rosa::behavior::grpc::SkillCatalogListSkillVersionsRequest encodeSkillCatalogListSkillVersionsRequest(
    const SkillCatalogListSkillVersionsRequestArguments& domain);
::tl::expected<SkillCatalogListSkillVersionsRequestArguments, TransportFailure>
decodeSkillCatalogListSkillVersionsRequest(const ::rosa::behavior::grpc::SkillCatalogListSkillVersionsRequest& wire);

::tl::expected<
    ::tl::expected<::std::vector<::rosa::behavior::QualifiedSkillMetadata>, ::rosa::Failure<::rosa::TransportError>>,
    TransportFailure>
decodeSkillCatalogListSkillVersionsResponse(const ::rosa::behavior::grpc::SkillCatalogListSkillVersionsResponse& wire);
::rosa::behavior::grpc::SkillCatalogListSkillVersionsResponse encodeSkillCatalogListSkillVersionsResponse(
    const ::tl::expected<::std::vector<::rosa::behavior::QualifiedSkillMetadata>,
                         ::rosa::Failure<::rosa::TransportError>>& domain);

::tl::expected<::rosa::Failure<::rosa::TransportError>, TransportFailure> decodeSkillCatalogListSkillsError(
    const ::rosa::behavior::grpc::SkillCatalogListSkillsError& wire);
::rosa::behavior::grpc::SkillCatalogListSkillsError encodeSkillCatalogListSkillsError(
    const ::rosa::Failure<::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct SkillCatalogListSkillsRequestArguments {
    ::tl::optional<::std::unordered_set<::std::string>> tags;
};

::rosa::behavior::grpc::SkillCatalogListSkillsRequest encodeSkillCatalogListSkillsRequest(
    const SkillCatalogListSkillsRequestArguments& domain);
::tl::expected<SkillCatalogListSkillsRequestArguments, TransportFailure> decodeSkillCatalogListSkillsRequest(
    const ::rosa::behavior::grpc::SkillCatalogListSkillsRequest& wire);

::tl::expected<
    ::tl::expected<::std::vector<::rosa::behavior::QualifiedSkillMetadata>, ::rosa::Failure<::rosa::TransportError>>,
    TransportFailure>
decodeSkillCatalogListSkillsResponse(const ::rosa::behavior::grpc::SkillCatalogListSkillsResponse& wire);
::rosa::behavior::grpc::SkillCatalogListSkillsResponse encodeSkillCatalogListSkillsResponse(
    const ::tl::expected<::std::vector<::rosa::behavior::QualifiedSkillMetadata>,
                         ::rosa::Failure<::rosa::TransportError>>& domain);

::tl::expected<::rosa::behavior::SkillExecution, TransportFailure> decodeSkillExecution(
    const ::rosa::behavior::grpc::SkillExecution& wire);
::rosa::behavior::grpc::SkillExecution encodeSkillExecution(const ::rosa::behavior::SkillExecution& domain);

::tl::expected<::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError, ::rosa::behavior::SkillReportingError,
                               ::rosa::TransportError>,
               TransportFailure>
decodeSkillExecutionGatewayClearResumeInterventionError(
    const ::rosa::behavior::grpc::SkillExecutionGatewayClearResumeInterventionError& wire);
::rosa::behavior::grpc::SkillExecutionGatewayClearResumeInterventionError
encodeSkillExecutionGatewayClearResumeInterventionError(
    const ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError, ::rosa::behavior::SkillReportingError,
                          ::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct SkillExecutionGatewayClearResumeInterventionRequestArguments {
    ::rosa::behavior::SkillHostSessionId sessionId;
    ::rosa::behavior::SkillExecutionId executionId;
};

::rosa::behavior::grpc::SkillExecutionGatewayClearResumeInterventionRequest
encodeSkillExecutionGatewayClearResumeInterventionRequest(
    const SkillExecutionGatewayClearResumeInterventionRequestArguments& domain);
::tl::expected<SkillExecutionGatewayClearResumeInterventionRequestArguments, TransportFailure>
decodeSkillExecutionGatewayClearResumeInterventionRequest(
    const ::rosa::behavior::grpc::SkillExecutionGatewayClearResumeInterventionRequest& wire);

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                    ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>,
               TransportFailure>
decodeSkillExecutionGatewayClearResumeInterventionResponse(
    const ::rosa::behavior::grpc::SkillExecutionGatewayClearResumeInterventionResponse& wire);
::rosa::behavior::grpc::SkillExecutionGatewayClearResumeInterventionResponse
encodeSkillExecutionGatewayClearResumeInterventionResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                               ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>& domain);

::tl::expected<::rosa::Issue<::rosa::behavior::ChildSkillObservationError,
                             ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>,
               TransportFailure>
decodeSkillExecutionGatewayObserveChildStatusIssue(
    const ::rosa::behavior::grpc::SkillExecutionGatewayObserveChildStatusIssue& wire);
::rosa::behavior::grpc::SkillExecutionGatewayObserveChildStatusIssue encodeSkillExecutionGatewayObserveChildStatusIssue(
    const ::rosa::Issue<::rosa::behavior::ChildSkillObservationError, ::rosa::behavior::detail::SkillHostSessionError,
                        ::rosa::TransportError>& domain);

::tl::expected<
    ::rosa::StateSnapshot<::rosa::behavior::SkillStatus,
                          ::rosa::Issue<::rosa::behavior::ChildSkillObservationError,
                                        ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>,
    TransportFailure>
decodeSkillExecutionGatewayObserveChildStatusNotification(
    const ::rosa::behavior::grpc::SkillExecutionGatewayObserveChildStatusNotification& wire);
::rosa::behavior::grpc::SkillExecutionGatewayObserveChildStatusNotification
encodeSkillExecutionGatewayObserveChildStatusNotificationCurrent(const ::rosa::behavior::SkillStatus& domain);
::rosa::behavior::grpc::SkillExecutionGatewayObserveChildStatusNotification
encodeSkillExecutionGatewayObserveChildStatusNotificationStale(
    const ::rosa::behavior::SkillStatus& last,
    const ::rosa::Issue<::rosa::behavior::ChildSkillObservationError, ::rosa::behavior::detail::SkillHostSessionError,
                        ::rosa::TransportError>& issue);
::rosa::behavior::grpc::SkillExecutionGatewayObserveChildStatusNotification
encodeSkillExecutionGatewayObserveChildStatusNotificationUnavailable(
    const ::rosa::Issue<::rosa::behavior::ChildSkillObservationError, ::rosa::behavior::detail::SkillHostSessionError,
                        ::rosa::TransportError>& issue);

/// The Domain parameters of one RPC request.
struct SkillExecutionGatewayObserveChildStatusRequestArguments {
    ::rosa::behavior::SkillHostSessionId sessionId;
    ::rosa::behavior::SkillExecutionId parentExecutionId;
    ::rosa::behavior::SkillExecutionId childExecutionId;
};

::rosa::behavior::grpc::SkillExecutionGatewayObserveChildStatusRequest
encodeSkillExecutionGatewayObserveChildStatusRequest(
    const SkillExecutionGatewayObserveChildStatusRequestArguments& domain);
::tl::expected<SkillExecutionGatewayObserveChildStatusRequestArguments, TransportFailure>
decodeSkillExecutionGatewayObserveChildStatusRequest(
    const ::rosa::behavior::grpc::SkillExecutionGatewayObserveChildStatusRequest& wire);

::tl::expected<::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError,
                               ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>,
               TransportFailure>
decodeSkillExecutionGatewayPauseChildError(const ::rosa::behavior::grpc::SkillExecutionGatewayPauseChildError& wire);
::rosa::behavior::grpc::SkillExecutionGatewayPauseChildError encodeSkillExecutionGatewayPauseChildError(
    const ::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError, ::rosa::behavior::detail::SkillHostSessionError,
                          ::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct SkillExecutionGatewayPauseChildRequestArguments {
    ::rosa::behavior::SkillHostSessionId sessionId;
    ::rosa::behavior::SkillExecutionId parentExecutionId;
    ::rosa::behavior::SkillExecutionId childExecutionId;
};

::rosa::behavior::grpc::SkillExecutionGatewayPauseChildRequest encodeSkillExecutionGatewayPauseChildRequest(
    const SkillExecutionGatewayPauseChildRequestArguments& domain);
::tl::expected<SkillExecutionGatewayPauseChildRequestArguments, TransportFailure>
decodeSkillExecutionGatewayPauseChildRequest(
    const ::rosa::behavior::grpc::SkillExecutionGatewayPauseChildRequest& wire);

::tl::expected<
    ::tl::expected<void, ::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError,
                                         ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>,
    TransportFailure>
decodeSkillExecutionGatewayPauseChildResponse(
    const ::rosa::behavior::grpc::SkillExecutionGatewayPauseChildResponse& wire);
::rosa::behavior::grpc::SkillExecutionGatewayPauseChildResponse encodeSkillExecutionGatewayPauseChildResponse(
    const ::tl::expected<
        void, ::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError,
                              ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>& domain);

::tl::expected<::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError, ::rosa::behavior::SkillReportingError,
                               ::rosa::TransportError>,
               TransportFailure>
decodeSkillExecutionGatewayReportCheckpointError(
    const ::rosa::behavior::grpc::SkillExecutionGatewayReportCheckpointError& wire);
::rosa::behavior::grpc::SkillExecutionGatewayReportCheckpointError encodeSkillExecutionGatewayReportCheckpointError(
    const ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError, ::rosa::behavior::SkillReportingError,
                          ::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct SkillExecutionGatewayReportCheckpointRequestArguments {
    ::rosa::behavior::SkillHostSessionId sessionId;
    ::rosa::behavior::SkillExecutionId executionId;
    ::rosa::behavior::JsonDocument checkpoint;
};

::rosa::behavior::grpc::SkillExecutionGatewayReportCheckpointRequest encodeSkillExecutionGatewayReportCheckpointRequest(
    const SkillExecutionGatewayReportCheckpointRequestArguments& domain);
::tl::expected<SkillExecutionGatewayReportCheckpointRequestArguments, TransportFailure>
decodeSkillExecutionGatewayReportCheckpointRequest(
    const ::rosa::behavior::grpc::SkillExecutionGatewayReportCheckpointRequest& wire);

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                    ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>,
               TransportFailure>
decodeSkillExecutionGatewayReportCheckpointResponse(
    const ::rosa::behavior::grpc::SkillExecutionGatewayReportCheckpointResponse& wire);
::rosa::behavior::grpc::SkillExecutionGatewayReportCheckpointResponse
encodeSkillExecutionGatewayReportCheckpointResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                               ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>& domain);

::tl::expected<::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError, ::rosa::behavior::SkillReportingError,
                               ::rosa::TransportError>,
               TransportFailure>
decodeSkillExecutionGatewayReportFailedError(
    const ::rosa::behavior::grpc::SkillExecutionGatewayReportFailedError& wire);
::rosa::behavior::grpc::SkillExecutionGatewayReportFailedError encodeSkillExecutionGatewayReportFailedError(
    const ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError, ::rosa::behavior::SkillReportingError,
                          ::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct SkillExecutionGatewayReportFailedRequestArguments {
    ::rosa::behavior::SkillHostSessionId sessionId;
    ::rosa::behavior::SkillExecutionId executionId;
    ::rosa::behavior::JsonDocument failure;
};

::rosa::behavior::grpc::SkillExecutionGatewayReportFailedRequest encodeSkillExecutionGatewayReportFailedRequest(
    const SkillExecutionGatewayReportFailedRequestArguments& domain);
::tl::expected<SkillExecutionGatewayReportFailedRequestArguments, TransportFailure>
decodeSkillExecutionGatewayReportFailedRequest(
    const ::rosa::behavior::grpc::SkillExecutionGatewayReportFailedRequest& wire);

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                    ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>,
               TransportFailure>
decodeSkillExecutionGatewayReportFailedResponse(
    const ::rosa::behavior::grpc::SkillExecutionGatewayReportFailedResponse& wire);
::rosa::behavior::grpc::SkillExecutionGatewayReportFailedResponse encodeSkillExecutionGatewayReportFailedResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                               ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>& domain);

::tl::expected<::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError, ::rosa::behavior::SkillReportingError,
                               ::rosa::TransportError>,
               TransportFailure>
decodeSkillExecutionGatewayReportPausedError(
    const ::rosa::behavior::grpc::SkillExecutionGatewayReportPausedError& wire);
::rosa::behavior::grpc::SkillExecutionGatewayReportPausedError encodeSkillExecutionGatewayReportPausedError(
    const ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError, ::rosa::behavior::SkillReportingError,
                          ::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct SkillExecutionGatewayReportPausedRequestArguments {
    ::rosa::behavior::SkillHostSessionId sessionId;
    ::rosa::behavior::SkillExecutionId executionId;
};

::rosa::behavior::grpc::SkillExecutionGatewayReportPausedRequest encodeSkillExecutionGatewayReportPausedRequest(
    const SkillExecutionGatewayReportPausedRequestArguments& domain);
::tl::expected<SkillExecutionGatewayReportPausedRequestArguments, TransportFailure>
decodeSkillExecutionGatewayReportPausedRequest(
    const ::rosa::behavior::grpc::SkillExecutionGatewayReportPausedRequest& wire);

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                    ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>,
               TransportFailure>
decodeSkillExecutionGatewayReportPausedResponse(
    const ::rosa::behavior::grpc::SkillExecutionGatewayReportPausedResponse& wire);
::rosa::behavior::grpc::SkillExecutionGatewayReportPausedResponse encodeSkillExecutionGatewayReportPausedResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                               ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>& domain);

::tl::expected<::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError, ::rosa::behavior::SkillReportingError,
                               ::rosa::TransportError>,
               TransportFailure>
decodeSkillExecutionGatewayReportProgressError(
    const ::rosa::behavior::grpc::SkillExecutionGatewayReportProgressError& wire);
::rosa::behavior::grpc::SkillExecutionGatewayReportProgressError encodeSkillExecutionGatewayReportProgressError(
    const ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError, ::rosa::behavior::SkillReportingError,
                          ::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct SkillExecutionGatewayReportProgressRequestArguments {
    ::rosa::behavior::SkillHostSessionId sessionId;
    ::rosa::behavior::SkillExecutionId executionId;
    ::rosa::behavior::JsonDocument progress;
};

::rosa::behavior::grpc::SkillExecutionGatewayReportProgressRequest encodeSkillExecutionGatewayReportProgressRequest(
    const SkillExecutionGatewayReportProgressRequestArguments& domain);
::tl::expected<SkillExecutionGatewayReportProgressRequestArguments, TransportFailure>
decodeSkillExecutionGatewayReportProgressRequest(
    const ::rosa::behavior::grpc::SkillExecutionGatewayReportProgressRequest& wire);

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                    ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>,
               TransportFailure>
decodeSkillExecutionGatewayReportProgressResponse(
    const ::rosa::behavior::grpc::SkillExecutionGatewayReportProgressResponse& wire);
::rosa::behavior::grpc::SkillExecutionGatewayReportProgressResponse encodeSkillExecutionGatewayReportProgressResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                               ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>& domain);

::tl::expected<::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError, ::rosa::behavior::SkillReportingError,
                               ::rosa::TransportError>,
               TransportFailure>
decodeSkillExecutionGatewayReportResumeInterventionError(
    const ::rosa::behavior::grpc::SkillExecutionGatewayReportResumeInterventionError& wire);
::rosa::behavior::grpc::SkillExecutionGatewayReportResumeInterventionError
encodeSkillExecutionGatewayReportResumeInterventionError(
    const ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError, ::rosa::behavior::SkillReportingError,
                          ::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct SkillExecutionGatewayReportResumeInterventionRequestArguments {
    ::rosa::behavior::SkillHostSessionId sessionId;
    ::rosa::behavior::SkillExecutionId executionId;
};

::rosa::behavior::grpc::SkillExecutionGatewayReportResumeInterventionRequest
encodeSkillExecutionGatewayReportResumeInterventionRequest(
    const SkillExecutionGatewayReportResumeInterventionRequestArguments& domain);
::tl::expected<SkillExecutionGatewayReportResumeInterventionRequestArguments, TransportFailure>
decodeSkillExecutionGatewayReportResumeInterventionRequest(
    const ::rosa::behavior::grpc::SkillExecutionGatewayReportResumeInterventionRequest& wire);

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                    ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>,
               TransportFailure>
decodeSkillExecutionGatewayReportResumeInterventionResponse(
    const ::rosa::behavior::grpc::SkillExecutionGatewayReportResumeInterventionResponse& wire);
::rosa::behavior::grpc::SkillExecutionGatewayReportResumeInterventionResponse
encodeSkillExecutionGatewayReportResumeInterventionResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                               ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>& domain);

::tl::expected<::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError, ::rosa::behavior::SkillReportingError,
                               ::rosa::TransportError>,
               TransportFailure>
decodeSkillExecutionGatewayReportStoppedError(
    const ::rosa::behavior::grpc::SkillExecutionGatewayReportStoppedError& wire);
::rosa::behavior::grpc::SkillExecutionGatewayReportStoppedError encodeSkillExecutionGatewayReportStoppedError(
    const ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError, ::rosa::behavior::SkillReportingError,
                          ::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct SkillExecutionGatewayReportStoppedRequestArguments {
    ::rosa::behavior::SkillHostSessionId sessionId;
    ::rosa::behavior::SkillExecutionId executionId;
};

::rosa::behavior::grpc::SkillExecutionGatewayReportStoppedRequest encodeSkillExecutionGatewayReportStoppedRequest(
    const SkillExecutionGatewayReportStoppedRequestArguments& domain);
::tl::expected<SkillExecutionGatewayReportStoppedRequestArguments, TransportFailure>
decodeSkillExecutionGatewayReportStoppedRequest(
    const ::rosa::behavior::grpc::SkillExecutionGatewayReportStoppedRequest& wire);

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                    ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>,
               TransportFailure>
decodeSkillExecutionGatewayReportStoppedResponse(
    const ::rosa::behavior::grpc::SkillExecutionGatewayReportStoppedResponse& wire);
::rosa::behavior::grpc::SkillExecutionGatewayReportStoppedResponse encodeSkillExecutionGatewayReportStoppedResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                               ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>& domain);

::tl::expected<::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError, ::rosa::behavior::SkillReportingError,
                               ::rosa::TransportError>,
               TransportFailure>
decodeSkillExecutionGatewayReportSucceededError(
    const ::rosa::behavior::grpc::SkillExecutionGatewayReportSucceededError& wire);
::rosa::behavior::grpc::SkillExecutionGatewayReportSucceededError encodeSkillExecutionGatewayReportSucceededError(
    const ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError, ::rosa::behavior::SkillReportingError,
                          ::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct SkillExecutionGatewayReportSucceededRequestArguments {
    ::rosa::behavior::SkillHostSessionId sessionId;
    ::rosa::behavior::SkillExecutionId executionId;
    ::tl::optional<::rosa::behavior::JsonDocument> result;
};

::rosa::behavior::grpc::SkillExecutionGatewayReportSucceededRequest encodeSkillExecutionGatewayReportSucceededRequest(
    const SkillExecutionGatewayReportSucceededRequestArguments& domain);
::tl::expected<SkillExecutionGatewayReportSucceededRequestArguments, TransportFailure>
decodeSkillExecutionGatewayReportSucceededRequest(
    const ::rosa::behavior::grpc::SkillExecutionGatewayReportSucceededRequest& wire);

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                    ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>,
               TransportFailure>
decodeSkillExecutionGatewayReportSucceededResponse(
    const ::rosa::behavior::grpc::SkillExecutionGatewayReportSucceededResponse& wire);
::rosa::behavior::grpc::SkillExecutionGatewayReportSucceededResponse encodeSkillExecutionGatewayReportSucceededResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                               ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>& domain);

::tl::expected<::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError,
                               ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>,
               TransportFailure>
decodeSkillExecutionGatewayResumeChildError(const ::rosa::behavior::grpc::SkillExecutionGatewayResumeChildError& wire);
::rosa::behavior::grpc::SkillExecutionGatewayResumeChildError encodeSkillExecutionGatewayResumeChildError(
    const ::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError, ::rosa::behavior::detail::SkillHostSessionError,
                          ::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct SkillExecutionGatewayResumeChildRequestArguments {
    ::rosa::behavior::SkillHostSessionId sessionId;
    ::rosa::behavior::SkillExecutionId parentExecutionId;
    ::rosa::behavior::SkillExecutionId childExecutionId;
};

::rosa::behavior::grpc::SkillExecutionGatewayResumeChildRequest encodeSkillExecutionGatewayResumeChildRequest(
    const SkillExecutionGatewayResumeChildRequestArguments& domain);
::tl::expected<SkillExecutionGatewayResumeChildRequestArguments, TransportFailure>
decodeSkillExecutionGatewayResumeChildRequest(
    const ::rosa::behavior::grpc::SkillExecutionGatewayResumeChildRequest& wire);

::tl::expected<
    ::tl::expected<void, ::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError,
                                         ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>,
    TransportFailure>
decodeSkillExecutionGatewayResumeChildResponse(
    const ::rosa::behavior::grpc::SkillExecutionGatewayResumeChildResponse& wire);
::rosa::behavior::grpc::SkillExecutionGatewayResumeChildResponse encodeSkillExecutionGatewayResumeChildResponse(
    const ::tl::expected<
        void, ::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError,
                              ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>& domain);

::tl::expected<::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError, ::rosa::behavior::StartChildSkillError,
                               ::rosa::TransportError>,
               TransportFailure>
decodeSkillExecutionGatewayStartChildError(const ::rosa::behavior::grpc::SkillExecutionGatewayStartChildError& wire);
::rosa::behavior::grpc::SkillExecutionGatewayStartChildError encodeSkillExecutionGatewayStartChildError(
    const ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError, ::rosa::behavior::StartChildSkillError,
                          ::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct SkillExecutionGatewayStartChildRequestArguments {
    ::rosa::behavior::SkillHostSessionId sessionId;
    ::rosa::behavior::SkillExecutionId parentExecutionId;
    ::rosa::behavior::SkillRef skillRef;
    ::tl::optional<::rosa::behavior::JsonDocument> instruction;
};

::rosa::behavior::grpc::SkillExecutionGatewayStartChildRequest encodeSkillExecutionGatewayStartChildRequest(
    const SkillExecutionGatewayStartChildRequestArguments& domain);
::tl::expected<SkillExecutionGatewayStartChildRequestArguments, TransportFailure>
decodeSkillExecutionGatewayStartChildRequest(
    const ::rosa::behavior::grpc::SkillExecutionGatewayStartChildRequest& wire);

::tl::expected<::tl::expected<::rosa::behavior::SkillExecution,
                              ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                              ::rosa::behavior::StartChildSkillError, ::rosa::TransportError>>,
               TransportFailure>
decodeSkillExecutionGatewayStartChildResponse(
    const ::rosa::behavior::grpc::SkillExecutionGatewayStartChildResponse& wire);
::rosa::behavior::grpc::SkillExecutionGatewayStartChildResponse encodeSkillExecutionGatewayStartChildResponse(
    const ::tl::expected<::rosa::behavior::SkillExecution,
                         ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                         ::rosa::behavior::StartChildSkillError, ::rosa::TransportError>>& domain);

::tl::expected<::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError,
                               ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>,
               TransportFailure>
decodeSkillExecutionGatewayStopChildError(const ::rosa::behavior::grpc::SkillExecutionGatewayStopChildError& wire);
::rosa::behavior::grpc::SkillExecutionGatewayStopChildError encodeSkillExecutionGatewayStopChildError(
    const ::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError, ::rosa::behavior::detail::SkillHostSessionError,
                          ::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct SkillExecutionGatewayStopChildRequestArguments {
    ::rosa::behavior::SkillHostSessionId sessionId;
    ::rosa::behavior::SkillExecutionId parentExecutionId;
    ::rosa::behavior::SkillExecutionId childExecutionId;
};

::rosa::behavior::grpc::SkillExecutionGatewayStopChildRequest encodeSkillExecutionGatewayStopChildRequest(
    const SkillExecutionGatewayStopChildRequestArguments& domain);
::tl::expected<SkillExecutionGatewayStopChildRequestArguments, TransportFailure>
decodeSkillExecutionGatewayStopChildRequest(const ::rosa::behavior::grpc::SkillExecutionGatewayStopChildRequest& wire);

::tl::expected<
    ::tl::expected<void, ::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError,
                                         ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>,
    TransportFailure>
decodeSkillExecutionGatewayStopChildResponse(
    const ::rosa::behavior::grpc::SkillExecutionGatewayStopChildResponse& wire);
::rosa::behavior::grpc::SkillExecutionGatewayStopChildResponse encodeSkillExecutionGatewayStopChildResponse(
    const ::tl::expected<
        void, ::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError,
                              ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>& domain);

::tl::expected<::rosa::behavior::SkillExecutionStarter, TransportFailure> decodeSkillExecutionStarter(
    const ::rosa::behavior::grpc::SkillExecutionStarter& wire);
::rosa::behavior::grpc::SkillExecutionStarter encodeSkillExecutionStarter(
    const ::rosa::behavior::SkillExecutionStarter& domain);

::tl::expected<::rosa::behavior::SkillFailure, TransportFailure> decodeSkillFailure(
    const ::rosa::behavior::grpc::SkillFailure& wire);
::rosa::behavior::grpc::SkillFailure encodeSkillFailure(const ::rosa::behavior::SkillFailure& domain);

::tl::expected<::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                               ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>,
               TransportFailure>
decodeSkillHostNotifyEStopError(const ::rosa::behavior::grpc::SkillHostNotifyEStopError& wire);
::rosa::behavior::grpc::SkillHostNotifyEStopError encodeSkillHostNotifyEStopError(
    const ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                          ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct SkillHostNotifyEStopRequestArguments {
    ::rosa::behavior::SkillHostSessionId sessionId;
    ::rosa::behavior::SkillExecutionId executionId;
    ::rosa::behavior::EStopAction action;
};

::rosa::behavior::grpc::SkillHostNotifyEStopRequest encodeSkillHostNotifyEStopRequest(
    const SkillHostNotifyEStopRequestArguments& domain);
::tl::expected<SkillHostNotifyEStopRequestArguments, TransportFailure> decodeSkillHostNotifyEStopRequest(
    const ::rosa::behavior::grpc::SkillHostNotifyEStopRequest& wire);

::tl::expected<
    ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                                         ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>,
    TransportFailure>
decodeSkillHostNotifyEStopResponse(const ::rosa::behavior::grpc::SkillHostNotifyEStopResponse& wire);
::rosa::behavior::grpc::SkillHostNotifyEStopResponse encodeSkillHostNotifyEStopResponse(
    const ::tl::expected<
        void, ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                              ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>& domain);

::tl::expected<::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                               ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>,
               TransportFailure>
decodeSkillHostPauseExecutionError(const ::rosa::behavior::grpc::SkillHostPauseExecutionError& wire);
::rosa::behavior::grpc::SkillHostPauseExecutionError encodeSkillHostPauseExecutionError(
    const ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                          ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct SkillHostPauseExecutionRequestArguments {
    ::rosa::behavior::SkillHostSessionId sessionId;
    ::rosa::behavior::SkillExecutionId executionId;
};

::rosa::behavior::grpc::SkillHostPauseExecutionRequest encodeSkillHostPauseExecutionRequest(
    const SkillHostPauseExecutionRequestArguments& domain);
::tl::expected<SkillHostPauseExecutionRequestArguments, TransportFailure> decodeSkillHostPauseExecutionRequest(
    const ::rosa::behavior::grpc::SkillHostPauseExecutionRequest& wire);

::tl::expected<::tl::expected<::std::chrono::duration<int64_t, ::std::nano>,
                              ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                                              ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>,
               TransportFailure>
decodeSkillHostPauseExecutionResponse(const ::rosa::behavior::grpc::SkillHostPauseExecutionResponse& wire);
::rosa::behavior::grpc::SkillHostPauseExecutionResponse encodeSkillHostPauseExecutionResponse(
    const ::tl::expected<::std::chrono::duration<int64_t, ::std::nano>,
                         ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                                         ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>&
        domain);

::tl::expected<::rosa::Failure<::rosa::behavior::detail::RestoreSkillExecutionError,
                               ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>,
               TransportFailure>
decodeSkillHostRestoreExecutionError(const ::rosa::behavior::grpc::SkillHostRestoreExecutionError& wire);
::rosa::behavior::grpc::SkillHostRestoreExecutionError encodeSkillHostRestoreExecutionError(
    const ::rosa::Failure<::rosa::behavior::detail::RestoreSkillExecutionError,
                          ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct SkillHostRestoreExecutionRequestArguments {
    ::rosa::behavior::SkillHostSessionId sessionId;
    ::rosa::behavior::SkillExecution execution;
};

::rosa::behavior::grpc::SkillHostRestoreExecutionRequest encodeSkillHostRestoreExecutionRequest(
    const SkillHostRestoreExecutionRequestArguments& domain);
::tl::expected<SkillHostRestoreExecutionRequestArguments, TransportFailure> decodeSkillHostRestoreExecutionRequest(
    const ::rosa::behavior::grpc::SkillHostRestoreExecutionRequest& wire);

::tl::expected<
    ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::RestoreSkillExecutionError,
                                         ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>,
    TransportFailure>
decodeSkillHostRestoreExecutionResponse(const ::rosa::behavior::grpc::SkillHostRestoreExecutionResponse& wire);
::rosa::behavior::grpc::SkillHostRestoreExecutionResponse encodeSkillHostRestoreExecutionResponse(
    const ::tl::expected<
        void, ::rosa::Failure<::rosa::behavior::detail::RestoreSkillExecutionError,
                              ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>& domain);

::tl::expected<::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                               ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>,
               TransportFailure>
decodeSkillHostResumeExecutionError(const ::rosa::behavior::grpc::SkillHostResumeExecutionError& wire);
::rosa::behavior::grpc::SkillHostResumeExecutionError encodeSkillHostResumeExecutionError(
    const ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                          ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct SkillHostResumeExecutionRequestArguments {
    ::rosa::behavior::SkillHostSessionId sessionId;
    ::rosa::behavior::SkillExecutionId executionId;
};

::rosa::behavior::grpc::SkillHostResumeExecutionRequest encodeSkillHostResumeExecutionRequest(
    const SkillHostResumeExecutionRequestArguments& domain);
::tl::expected<SkillHostResumeExecutionRequestArguments, TransportFailure> decodeSkillHostResumeExecutionRequest(
    const ::rosa::behavior::grpc::SkillHostResumeExecutionRequest& wire);

::tl::expected<
    ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                                         ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>,
    TransportFailure>
decodeSkillHostResumeExecutionResponse(const ::rosa::behavior::grpc::SkillHostResumeExecutionResponse& wire);
::rosa::behavior::grpc::SkillHostResumeExecutionResponse encodeSkillHostResumeExecutionResponse(
    const ::tl::expected<
        void, ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                              ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>& domain);

::tl::expected<::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                               ::rosa::behavior::detail::StartSkillExecutionError, ::rosa::TransportError>,
               TransportFailure>
decodeSkillHostStartExecutionError(const ::rosa::behavior::grpc::SkillHostStartExecutionError& wire);
::rosa::behavior::grpc::SkillHostStartExecutionError encodeSkillHostStartExecutionError(
    const ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                          ::rosa::behavior::detail::StartSkillExecutionError, ::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct SkillHostStartExecutionRequestArguments {
    ::rosa::behavior::SkillHostSessionId sessionId;
    ::rosa::behavior::SkillExecution execution;
};

::rosa::behavior::grpc::SkillHostStartExecutionRequest encodeSkillHostStartExecutionRequest(
    const SkillHostStartExecutionRequestArguments& domain);
::tl::expected<SkillHostStartExecutionRequestArguments, TransportFailure> decodeSkillHostStartExecutionRequest(
    const ::rosa::behavior::grpc::SkillHostStartExecutionRequest& wire);

::tl::expected<
    ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                         ::rosa::behavior::detail::StartSkillExecutionError, ::rosa::TransportError>>,
    TransportFailure>
decodeSkillHostStartExecutionResponse(const ::rosa::behavior::grpc::SkillHostStartExecutionResponse& wire);
::rosa::behavior::grpc::SkillHostStartExecutionResponse encodeSkillHostStartExecutionResponse(
    const ::tl::expected<
        void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                              ::rosa::behavior::detail::StartSkillExecutionError, ::rosa::TransportError>>& domain);

::tl::expected<::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                               ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>,
               TransportFailure>
decodeSkillHostStopExecutionError(const ::rosa::behavior::grpc::SkillHostStopExecutionError& wire);
::rosa::behavior::grpc::SkillHostStopExecutionError encodeSkillHostStopExecutionError(
    const ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                          ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct SkillHostStopExecutionRequestArguments {
    ::rosa::behavior::SkillHostSessionId sessionId;
    ::rosa::behavior::SkillExecutionId executionId;
};

::rosa::behavior::grpc::SkillHostStopExecutionRequest encodeSkillHostStopExecutionRequest(
    const SkillHostStopExecutionRequestArguments& domain);
::tl::expected<SkillHostStopExecutionRequestArguments, TransportFailure> decodeSkillHostStopExecutionRequest(
    const ::rosa::behavior::grpc::SkillHostStopExecutionRequest& wire);

::tl::expected<::tl::expected<::std::chrono::duration<int64_t, ::std::nano>,
                              ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                                              ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>,
               TransportFailure>
decodeSkillHostStopExecutionResponse(const ::rosa::behavior::grpc::SkillHostStopExecutionResponse& wire);
::rosa::behavior::grpc::SkillHostStopExecutionResponse encodeSkillHostStopExecutionResponse(
    const ::tl::expected<::std::chrono::duration<int64_t, ::std::nano>,
                         ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                                         ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>&
        domain);

::tl::expected<::rosa::behavior::SkillKey, TransportFailure> decodeSkillKey(
    const ::rosa::behavior::grpc::SkillKey& wire);
::rosa::behavior::grpc::SkillKey encodeSkillKey(const ::rosa::behavior::SkillKey& domain);

::tl::expected<::rosa::behavior::SkillMetadata, TransportFailure> decodeSkillMetadata(
    const ::rosa::behavior::grpc::SkillMetadata& wire);
::rosa::behavior::grpc::SkillMetadata encodeSkillMetadata(const ::rosa::behavior::SkillMetadata& domain);

::tl::expected<::rosa::behavior::SkillRef, TransportFailure> decodeSkillRef(
    const ::rosa::behavior::grpc::SkillRef& wire);
::rosa::behavior::grpc::SkillRef encodeSkillRef(const ::rosa::behavior::SkillRef& domain);

::tl::expected<::rosa::Failure<::rosa::behavior::detail::RegisterSkillsError, ::rosa::TransportError>, TransportFailure>
decodeSkillRegistryRegisterSkillsError(const ::rosa::behavior::grpc::SkillRegistryRegisterSkillsError& wire);
::rosa::behavior::grpc::SkillRegistryRegisterSkillsError encodeSkillRegistryRegisterSkillsError(
    const ::rosa::Failure<::rosa::behavior::detail::RegisterSkillsError, ::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct SkillRegistryRegisterSkillsRequestArguments {
    ::std::vector<::rosa::behavior::QualifiedSkillMetadata> skills;
};

::rosa::behavior::grpc::SkillRegistryRegisterSkillsRequest encodeSkillRegistryRegisterSkillsRequest(
    const SkillRegistryRegisterSkillsRequestArguments& domain);
::tl::expected<SkillRegistryRegisterSkillsRequestArguments, TransportFailure> decodeSkillRegistryRegisterSkillsRequest(
    const ::rosa::behavior::grpc::SkillRegistryRegisterSkillsRequest& wire);

::tl::expected<::tl::expected<::std::string,
                              ::rosa::Failure<::rosa::behavior::detail::RegisterSkillsError, ::rosa::TransportError>>,
               TransportFailure>
decodeSkillRegistryRegisterSkillsResponse(const ::rosa::behavior::grpc::SkillRegistryRegisterSkillsResponse& wire);
::rosa::behavior::grpc::SkillRegistryRegisterSkillsResponse encodeSkillRegistryRegisterSkillsResponse(
    const ::tl::expected<
        ::std::string, ::rosa::Failure<::rosa::behavior::detail::RegisterSkillsError, ::rosa::TransportError>>& domain);

::tl::expected<::rosa::Failure<::rosa::behavior::detail::ResumeSkillHostSessionError, ::rosa::TransportError>,
               TransportFailure>
decodeSkillRegistryResumeSessionError(const ::rosa::behavior::grpc::SkillRegistryResumeSessionError& wire);
::rosa::behavior::grpc::SkillRegistryResumeSessionError encodeSkillRegistryResumeSessionError(
    const ::rosa::Failure<::rosa::behavior::detail::ResumeSkillHostSessionError, ::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct SkillRegistryResumeSessionRequestArguments {
    ::rosa::behavior::SkillHostSessionId sessionId;
};

::rosa::behavior::grpc::SkillRegistryResumeSessionRequest encodeSkillRegistryResumeSessionRequest(
    const SkillRegistryResumeSessionRequestArguments& domain);
::tl::expected<SkillRegistryResumeSessionRequestArguments, TransportFailure> decodeSkillRegistryResumeSessionRequest(
    const ::rosa::behavior::grpc::SkillRegistryResumeSessionRequest& wire);

::tl::expected<::tl::expected<::std::string, ::rosa::Failure<::rosa::behavior::detail::ResumeSkillHostSessionError,
                                                             ::rosa::TransportError>>,
               TransportFailure>
decodeSkillRegistryResumeSessionResponse(const ::rosa::behavior::grpc::SkillRegistryResumeSessionResponse& wire);
::rosa::behavior::grpc::SkillRegistryResumeSessionResponse encodeSkillRegistryResumeSessionResponse(
    const ::tl::expected<::std::string, ::rosa::Failure<::rosa::behavior::detail::ResumeSkillHostSessionError,
                                                        ::rosa::TransportError>>& domain);

::tl::expected<::rosa::Failure<::rosa::behavior::detail::UnregisterSkillsError, ::rosa::TransportError>,
               TransportFailure>
decodeSkillRegistryUnregisterSkillsError(const ::rosa::behavior::grpc::SkillRegistryUnregisterSkillsError& wire);
::rosa::behavior::grpc::SkillRegistryUnregisterSkillsError encodeSkillRegistryUnregisterSkillsError(
    const ::rosa::Failure<::rosa::behavior::detail::UnregisterSkillsError, ::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct SkillRegistryUnregisterSkillsRequestArguments {
    ::rosa::behavior::SkillHostSessionId sessionId;
};

::rosa::behavior::grpc::SkillRegistryUnregisterSkillsRequest encodeSkillRegistryUnregisterSkillsRequest(
    const SkillRegistryUnregisterSkillsRequestArguments& domain);
::tl::expected<SkillRegistryUnregisterSkillsRequestArguments, TransportFailure>
decodeSkillRegistryUnregisterSkillsRequest(const ::rosa::behavior::grpc::SkillRegistryUnregisterSkillsRequest& wire);

::tl::expected<
    ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::UnregisterSkillsError, ::rosa::TransportError>>,
    TransportFailure>
decodeSkillRegistryUnregisterSkillsResponse(const ::rosa::behavior::grpc::SkillRegistryUnregisterSkillsResponse& wire);
::rosa::behavior::grpc::SkillRegistryUnregisterSkillsResponse encodeSkillRegistryUnregisterSkillsResponse(
    const ::tl::expected<
        void, ::rosa::Failure<::rosa::behavior::detail::UnregisterSkillsError, ::rosa::TransportError>>& domain);

::tl::expected<::rosa::behavior::SkillStatus, TransportFailure> decodeSkillStatus(
    const ::rosa::behavior::grpc::SkillStatus& wire);
::rosa::behavior::grpc::SkillStatus encodeSkillStatus(const ::rosa::behavior::SkillStatus& domain);

::tl::expected<::rosa::behavior::UpdateWorkflowInput, TransportFailure> decodeUpdateWorkflowInput(
    const ::rosa::behavior::grpc::UpdateWorkflowInput& wire);
::rosa::behavior::grpc::UpdateWorkflowInput encodeUpdateWorkflowInput(
    const ::rosa::behavior::UpdateWorkflowInput& domain);

::tl::expected<::rosa::behavior::UpdateWorkflowSpec, TransportFailure> decodeUpdateWorkflowSpec(
    const ::rosa::behavior::grpc::UpdateWorkflowSpec& wire);
::rosa::behavior::grpc::UpdateWorkflowSpec encodeUpdateWorkflowSpec(const ::rosa::behavior::UpdateWorkflowSpec& domain);

::tl::expected<::rosa::behavior::Workflow, TransportFailure> decodeWorkflow(
    const ::rosa::behavior::grpc::Workflow& wire);
::rosa::behavior::grpc::Workflow encodeWorkflow(const ::rosa::behavior::Workflow& domain);

::tl::expected<::rosa::behavior::WorkflowChangeEvent, TransportFailure> decodeWorkflowChangeEvent(
    const ::rosa::behavior::grpc::WorkflowChangeEvent& wire);
::rosa::behavior::grpc::WorkflowChangeEvent encodeWorkflowChangeEvent(
    const ::rosa::behavior::WorkflowChangeEvent& domain);

::tl::expected<::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>, TransportFailure>
decodeWorkflowSchedulerClearWorkflowResumeInterventionError(
    const ::rosa::behavior::grpc::WorkflowSchedulerClearWorkflowResumeInterventionError& wire);
::rosa::behavior::grpc::WorkflowSchedulerClearWorkflowResumeInterventionError
encodeWorkflowSchedulerClearWorkflowResumeInterventionError(
    const ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct WorkflowSchedulerClearWorkflowResumeInterventionRequestArguments {
    ::rosa::behavior::WorkflowId workflowId;
};

::rosa::behavior::grpc::WorkflowSchedulerClearWorkflowResumeInterventionRequest
encodeWorkflowSchedulerClearWorkflowResumeInterventionRequest(
    const WorkflowSchedulerClearWorkflowResumeInterventionRequestArguments& domain);
::tl::expected<WorkflowSchedulerClearWorkflowResumeInterventionRequestArguments, TransportFailure>
decodeWorkflowSchedulerClearWorkflowResumeInterventionRequest(
    const ::rosa::behavior::grpc::WorkflowSchedulerClearWorkflowResumeInterventionRequest& wire);

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>,
               TransportFailure>
decodeWorkflowSchedulerClearWorkflowResumeInterventionResponse(
    const ::rosa::behavior::grpc::WorkflowSchedulerClearWorkflowResumeInterventionResponse& wire);
::rosa::behavior::grpc::WorkflowSchedulerClearWorkflowResumeInterventionResponse
encodeWorkflowSchedulerClearWorkflowResumeInterventionResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>&
        domain);

::tl::expected<::rosa::Issue<::rosa::TransportError>, TransportFailure>
decodeWorkflowSchedulerInFlightWorkflowStatusIssue(
    const ::rosa::behavior::grpc::WorkflowSchedulerInFlightWorkflowStatusIssue& wire);
::rosa::behavior::grpc::WorkflowSchedulerInFlightWorkflowStatusIssue encodeWorkflowSchedulerInFlightWorkflowStatusIssue(
    const ::rosa::Issue<::rosa::TransportError>& domain);

::tl::expected<
    ::rosa::StateSnapshot<::tl::optional<::rosa::behavior::WorkflowStatus>, ::rosa::Issue<::rosa::TransportError>>,
    TransportFailure>
decodeWorkflowSchedulerInFlightWorkflowStatusNotification(
    const ::rosa::behavior::grpc::WorkflowSchedulerInFlightWorkflowStatusNotification& wire);
::rosa::behavior::grpc::WorkflowSchedulerInFlightWorkflowStatusNotification
encodeWorkflowSchedulerInFlightWorkflowStatusNotificationCurrent(
    const ::tl::optional<::rosa::behavior::WorkflowStatus>& domain);
::rosa::behavior::grpc::WorkflowSchedulerInFlightWorkflowStatusNotification
encodeWorkflowSchedulerInFlightWorkflowStatusNotificationStale(
    const ::tl::optional<::rosa::behavior::WorkflowStatus>& last, const ::rosa::Issue<::rosa::TransportError>& issue);
::rosa::behavior::grpc::WorkflowSchedulerInFlightWorkflowStatusNotification
encodeWorkflowSchedulerInFlightWorkflowStatusNotificationUnavailable(
    const ::rosa::Issue<::rosa::TransportError>& issue);

/// The Domain parameters of one RPC request.
struct WorkflowSchedulerInFlightWorkflowStatusRequestArguments {};

::rosa::behavior::grpc::WorkflowSchedulerInFlightWorkflowStatusRequest
encodeWorkflowSchedulerInFlightWorkflowStatusRequest(const WorkflowSchedulerInFlightWorkflowStatusRequestArguments&);
::tl::expected<WorkflowSchedulerInFlightWorkflowStatusRequestArguments, TransportFailure>
decodeWorkflowSchedulerInFlightWorkflowStatusRequest(
    const ::rosa::behavior::grpc::WorkflowSchedulerInFlightWorkflowStatusRequest&);

::tl::expected<::rosa::Issue<::rosa::behavior::WorkflowObservationError, ::rosa::TransportError>, TransportFailure>
decodeWorkflowSchedulerObserveWorkflowStatusIssue(
    const ::rosa::behavior::grpc::WorkflowSchedulerObserveWorkflowStatusIssue& wire);
::rosa::behavior::grpc::WorkflowSchedulerObserveWorkflowStatusIssue encodeWorkflowSchedulerObserveWorkflowStatusIssue(
    const ::rosa::Issue<::rosa::behavior::WorkflowObservationError, ::rosa::TransportError>& domain);

::tl::expected<::rosa::StateSnapshot<::rosa::behavior::WorkflowStatus,
                                     ::rosa::Issue<::rosa::behavior::WorkflowObservationError, ::rosa::TransportError>>,
               TransportFailure>
decodeWorkflowSchedulerObserveWorkflowStatusNotification(
    const ::rosa::behavior::grpc::WorkflowSchedulerObserveWorkflowStatusNotification& wire);
::rosa::behavior::grpc::WorkflowSchedulerObserveWorkflowStatusNotification
encodeWorkflowSchedulerObserveWorkflowStatusNotificationCurrent(const ::rosa::behavior::WorkflowStatus& domain);
::rosa::behavior::grpc::WorkflowSchedulerObserveWorkflowStatusNotification
encodeWorkflowSchedulerObserveWorkflowStatusNotificationStale(
    const ::rosa::behavior::WorkflowStatus& last,
    const ::rosa::Issue<::rosa::behavior::WorkflowObservationError, ::rosa::TransportError>& issue);
::rosa::behavior::grpc::WorkflowSchedulerObserveWorkflowStatusNotification
encodeWorkflowSchedulerObserveWorkflowStatusNotificationUnavailable(
    const ::rosa::Issue<::rosa::behavior::WorkflowObservationError, ::rosa::TransportError>& issue);

/// The Domain parameters of one RPC request.
struct WorkflowSchedulerObserveWorkflowStatusRequestArguments {
    ::rosa::behavior::WorkflowId workflowId;
};

::rosa::behavior::grpc::WorkflowSchedulerObserveWorkflowStatusRequest
encodeWorkflowSchedulerObserveWorkflowStatusRequest(
    const WorkflowSchedulerObserveWorkflowStatusRequestArguments& domain);
::tl::expected<WorkflowSchedulerObserveWorkflowStatusRequestArguments, TransportFailure>
decodeWorkflowSchedulerObserveWorkflowStatusRequest(
    const ::rosa::behavior::grpc::WorkflowSchedulerObserveWorkflowStatusRequest& wire);

::tl::expected<::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>, TransportFailure>
decodeWorkflowSchedulerPauseWorkflowError(const ::rosa::behavior::grpc::WorkflowSchedulerPauseWorkflowError& wire);
::rosa::behavior::grpc::WorkflowSchedulerPauseWorkflowError encodeWorkflowSchedulerPauseWorkflowError(
    const ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct WorkflowSchedulerPauseWorkflowRequestArguments {
    ::rosa::behavior::WorkflowId workflowId;
};

::rosa::behavior::grpc::WorkflowSchedulerPauseWorkflowRequest encodeWorkflowSchedulerPauseWorkflowRequest(
    const WorkflowSchedulerPauseWorkflowRequestArguments& domain);
::tl::expected<WorkflowSchedulerPauseWorkflowRequestArguments, TransportFailure>
decodeWorkflowSchedulerPauseWorkflowRequest(const ::rosa::behavior::grpc::WorkflowSchedulerPauseWorkflowRequest& wire);

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>,
               TransportFailure>
decodeWorkflowSchedulerPauseWorkflowResponse(
    const ::rosa::behavior::grpc::WorkflowSchedulerPauseWorkflowResponse& wire);
::rosa::behavior::grpc::WorkflowSchedulerPauseWorkflowResponse encodeWorkflowSchedulerPauseWorkflowResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>&
        domain);

::tl::expected<::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>, TransportFailure>
decodeWorkflowSchedulerRestoreWorkflowError(const ::rosa::behavior::grpc::WorkflowSchedulerRestoreWorkflowError& wire);
::rosa::behavior::grpc::WorkflowSchedulerRestoreWorkflowError encodeWorkflowSchedulerRestoreWorkflowError(
    const ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct WorkflowSchedulerRestoreWorkflowRequestArguments {
    ::rosa::behavior::WorkflowId workflowId;
};

::rosa::behavior::grpc::WorkflowSchedulerRestoreWorkflowRequest encodeWorkflowSchedulerRestoreWorkflowRequest(
    const WorkflowSchedulerRestoreWorkflowRequestArguments& domain);
::tl::expected<WorkflowSchedulerRestoreWorkflowRequestArguments, TransportFailure>
decodeWorkflowSchedulerRestoreWorkflowRequest(
    const ::rosa::behavior::grpc::WorkflowSchedulerRestoreWorkflowRequest& wire);

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>,
               TransportFailure>
decodeWorkflowSchedulerRestoreWorkflowResponse(
    const ::rosa::behavior::grpc::WorkflowSchedulerRestoreWorkflowResponse& wire);
::rosa::behavior::grpc::WorkflowSchedulerRestoreWorkflowResponse encodeWorkflowSchedulerRestoreWorkflowResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>&
        domain);

::tl::expected<::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>, TransportFailure>
decodeWorkflowSchedulerResumeWorkflowError(const ::rosa::behavior::grpc::WorkflowSchedulerResumeWorkflowError& wire);
::rosa::behavior::grpc::WorkflowSchedulerResumeWorkflowError encodeWorkflowSchedulerResumeWorkflowError(
    const ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct WorkflowSchedulerResumeWorkflowRequestArguments {
    ::rosa::behavior::WorkflowId workflowId;
};

::rosa::behavior::grpc::WorkflowSchedulerResumeWorkflowRequest encodeWorkflowSchedulerResumeWorkflowRequest(
    const WorkflowSchedulerResumeWorkflowRequestArguments& domain);
::tl::expected<WorkflowSchedulerResumeWorkflowRequestArguments, TransportFailure>
decodeWorkflowSchedulerResumeWorkflowRequest(
    const ::rosa::behavior::grpc::WorkflowSchedulerResumeWorkflowRequest& wire);

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>,
               TransportFailure>
decodeWorkflowSchedulerResumeWorkflowResponse(
    const ::rosa::behavior::grpc::WorkflowSchedulerResumeWorkflowResponse& wire);
::rosa::behavior::grpc::WorkflowSchedulerResumeWorkflowResponse encodeWorkflowSchedulerResumeWorkflowResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>&
        domain);

::tl::expected<::rosa::Failure<::rosa::behavior::StartWorkflowError, ::rosa::TransportError>, TransportFailure>
decodeWorkflowSchedulerStartWorkflowError(const ::rosa::behavior::grpc::WorkflowSchedulerStartWorkflowError& wire);
::rosa::behavior::grpc::WorkflowSchedulerStartWorkflowError encodeWorkflowSchedulerStartWorkflowError(
    const ::rosa::Failure<::rosa::behavior::StartWorkflowError, ::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct WorkflowSchedulerStartWorkflowRequestArguments {
    ::rosa::behavior::WorkflowId workflowId;
};

::rosa::behavior::grpc::WorkflowSchedulerStartWorkflowRequest encodeWorkflowSchedulerStartWorkflowRequest(
    const WorkflowSchedulerStartWorkflowRequestArguments& domain);
::tl::expected<WorkflowSchedulerStartWorkflowRequestArguments, TransportFailure>
decodeWorkflowSchedulerStartWorkflowRequest(const ::rosa::behavior::grpc::WorkflowSchedulerStartWorkflowRequest& wire);

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::behavior::StartWorkflowError, ::rosa::TransportError>>,
               TransportFailure>
decodeWorkflowSchedulerStartWorkflowResponse(
    const ::rosa::behavior::grpc::WorkflowSchedulerStartWorkflowResponse& wire);
::rosa::behavior::grpc::WorkflowSchedulerStartWorkflowResponse encodeWorkflowSchedulerStartWorkflowResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::behavior::StartWorkflowError, ::rosa::TransportError>>& domain);

::tl::expected<::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>, TransportFailure>
decodeWorkflowSchedulerStopWorkflowError(const ::rosa::behavior::grpc::WorkflowSchedulerStopWorkflowError& wire);
::rosa::behavior::grpc::WorkflowSchedulerStopWorkflowError encodeWorkflowSchedulerStopWorkflowError(
    const ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct WorkflowSchedulerStopWorkflowRequestArguments {
    ::rosa::behavior::WorkflowId workflowId;
};

::rosa::behavior::grpc::WorkflowSchedulerStopWorkflowRequest encodeWorkflowSchedulerStopWorkflowRequest(
    const WorkflowSchedulerStopWorkflowRequestArguments& domain);
::tl::expected<WorkflowSchedulerStopWorkflowRequestArguments, TransportFailure>
decodeWorkflowSchedulerStopWorkflowRequest(const ::rosa::behavior::grpc::WorkflowSchedulerStopWorkflowRequest& wire);

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>,
               TransportFailure>
decodeWorkflowSchedulerStopWorkflowResponse(const ::rosa::behavior::grpc::WorkflowSchedulerStopWorkflowResponse& wire);
::rosa::behavior::grpc::WorkflowSchedulerStopWorkflowResponse encodeWorkflowSchedulerStopWorkflowResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>&
        domain);

::tl::expected<::rosa::behavior::WorkflowSpec, TransportFailure> decodeWorkflowSpec(
    const ::rosa::behavior::grpc::WorkflowSpec& wire);
::rosa::behavior::grpc::WorkflowSpec encodeWorkflowSpec(const ::rosa::behavior::WorkflowSpec& domain);

::tl::expected<::rosa::behavior::WorkflowStatus, TransportFailure> decodeWorkflowStatus(
    const ::rosa::behavior::grpc::WorkflowStatus& wire);
::rosa::behavior::grpc::WorkflowStatus encodeWorkflowStatus(const ::rosa::behavior::WorkflowStatus& domain);

::tl::expected<::rosa::Issue<::rosa::TransportError>, TransportFailure> decodeWorkflowStoreChangeEventsIssue(
    const ::rosa::behavior::grpc::WorkflowStoreChangeEventsIssue& wire);
::rosa::behavior::grpc::WorkflowStoreChangeEventsIssue encodeWorkflowStoreChangeEventsIssue(
    const ::rosa::Issue<::rosa::TransportError>& domain);

::tl::expected<::tl::expected<::rosa::behavior::WorkflowChangeEvent, ::rosa::Issue<::rosa::TransportError>>,
               TransportFailure>
decodeWorkflowStoreChangeEventsNotification(const ::rosa::behavior::grpc::WorkflowStoreChangeEventsNotification& wire);
bool is_WorkflowStoreChangeEventsNotification_gap(
    const ::rosa::behavior::grpc::WorkflowStoreChangeEventsNotification& wire);
::rosa::behavior::grpc::WorkflowStoreChangeEventsNotification encodeWorkflowStoreChangeEventsNotificationEvent(
    const ::rosa::behavior::WorkflowChangeEvent& domain);
::rosa::behavior::grpc::WorkflowStoreChangeEventsNotification
encodeWorkflowStoreChangeEventsNotificationDiscontinuity();
::rosa::behavior::grpc::WorkflowStoreChangeEventsNotification encodeWorkflowStoreChangeEventsNotificationIssue(
    const ::rosa::Issue<::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct WorkflowStoreChangeEventsRequestArguments {};

::rosa::behavior::grpc::WorkflowStoreChangeEventsRequest encodeWorkflowStoreChangeEventsRequest(
    const WorkflowStoreChangeEventsRequestArguments&);
::tl::expected<WorkflowStoreChangeEventsRequestArguments, TransportFailure> decodeWorkflowStoreChangeEventsRequest(
    const ::rosa::behavior::grpc::WorkflowStoreChangeEventsRequest&);

::tl::expected<::rosa::Failure<::rosa::behavior::CreateWorkflowError, ::rosa::TransportError>, TransportFailure>
decodeWorkflowStoreCreateWorkflowError(const ::rosa::behavior::grpc::WorkflowStoreCreateWorkflowError& wire);
::rosa::behavior::grpc::WorkflowStoreCreateWorkflowError encodeWorkflowStoreCreateWorkflowError(
    const ::rosa::Failure<::rosa::behavior::CreateWorkflowError, ::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct WorkflowStoreCreateWorkflowRequestArguments {
    ::rosa::behavior::CreateWorkflowInput input;
};

::rosa::behavior::grpc::WorkflowStoreCreateWorkflowRequest encodeWorkflowStoreCreateWorkflowRequest(
    const WorkflowStoreCreateWorkflowRequestArguments& domain);
::tl::expected<WorkflowStoreCreateWorkflowRequestArguments, TransportFailure> decodeWorkflowStoreCreateWorkflowRequest(
    const ::rosa::behavior::grpc::WorkflowStoreCreateWorkflowRequest& wire);

::tl::expected<::tl::expected<::rosa::behavior::Workflow,
                              ::rosa::Failure<::rosa::behavior::CreateWorkflowError, ::rosa::TransportError>>,
               TransportFailure>
decodeWorkflowStoreCreateWorkflowResponse(const ::rosa::behavior::grpc::WorkflowStoreCreateWorkflowResponse& wire);
::rosa::behavior::grpc::WorkflowStoreCreateWorkflowResponse encodeWorkflowStoreCreateWorkflowResponse(
    const ::tl::expected<::rosa::behavior::Workflow,
                         ::rosa::Failure<::rosa::behavior::CreateWorkflowError, ::rosa::TransportError>>& domain);

::tl::expected<::rosa::Failure<::rosa::behavior::DeleteWorkflowError, ::rosa::TransportError>, TransportFailure>
decodeWorkflowStoreDeleteWorkflowsError(const ::rosa::behavior::grpc::WorkflowStoreDeleteWorkflowsError& wire);
::rosa::behavior::grpc::WorkflowStoreDeleteWorkflowsError encodeWorkflowStoreDeleteWorkflowsError(
    const ::rosa::Failure<::rosa::behavior::DeleteWorkflowError, ::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct WorkflowStoreDeleteWorkflowsRequestArguments {
    ::std::unordered_set<::std::string> workflowIds;
};

::rosa::behavior::grpc::WorkflowStoreDeleteWorkflowsRequest encodeWorkflowStoreDeleteWorkflowsRequest(
    const WorkflowStoreDeleteWorkflowsRequestArguments& domain);
::tl::expected<WorkflowStoreDeleteWorkflowsRequestArguments, TransportFailure>
decodeWorkflowStoreDeleteWorkflowsRequest(const ::rosa::behavior::grpc::WorkflowStoreDeleteWorkflowsRequest& wire);

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::behavior::DeleteWorkflowError, ::rosa::TransportError>>,
               TransportFailure>
decodeWorkflowStoreDeleteWorkflowsResponse(const ::rosa::behavior::grpc::WorkflowStoreDeleteWorkflowsResponse& wire);
::rosa::behavior::grpc::WorkflowStoreDeleteWorkflowsResponse encodeWorkflowStoreDeleteWorkflowsResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::behavior::DeleteWorkflowError, ::rosa::TransportError>>& domain);

::tl::expected<::rosa::Failure<::rosa::TransportError>, TransportFailure> decodeWorkflowStoreGetWorkflowError(
    const ::rosa::behavior::grpc::WorkflowStoreGetWorkflowError& wire);
::rosa::behavior::grpc::WorkflowStoreGetWorkflowError encodeWorkflowStoreGetWorkflowError(
    const ::rosa::Failure<::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct WorkflowStoreGetWorkflowRequestArguments {
    ::rosa::behavior::WorkflowId workflowId;
};

::rosa::behavior::grpc::WorkflowStoreGetWorkflowRequest encodeWorkflowStoreGetWorkflowRequest(
    const WorkflowStoreGetWorkflowRequestArguments& domain);
::tl::expected<WorkflowStoreGetWorkflowRequestArguments, TransportFailure> decodeWorkflowStoreGetWorkflowRequest(
    const ::rosa::behavior::grpc::WorkflowStoreGetWorkflowRequest& wire);

::tl::expected<::tl::expected<::tl::optional<::rosa::behavior::Workflow>, ::rosa::Failure<::rosa::TransportError>>,
               TransportFailure>
decodeWorkflowStoreGetWorkflowResponse(const ::rosa::behavior::grpc::WorkflowStoreGetWorkflowResponse& wire);
::rosa::behavior::grpc::WorkflowStoreGetWorkflowResponse encodeWorkflowStoreGetWorkflowResponse(
    const ::tl::expected<::tl::optional<::rosa::behavior::Workflow>, ::rosa::Failure<::rosa::TransportError>>& domain);

::tl::expected<::rosa::Failure<::rosa::TransportError>, TransportFailure> decodeWorkflowStoreListWorkflowsError(
    const ::rosa::behavior::grpc::WorkflowStoreListWorkflowsError& wire);
::rosa::behavior::grpc::WorkflowStoreListWorkflowsError encodeWorkflowStoreListWorkflowsError(
    const ::rosa::Failure<::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct WorkflowStoreListWorkflowsRequestArguments {};

::rosa::behavior::grpc::WorkflowStoreListWorkflowsRequest encodeWorkflowStoreListWorkflowsRequest(
    const WorkflowStoreListWorkflowsRequestArguments&);
::tl::expected<WorkflowStoreListWorkflowsRequestArguments, TransportFailure> decodeWorkflowStoreListWorkflowsRequest(
    const ::rosa::behavior::grpc::WorkflowStoreListWorkflowsRequest&);

::tl::expected<::tl::expected<::std::vector<::rosa::behavior::Workflow>, ::rosa::Failure<::rosa::TransportError>>,
               TransportFailure>
decodeWorkflowStoreListWorkflowsResponse(const ::rosa::behavior::grpc::WorkflowStoreListWorkflowsResponse& wire);
::rosa::behavior::grpc::WorkflowStoreListWorkflowsResponse encodeWorkflowStoreListWorkflowsResponse(
    const ::tl::expected<::std::vector<::rosa::behavior::Workflow>, ::rosa::Failure<::rosa::TransportError>>& domain);

::tl::expected<::rosa::Failure<::rosa::behavior::UpdateWorkflowError, ::rosa::TransportError>, TransportFailure>
decodeWorkflowStoreUpdateWorkflowError(const ::rosa::behavior::grpc::WorkflowStoreUpdateWorkflowError& wire);
::rosa::behavior::grpc::WorkflowStoreUpdateWorkflowError encodeWorkflowStoreUpdateWorkflowError(
    const ::rosa::Failure<::rosa::behavior::UpdateWorkflowError, ::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct WorkflowStoreUpdateWorkflowRequestArguments {
    ::rosa::behavior::WorkflowId workflowId;
    ::rosa::behavior::UpdateWorkflowInput input;
};

::rosa::behavior::grpc::WorkflowStoreUpdateWorkflowRequest encodeWorkflowStoreUpdateWorkflowRequest(
    const WorkflowStoreUpdateWorkflowRequestArguments& domain);
::tl::expected<WorkflowStoreUpdateWorkflowRequestArguments, TransportFailure> decodeWorkflowStoreUpdateWorkflowRequest(
    const ::rosa::behavior::grpc::WorkflowStoreUpdateWorkflowRequest& wire);

::tl::expected<::tl::expected<::rosa::behavior::Workflow,
                              ::rosa::Failure<::rosa::behavior::UpdateWorkflowError, ::rosa::TransportError>>,
               TransportFailure>
decodeWorkflowStoreUpdateWorkflowResponse(const ::rosa::behavior::grpc::WorkflowStoreUpdateWorkflowResponse& wire);
::rosa::behavior::grpc::WorkflowStoreUpdateWorkflowResponse encodeWorkflowStoreUpdateWorkflowResponse(
    const ::tl::expected<::rosa::behavior::Workflow,
                         ::rosa::Failure<::rosa::behavior::UpdateWorkflowError, ::rosa::TransportError>>& domain);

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

// Maps `::rosa::behavior::ChildSkillObservationError` onto its wire form, member by member.
::rosa::behavior::grpc::ChildSkillObservationError encodeChildSkillObservationError(
    ::rosa::behavior::ChildSkillObservationError domain);
::tl::expected<::rosa::behavior::ChildSkillObservationError, TransportFailure> decodeChildSkillObservationError(
    ::rosa::behavior::grpc::ChildSkillObservationError wire);

// Maps `::rosa::behavior::ChildSkillSchedulingError` onto its wire form, member by member.
::rosa::behavior::grpc::ChildSkillSchedulingError encodeChildSkillSchedulingError(
    ::rosa::behavior::ChildSkillSchedulingError domain);
::tl::expected<::rosa::behavior::ChildSkillSchedulingError, TransportFailure> decodeChildSkillSchedulingError(
    ::rosa::behavior::grpc::ChildSkillSchedulingError wire);

// Maps `::rosa::behavior::detail::ControlSkillExecutionError` onto its wire form, member by member.
::rosa::behavior::grpc::ControlSkillExecutionError encodeControlSkillExecutionError(
    ::rosa::behavior::detail::ControlSkillExecutionError domain);
::tl::expected<::rosa::behavior::detail::ControlSkillExecutionError, TransportFailure> decodeControlSkillExecutionError(
    ::rosa::behavior::grpc::ControlSkillExecutionError wire);

// Maps `::rosa::behavior::CreateWorkflowError` onto its wire form, member by member.
::rosa::behavior::grpc::CreateWorkflowError encodeCreateWorkflowError(::rosa::behavior::CreateWorkflowError domain);
::tl::expected<::rosa::behavior::CreateWorkflowError, TransportFailure> decodeCreateWorkflowError(
    ::rosa::behavior::grpc::CreateWorkflowError wire);

// Maps `::rosa::behavior::DeleteWorkflowError` onto its wire form, member by member.
::rosa::behavior::grpc::DeleteWorkflowError encodeDeleteWorkflowError(::rosa::behavior::DeleteWorkflowError domain);
::tl::expected<::rosa::behavior::DeleteWorkflowError, TransportFailure> decodeDeleteWorkflowError(
    ::rosa::behavior::grpc::DeleteWorkflowError wire);

// Maps `::rosa::behavior::EStopAction` onto its wire form, member by member.
::rosa::behavior::grpc::EStopAction encodeEStopAction(::rosa::behavior::EStopAction domain);
::tl::expected<::rosa::behavior::EStopAction, TransportFailure> decodeEStopAction(
    ::rosa::behavior::grpc::EStopAction wire);

// Maps `::rosa::behavior::detail::RegisterSkillsError` onto its wire form, member by member.
::rosa::behavior::grpc::RegisterSkillsError encodeRegisterSkillsError(
    ::rosa::behavior::detail::RegisterSkillsError domain);
::tl::expected<::rosa::behavior::detail::RegisterSkillsError, TransportFailure> decodeRegisterSkillsError(
    ::rosa::behavior::grpc::RegisterSkillsError wire);

// Maps `::rosa::behavior::detail::RestoreSkillExecutionError` onto its wire form, member by member.
::rosa::behavior::grpc::RestoreSkillExecutionError encodeRestoreSkillExecutionError(
    ::rosa::behavior::detail::RestoreSkillExecutionError domain);
::tl::expected<::rosa::behavior::detail::RestoreSkillExecutionError, TransportFailure> decodeRestoreSkillExecutionError(
    ::rosa::behavior::grpc::RestoreSkillExecutionError wire);

// Maps `::rosa::behavior::detail::ResumeSkillHostSessionError` onto its wire form, member by member.
::rosa::behavior::grpc::ResumeSkillHostSessionError encodeResumeSkillHostSessionError(
    ::rosa::behavior::detail::ResumeSkillHostSessionError domain);
::tl::expected<::rosa::behavior::detail::ResumeSkillHostSessionError, TransportFailure>
decodeResumeSkillHostSessionError(::rosa::behavior::grpc::ResumeSkillHostSessionError wire);

// Maps `::rosa::behavior::SkillFailureKind` onto its wire form, member by member.
::rosa::behavior::grpc::SkillFailureKind encodeSkillFailureKind(::rosa::behavior::SkillFailureKind domain);
::tl::expected<::rosa::behavior::SkillFailureKind, TransportFailure> decodeSkillFailureKind(
    ::rosa::behavior::grpc::SkillFailureKind wire);

// Maps `::rosa::behavior::detail::SkillHostSessionError` onto its wire form, member by member.
::rosa::behavior::grpc::SkillHostSessionError encodeSkillHostSessionError(
    ::rosa::behavior::detail::SkillHostSessionError domain);
::tl::expected<::rosa::behavior::detail::SkillHostSessionError, TransportFailure> decodeSkillHostSessionError(
    ::rosa::behavior::grpc::SkillHostSessionError wire);

// Maps `::rosa::behavior::SkillReportingError` onto its wire form, member by member.
::rosa::behavior::grpc::SkillReportingError encodeSkillReportingError(::rosa::behavior::SkillReportingError domain);
::tl::expected<::rosa::behavior::SkillReportingError, TransportFailure> decodeSkillReportingError(
    ::rosa::behavior::grpc::SkillReportingError wire);

// Maps `::rosa::behavior::SkillStarterKind` onto its wire form, member by member.
::rosa::behavior::grpc::SkillStarterKind encodeSkillStarterKind(::rosa::behavior::SkillStarterKind domain);
::tl::expected<::rosa::behavior::SkillStarterKind, TransportFailure> decodeSkillStarterKind(
    ::rosa::behavior::grpc::SkillStarterKind wire);

// Maps `::rosa::behavior::SkillState` onto its wire form, member by member.
::rosa::behavior::grpc::SkillState encodeSkillState(::rosa::behavior::SkillState domain);
::tl::expected<::rosa::behavior::SkillState, TransportFailure> decodeSkillState(
    ::rosa::behavior::grpc::SkillState wire);

// Maps `::rosa::behavior::SkillSystemFailureReason` onto its wire form, member by member.
::rosa::behavior::grpc::SkillSystemFailureReason encodeSkillSystemFailureReason(
    ::rosa::behavior::SkillSystemFailureReason domain);
::tl::expected<::rosa::behavior::SkillSystemFailureReason, TransportFailure> decodeSkillSystemFailureReason(
    ::rosa::behavior::grpc::SkillSystemFailureReason wire);

// Maps `::rosa::behavior::StartChildSkillError` onto its wire form, member by member.
::rosa::behavior::grpc::StartChildSkillError encodeStartChildSkillError(::rosa::behavior::StartChildSkillError domain);
::tl::expected<::rosa::behavior::StartChildSkillError, TransportFailure> decodeStartChildSkillError(
    ::rosa::behavior::grpc::StartChildSkillError wire);

// Maps `::rosa::behavior::detail::StartSkillExecutionError` onto its wire form, member by member.
::rosa::behavior::grpc::StartSkillExecutionError encodeStartSkillExecutionError(
    ::rosa::behavior::detail::StartSkillExecutionError domain);
::tl::expected<::rosa::behavior::detail::StartSkillExecutionError, TransportFailure> decodeStartSkillExecutionError(
    ::rosa::behavior::grpc::StartSkillExecutionError wire);

// Maps `::rosa::behavior::StartWorkflowError` onto its wire form, member by member.
::rosa::behavior::grpc::StartWorkflowError encodeStartWorkflowError(::rosa::behavior::StartWorkflowError domain);
::tl::expected<::rosa::behavior::StartWorkflowError, TransportFailure> decodeStartWorkflowError(
    ::rosa::behavior::grpc::StartWorkflowError wire);

// Maps `::rosa::TransportError` onto its wire form, member by member.
::rosa::behavior::grpc::TransportError encodeTransportError(::rosa::TransportError domain);
::tl::expected<::rosa::TransportError, TransportFailure> decodeTransportError(
    ::rosa::behavior::grpc::TransportError wire);

// Maps `::rosa::behavior::detail::UnregisterSkillsError` onto its wire form, member by member.
::rosa::behavior::grpc::UnregisterSkillsError encodeUnregisterSkillsError(
    ::rosa::behavior::detail::UnregisterSkillsError domain);
::tl::expected<::rosa::behavior::detail::UnregisterSkillsError, TransportFailure> decodeUnregisterSkillsError(
    ::rosa::behavior::grpc::UnregisterSkillsError wire);

// Maps `::rosa::behavior::UpdateWorkflowError` onto its wire form, member by member.
::rosa::behavior::grpc::UpdateWorkflowError encodeUpdateWorkflowError(::rosa::behavior::UpdateWorkflowError domain);
::tl::expected<::rosa::behavior::UpdateWorkflowError, TransportFailure> decodeUpdateWorkflowError(
    ::rosa::behavior::grpc::UpdateWorkflowError wire);

// Maps `::rosa::behavior::WorkflowChangeKind` onto its wire form, member by member.
::rosa::behavior::grpc::WorkflowChangeKind encodeWorkflowChangeKind(::rosa::behavior::WorkflowChangeKind domain);
::tl::expected<::rosa::behavior::WorkflowChangeKind, TransportFailure> decodeWorkflowChangeKind(
    ::rosa::behavior::grpc::WorkflowChangeKind wire);

// Maps `::rosa::behavior::WorkflowMode` onto its wire form, member by member.
::rosa::behavior::grpc::WorkflowMode encodeWorkflowMode(::rosa::behavior::WorkflowMode domain);
::tl::expected<::rosa::behavior::WorkflowMode, TransportFailure> decodeWorkflowMode(
    ::rosa::behavior::grpc::WorkflowMode wire);

// Maps `::rosa::behavior::WorkflowObservationError` onto its wire form, member by member.
::rosa::behavior::grpc::WorkflowObservationError encodeWorkflowObservationError(
    ::rosa::behavior::WorkflowObservationError domain);
::tl::expected<::rosa::behavior::WorkflowObservationError, TransportFailure> decodeWorkflowObservationError(
    ::rosa::behavior::grpc::WorkflowObservationError wire);

// Maps `::rosa::behavior::WorkflowSchedulingError` onto its wire form, member by member.
::rosa::behavior::grpc::WorkflowSchedulingError encodeWorkflowSchedulingError(
    ::rosa::behavior::WorkflowSchedulingError domain);
::tl::expected<::rosa::behavior::WorkflowSchedulingError, TransportFailure> decodeWorkflowSchedulingError(
    ::rosa::behavior::grpc::WorkflowSchedulingError wire);

// Maps `::rosa::behavior::WorkflowState` onto its wire form, member by member.
::rosa::behavior::grpc::WorkflowState encodeWorkflowState(::rosa::behavior::WorkflowState domain);
::tl::expected<::rosa::behavior::WorkflowState, TransportFailure> decodeWorkflowState(
    ::rosa::behavior::grpc::WorkflowState wire);

} // namespace detail
} // namespace rosa::behavior
