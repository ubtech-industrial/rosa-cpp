#pragma once

#include "rosa/behavior/detail/SkillExecutionGateway.h"
#include "rosa/behavior/detail/SkillHostClients.h"

namespace rosa::behavior::detail {

class GatewaySkillExecutionReporter final : public SkillExecutionReporter {
   public:
    explicit GatewaySkillExecutionReporter(SkillExecutionGateway& gateway) : gateway_(gateway) {
    }

    async::task<tl::expected<void, rosa::Failure<SkillReportingError, rosa::TransportError>>> reportProgress(
        std::string sessionId, std::string executionId, JsonDocument progress) override;
    async::task<tl::expected<void, rosa::Failure<SkillReportingError, rosa::TransportError>>> reportCheckpoint(
        std::string sessionId, std::string executionId, JsonDocument checkpoint) override;
    async::task<tl::expected<void, rosa::Failure<SkillReportingError, rosa::TransportError>>> reportPaused(
        std::string sessionId, std::string executionId) override;
    async::task<tl::expected<void, rosa::Failure<SkillReportingError, rosa::TransportError>>> reportResumeIntervention(
        std::string sessionId, std::string executionId) override;
    async::task<tl::expected<void, rosa::Failure<SkillReportingError, rosa::TransportError>>> clearResumeIntervention(
        std::string sessionId, std::string executionId) override;
    async::task<tl::expected<void, rosa::Failure<SkillReportingError, rosa::TransportError>>> reportSucceeded(
        std::string sessionId, std::string executionId, tl::optional<JsonDocument> result) override;
    async::task<tl::expected<void, rosa::Failure<SkillReportingError, rosa::TransportError>>> reportFailed(
        std::string sessionId, std::string executionId, JsonDocument failure) override;
    async::task<tl::expected<void, rosa::Failure<SkillReportingError, rosa::TransportError>>> reportStopped(
        std::string sessionId, std::string executionId) override;

   private:
    SkillExecutionGateway& gateway_;
};

class GatewayChildSkillClient final : public ChildSkillClient {
   public:
    explicit GatewayChildSkillClient(SkillExecutionGateway& gateway) : gateway_(gateway) {
    }

    async::task<tl::expected<SkillExecution, rosa::Failure<StartChildSkillError, rosa::TransportError>>> startChild(
        std::string sessionId, std::string parentExecutionId, SkillRef skillRef,
        tl::optional<JsonDocument> instruction) override;
    async::task<tl::expected<void, rosa::Failure<ChildSkillSchedulingError, rosa::TransportError>>> pauseChild(
        std::string sessionId, std::string parentExecutionId, std::string childExecutionId) override;
    async::task<tl::expected<void, rosa::Failure<ChildSkillSchedulingError, rosa::TransportError>>> resumeChild(
        std::string sessionId, std::string parentExecutionId, std::string childExecutionId) override;
    async::task<tl::expected<void, rosa::Failure<ChildSkillSchedulingError, rosa::TransportError>>> stopChild(
        std::string sessionId, std::string parentExecutionId, std::string childExecutionId) override;
    ::rosa::StateView<::rosa::behavior::SkillStatus,
                      ::rosa::Issue<::rosa::behavior::ChildSkillObservationError, ::rosa::TransportError>>
    observeChildStatus(std::string sessionId, std::string parentExecutionId, std::string childExecutionId) override;

   private:
    SkillExecutionGateway& gateway_;
};

class GatewaySkillRegistrationClient final : public SkillRegistrationClient {
   public:
    explicit GatewaySkillRegistrationClient(SkillRegistry& registry) : registry_(registry) {
    }
    async::task<tl::expected<std::string, rosa::Failure<RegisterSkillsError, rosa::TransportError>>> registerSkills(
        std::string packageId, std::vector<SkillMetadata> skills) override;
    async::task<tl::expected<std::string, rosa::Failure<ResumeSkillHostSessionError, rosa::TransportError>>>
    resumeSession(std::string sessionId) override;
    async::task<tl::expected<void, rosa::Failure<UnregisterSkillsError, rosa::TransportError>>> unregister(
        std::string sessionId) override;

   private:
    SkillRegistry& registry_;
};

} // namespace rosa::behavior::detail
