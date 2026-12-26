#pragma once

#include <rosa/ErrorHandling.h>
#include <rosa/EventStream.h>
#include <rosa/StateView.h>
#include <rosa/remote/TransportError.h>

#include <chrono>
#include <string>
#include <tl/expected.hpp>
#include <tl/optional.hpp>
#include <vector>

#include "rosa/behavior/Skill.h"
#include "rosa/behavior/detail/SkillHostGateway.h"

namespace rosa::behavior::detail {

class SkillExecutionReporter {
   public:
    using ReportingError = rosa::ErrorInfo<rosa::ErrorSet<SkillReportingError, rosa::remote::TransportError>>;

    virtual ~SkillExecutionReporter() = default;
    virtual async::task<tl::expected<void, ReportingError>> reportProgress(std::string sessionId,
                                                                           std::string executionId,
                                                                           JsonDocument progress) = 0;
    virtual async::task<tl::expected<void, ReportingError>> reportCheckpoint(std::string sessionId,
                                                                             std::string executionId,
                                                                             JsonDocument checkpoint) = 0;
    virtual async::task<tl::expected<void, ReportingError>> reportPaused(std::string sessionId, std::string executionId,
                                                                         SkillResumeReadiness readiness) = 0;
    virtual async::task<tl::expected<void, ReportingError>> requireResumeIntervention(std::string sessionId,
                                                                                      std::string executionId) = 0;
    virtual async::task<tl::expected<void, ReportingError>> clearResumeIntervention(std::string sessionId,
                                                                                    std::string executionId) = 0;
    virtual async::task<tl::expected<void, ReportingError>> reportSucceeded(std::string sessionId,
                                                                            std::string executionId,
                                                                            tl::optional<JsonDocument> result) = 0;
    virtual async::task<tl::expected<void, ReportingError>> reportFailed(std::string sessionId, std::string executionId,
                                                                         JsonDocument failure) = 0;
    virtual async::task<tl::expected<void, ReportingError>> reportStopped(std::string sessionId,
                                                                          std::string executionId) = 0;

    // Hook acknowledgment & failure callbacks used by SkillHostGateway command dispatch.
    // Default no-op implementations keep in-process local hosts simple when they do not use command streams.
    virtual async::task<tl::expected<void, ReportingError>> ackStart(std::string /* sessionId */,
                                                                     std::string /* executionId */) {
        return async::make_task(tl::expected<void, ReportingError>{});
    }
    virtual async::task<tl::expected<void, ReportingError>> ackRestore(std::string /* sessionId */,
                                                                       std::string /* executionId */,
                                                                       SkillResumeReadiness /* readiness */) {
        return async::make_task(tl::expected<void, ReportingError>{});
    }
    virtual async::task<tl::expected<void, ReportingError>> ackResume(std::string /* sessionId */,
                                                                      std::string /* executionId */) {
        return async::make_task(tl::expected<void, ReportingError>{});
    }
    virtual async::task<tl::expected<void, ReportingError>> ackEStop(
        std::string /* sessionId */, std::string /* executionId */,
        tl::optional<SkillResumeReadiness> /* readiness */) {
        return async::make_task(tl::expected<void, ReportingError>{});
    }
    virtual async::task<tl::expected<void, ReportingError>> reportHookFailed(std::string /* sessionId */,
                                                                             std::string /* executionId */,
                                                                             std::string /* diagnosticMessage */) {
        return async::make_task(tl::expected<void, ReportingError>{});
    }
};

class ChildSkillClient {
   public:
    using ChildError = rosa::ErrorInfo<rosa::ErrorSet<SkillExecutionError, rosa::remote::TransportError>>;

    virtual ~ChildSkillClient() = default;
    virtual async::task<tl::expected<SkillExecution, ChildError>> startChild(
        std::string sessionId, std::string parentExecutionId, SkillRef skillRef,
        tl::optional<JsonDocument> instruction) = 0;
    virtual async::task<tl::expected<void, ChildError>> pauseChild(std::string sessionId, std::string parentExecutionId,
                                                                   std::string childExecutionId,
                                                                   SkillPauseBoundary boundary) = 0;
    virtual async::task<tl::expected<void, ChildError>> resumeChild(std::string sessionId,
                                                                    std::string parentExecutionId,
                                                                    std::string childExecutionId) = 0;
    virtual async::task<tl::expected<SkillStopOutcome, ChildError>> stopChild(std::string sessionId,
                                                                              std::string parentExecutionId,
                                                                              std::string childExecutionId,
                                                                              SkillStopMode mode) = 0;
    virtual ::rosa::StateView<::rosa::behavior::SkillExecutionStatus,
                              ::rosa::ErrorSet<::rosa::behavior::SkillExecutionError, ::rosa::remote::TransportError>>
    observeChildStatus(std::string sessionId, std::string parentExecutionId, std::string childExecutionId) = 0;
};

class SkillRegistrationClient {
   public:
    using OpenSessionError = rosa::ErrorInfo<rosa::ErrorSet<SkillHostRegistrationError, rosa::remote::TransportError>>;
    using KeepAliveError = rosa::ErrorInfo<rosa::ErrorSet<SkillHostSessionError, rosa::remote::TransportError>>;
    using RegisterSkillsError = rosa::ErrorInfo<
        rosa::ErrorSet<SkillHostRegistrationError, SkillHostSessionError, rosa::remote::TransportError>>;
    using CloseSessionError = rosa::ErrorInfo<rosa::remote::TransportError>;
    using CommandStream =
        ::rosa::EventStream<SkillHostCommand, ::rosa::ErrorSet<SkillHostSessionError, ::rosa::remote::TransportError>>;

    virtual ~SkillRegistrationClient() = default;
    virtual async::task<tl::expected<SkillHostSessionLease, OpenSessionError>> openSession(
        SkillHostId hostId, tl::optional<std::chrono::nanoseconds> staleTimeout) = 0;
    virtual async::task<tl::expected<void, KeepAliveError>> keepAlive(SkillHostSessionId sessionId) = 0;
    virtual async::task<tl::expected<void, RegisterSkillsError>> registerSkills(SkillHostSessionId sessionId,
                                                                                std::vector<SkillMetadata> skills) = 0;
    virtual CommandStream observeCommands(SkillHostSessionId sessionId) const = 0;
    virtual async::task<tl::expected<void, CloseSessionError>> closeSession(SkillHostSessionId sessionId) = 0;
};

} // namespace rosa::behavior::detail
