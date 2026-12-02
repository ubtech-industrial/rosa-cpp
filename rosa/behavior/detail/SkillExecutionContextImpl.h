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

    async::task<tl::expected<void, rosa::Failure<SkillReportingError, rosa::TransportError>>> reportProgress(
        JsonDocument progress) override;
    async::task<tl::expected<void, rosa::Failure<SkillReportingError, rosa::TransportError>>> reportCheckpoint(
        JsonDocument checkpoint) override;
    async::task<tl::expected<void, rosa::Failure<SkillReportingError, rosa::TransportError>>> reportPaused() override;
    async::task<tl::expected<void, rosa::Failure<SkillReportingError, rosa::TransportError>>> reportResumeIntervention()
        override;
    async::task<tl::expected<void, rosa::Failure<SkillReportingError, rosa::TransportError>>> clearResumeIntervention()
        override;
    async::task<tl::expected<void, rosa::Failure<SkillReportingError, rosa::TransportError>>> reportSucceeded(
        tl::optional<JsonDocument> result) override;
    async::task<tl::expected<void, rosa::Failure<SkillReportingError, rosa::TransportError>>> reportFailed(
        JsonDocument failure) override;
    async::task<tl::expected<void, rosa::Failure<SkillReportingError, rosa::TransportError>>> reportStopped() override;

    async::task<tl::expected<SkillExecution, rosa::Failure<StartChildSkillError, rosa::TransportError>>> startChild(
        SkillRef skillRef, tl::optional<JsonDocument> instruction) override;
    async::task<tl::expected<void, rosa::Failure<ChildSkillSchedulingError, rosa::TransportError>>> pauseChild(
        std::string childExecutionId) override;
    async::task<tl::expected<void, rosa::Failure<ChildSkillSchedulingError, rosa::TransportError>>> resumeChild(
        std::string childExecutionId) override;
    async::task<tl::expected<void, rosa::Failure<ChildSkillSchedulingError, rosa::TransportError>>> stopChild(
        std::string childExecutionId) override;

    ::rosa::StateView<::rosa::behavior::SkillStatus,
                      ::rosa::Issue<::rosa::behavior::ChildSkillObservationError, ::rosa::TransportError>>
    observeChildStatus(SkillExecutionId childExecutionId) const override;

   public:
    using ReportingError = rosa::Failure<SkillReportingError, rosa::TransportError>;
    using ChildError = rosa::Failure<ChildSkillSchedulingError, rosa::TransportError>;

    bool active(bool allowStopping = false) const;
    static ReportingError localReportingError(SkillReportingError reason, std::string message);
    static ChildError localChildError(ChildSkillSchedulingError reason, std::string message);
    template <typename Call>
    async::task<tl::expected<void, ReportingError>> terminal(Call&& call, SkillState state, bool allowStopping = false);

    SkillExecution execution_;
    std::function<std::string()> sessionProvider_;
    LocalSkillExecutionStore& store_;
    SkillExecutionReporter& reporter_;
    ChildSkillClient& childClient_;
    std::function<void(const std::string&)> terminalReleaseCallback_;
};

} // namespace rosa::behavior::detail
