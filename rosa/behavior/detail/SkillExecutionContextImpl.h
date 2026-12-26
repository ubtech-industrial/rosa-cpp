#pragma once

#include <functional>
#include <memory>
#include <string>

#include "rosa/behavior/Skill.h"
#include "rosa/behavior/detail/LocalSkillExecutionStore.h"
#include "rosa/behavior/detail/SkillHostClients.h"

namespace rosa::behavior::detail {

class SkillExecutionContextImpl final : public ::rosa::behavior::SkillContext,
                                        public std::enable_shared_from_this<SkillExecutionContextImpl> {
   public:
    SkillExecutionContextImpl(SkillExecution execution, std::function<std::string()> sessionProvider,
                              LocalSkillExecutionStore& store, SkillExecutionReporter& reporter,
                              ChildSkillClient& childClient,
                              std::function<void(const std::string&)> terminalReleaseCallback = {});

    SkillExecution execution() const override {
        return execution_;
    }

    async::task<tl::expected<void, rosa::ErrorInfo<rosa::ErrorSet<SkillReportingError, rosa::remote::TransportError>>>>
    reportProgress(JsonDocument progress) override;
    async::task<tl::expected<void, rosa::ErrorInfo<rosa::ErrorSet<SkillReportingError, rosa::remote::TransportError>>>>
    reportCheckpoint(JsonDocument checkpoint) override;
    async::task<tl::expected<void, rosa::ErrorInfo<rosa::ErrorSet<SkillReportingError, rosa::remote::TransportError>>>>
    reportPaused(SkillResumeReadiness readiness) override;
    async::task<tl::expected<void, rosa::ErrorInfo<rosa::ErrorSet<SkillReportingError, rosa::remote::TransportError>>>>
    requireResumeIntervention() override;
    async::task<tl::expected<void, rosa::ErrorInfo<rosa::ErrorSet<SkillReportingError, rosa::remote::TransportError>>>>
    clearResumeIntervention() override;
    async::task<tl::expected<void, rosa::ErrorInfo<rosa::ErrorSet<SkillReportingError, rosa::remote::TransportError>>>>
    reportSucceeded(tl::optional<JsonDocument> result) override;
    async::task<tl::expected<void, rosa::ErrorInfo<rosa::ErrorSet<SkillReportingError, rosa::remote::TransportError>>>>
    reportFailed(JsonDocument failure) override;
    async::task<tl::expected<void, rosa::ErrorInfo<rosa::ErrorSet<SkillReportingError, rosa::remote::TransportError>>>>
    reportStopped() override;

    async::task<tl::expected<SkillExecution,
                             rosa::ErrorInfo<rosa::ErrorSet<SkillExecutionError, rosa::remote::TransportError>>>>
    startChild(SkillRef skillRef, tl::optional<JsonDocument> instruction) override;
    async::task<tl::expected<void, rosa::ErrorInfo<rosa::ErrorSet<SkillExecutionError, rosa::remote::TransportError>>>>
    pauseChild(SkillExecutionId childExecutionId, SkillPauseBoundary boundary) override;
    async::task<tl::expected<void, rosa::ErrorInfo<rosa::ErrorSet<SkillExecutionError, rosa::remote::TransportError>>>>
    resumeChild(SkillExecutionId childExecutionId) override;
    async::task<tl::expected<SkillStopOutcome,
                             rosa::ErrorInfo<rosa::ErrorSet<SkillExecutionError, rosa::remote::TransportError>>>>
    stopChild(SkillExecutionId childExecutionId, SkillStopMode mode) override;

    ::rosa::StateView<::rosa::behavior::SkillExecutionStatus,
                      ::rosa::ErrorSet<::rosa::behavior::SkillExecutionError, ::rosa::remote::TransportError>>
    observeChildStatus(SkillExecutionId childExecutionId) const override;

   public:
    using ReportingError = rosa::ErrorInfo<rosa::ErrorSet<SkillReportingError, rosa::remote::TransportError>>;
    using ChildError = rosa::ErrorInfo<rosa::ErrorSet<SkillExecutionError, rosa::remote::TransportError>>;

    bool active(bool allowStopping = false) const;
    static ReportingError localReportingError(SkillReportingError reason, std::string message);
    static ChildError localChildError(SkillExecutionError reason, std::string message);
    template <typename Call>
    async::task<tl::expected<void, ReportingError>> terminal(Call&& call, SkillExecutionState state,
                                                             bool allowStopping = false);

    SkillExecution execution_;
    std::function<std::string()> sessionProvider_;
    LocalSkillExecutionStore& store_;
    SkillExecutionReporter& reporter_;
    ChildSkillClient& childClient_;
    std::function<void(const std::string&)> terminalReleaseCallback_;
};

} // namespace rosa::behavior::detail
