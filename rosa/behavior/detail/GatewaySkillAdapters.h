#pragma once

#include "rosa/behavior/detail/SkillHostClients.h"
#include "rosa/behavior/detail/SkillHostGateway.h"

namespace rosa::behavior::detail {

class GatewaySkillExecutionReporter final : public SkillExecutionReporter {
   public:
    explicit GatewaySkillExecutionReporter(SkillHostGateway& gateway) : gateway_(gateway) {
    }

    async::task<tl::expected<void, ReportingError>> reportProgress(std::string sessionId, std::string executionId,
                                                                   JsonDocument progress) override;
    async::task<tl::expected<void, ReportingError>> reportCheckpoint(std::string sessionId, std::string executionId,
                                                                     JsonDocument checkpoint) override;
    async::task<tl::expected<void, ReportingError>> reportPaused(std::string sessionId, std::string executionId,
                                                                 SkillResumeReadiness readiness) override;
    async::task<tl::expected<void, ReportingError>> requireResumeIntervention(std::string sessionId,
                                                                              std::string executionId) override;
    async::task<tl::expected<void, ReportingError>> clearResumeIntervention(std::string sessionId,
                                                                            std::string executionId) override;
    async::task<tl::expected<void, ReportingError>> reportSucceeded(std::string sessionId, std::string executionId,
                                                                    tl::optional<JsonDocument> result) override;
    async::task<tl::expected<void, ReportingError>> reportFailed(std::string sessionId, std::string executionId,
                                                                 JsonDocument failure) override;
    async::task<tl::expected<void, ReportingError>> reportStopped(std::string sessionId,
                                                                  std::string executionId) override;

    async::task<tl::expected<void, ReportingError>> ackStart(std::string sessionId, std::string executionId) override;
    async::task<tl::expected<void, ReportingError>> ackRestore(std::string sessionId, std::string executionId,
                                                               SkillResumeReadiness readiness) override;
    async::task<tl::expected<void, ReportingError>> ackResume(std::string sessionId, std::string executionId) override;
    async::task<tl::expected<void, ReportingError>> ackEStop(std::string sessionId, std::string executionId,
                                                             tl::optional<SkillResumeReadiness> readiness) override;
    async::task<tl::expected<void, ReportingError>> reportHookFailed(std::string sessionId, std::string executionId,
                                                                     std::string diagnosticMessage) override;

   private:
    SkillHostGateway& gateway_;
};

class GatewayChildSkillClient final : public ChildSkillClient {
   public:
    explicit GatewayChildSkillClient(SkillHostGateway& gateway) : gateway_(gateway) {
    }

    async::task<tl::expected<SkillExecution, ChildError>> startChild(std::string sessionId,
                                                                     std::string parentExecutionId, SkillRef skillRef,
                                                                     tl::optional<JsonDocument> instruction) override;
    async::task<tl::expected<void, ChildError>> pauseChild(std::string sessionId, std::string parentExecutionId,
                                                           std::string childExecutionId,
                                                           SkillPauseBoundary boundary) override;
    async::task<tl::expected<void, ChildError>> resumeChild(std::string sessionId, std::string parentExecutionId,
                                                            std::string childExecutionId) override;
    async::task<tl::expected<SkillStopOutcome, ChildError>> stopChild(std::string sessionId,
                                                                      std::string parentExecutionId,
                                                                      std::string childExecutionId,
                                                                      SkillStopMode mode) override;
    ::rosa::StateView<::rosa::behavior::SkillExecutionStatus,
                      ::rosa::ErrorSet<::rosa::behavior::SkillExecutionError, ::rosa::remote::TransportError>>
    observeChildStatus(std::string sessionId, std::string parentExecutionId, std::string childExecutionId) override;

   private:
    SkillHostGateway& gateway_;
};

class GatewaySkillRegistrationClient final : public SkillRegistrationClient {
   public:
    explicit GatewaySkillRegistrationClient(SkillHostGateway& gateway) : gateway_(gateway) {
    }

    async::task<tl::expected<SkillHostSessionLease, OpenSessionError>> openSession(
        SkillHostId hostId, tl::optional<std::chrono::nanoseconds> staleTimeout) override;
    async::task<tl::expected<void, KeepAliveError>> keepAlive(SkillHostSessionId sessionId) override;
    async::task<tl::expected<void, RegisterSkillsError>> registerSkills(SkillHostSessionId sessionId,
                                                                        std::vector<SkillMetadata> skills) override;
    CommandStream observeCommands(SkillHostSessionId sessionId) const override;
    async::task<tl::expected<void, CloseSessionError>> closeSession(SkillHostSessionId sessionId) override;

   private:
    SkillHostGateway& gateway_;
};

} // namespace rosa::behavior::detail
