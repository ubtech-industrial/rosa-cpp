#pragma once

#include <string>

#include "rosa/behavior/Skill.h"
#include "rosa/behavior/detail/SkillExecutionGateway.h"
#include "rosa/behavior/detail/SkillRegistry.h"

namespace rosa::behavior::detail {

class SkillExecutionReporter {
   public:
    virtual ~SkillExecutionReporter() = default;
    virtual async::task<tl::expected<void, rosa::Failure<SkillReportingError, rosa::TransportError>>> reportProgress(
        std::string sessionId, std::string executionId, JsonDocument progress) = 0;
    virtual async::task<tl::expected<void, rosa::Failure<SkillReportingError, rosa::TransportError>>> reportCheckpoint(
        std::string sessionId, std::string executionId, JsonDocument checkpoint) = 0;
    virtual async::task<tl::expected<void, rosa::Failure<SkillReportingError, rosa::TransportError>>> reportPaused(
        std::string sessionId, std::string executionId) = 0;
    virtual async::task<tl::expected<void, rosa::Failure<SkillReportingError, rosa::TransportError>>>
    reportResumeIntervention(std::string sessionId, std::string executionId) = 0;
    virtual async::task<tl::expected<void, rosa::Failure<SkillReportingError, rosa::TransportError>>>
    clearResumeIntervention(std::string sessionId, std::string executionId) = 0;
    virtual async::task<tl::expected<void, rosa::Failure<SkillReportingError, rosa::TransportError>>> reportSucceeded(
        std::string sessionId, std::string executionId, tl::optional<JsonDocument> result) = 0;
    virtual async::task<tl::expected<void, rosa::Failure<SkillReportingError, rosa::TransportError>>> reportFailed(
        std::string sessionId, std::string executionId, JsonDocument failure) = 0;
    virtual async::task<tl::expected<void, rosa::Failure<SkillReportingError, rosa::TransportError>>> reportStopped(
        std::string sessionId, std::string executionId) = 0;
};

class ChildSkillClient {
   public:
    virtual ~ChildSkillClient() = default;
    virtual async::task<tl::expected<SkillExecution, rosa::Failure<StartChildSkillError, rosa::TransportError>>>
    startChild(std::string sessionId, std::string parentExecutionId, SkillRef skillRef,
               tl::optional<JsonDocument> instruction) = 0;
    virtual async::task<tl::expected<void, rosa::Failure<ChildSkillSchedulingError, rosa::TransportError>>> pauseChild(
        std::string sessionId, std::string parentExecutionId, std::string childExecutionId) = 0;
    virtual async::task<tl::expected<void, rosa::Failure<ChildSkillSchedulingError, rosa::TransportError>>> resumeChild(
        std::string sessionId, std::string parentExecutionId, std::string childExecutionId) = 0;
    virtual async::task<tl::expected<void, rosa::Failure<ChildSkillSchedulingError, rosa::TransportError>>> stopChild(
        std::string sessionId, std::string parentExecutionId, std::string childExecutionId) = 0;
    virtual ::rosa::StateView<::rosa::behavior::SkillStatus,
                              ::rosa::Issue<::rosa::behavior::ChildSkillObservationError, ::rosa::TransportError>>
    observeChildStatus(std::string sessionId, std::string parentExecutionId, std::string childExecutionId) = 0;
};

class SkillRegistrationClient {
   public:
    virtual ~SkillRegistrationClient() = default;
    virtual async::task<tl::expected<std::string, rosa::Failure<RegisterSkillsError, rosa::TransportError>>>
    registerSkills(std::string packageId, std::vector<SkillMetadata> skills) = 0;
    virtual async::task<tl::expected<std::string, rosa::Failure<ResumeSkillHostSessionError, rosa::TransportError>>>
    resumeSession(std::string sessionId) = 0;
    virtual async::task<tl::expected<void, rosa::Failure<UnregisterSkillsError, rosa::TransportError>>> unregister(
        std::string sessionId) = 0;
};

} // namespace rosa::behavior::detail
