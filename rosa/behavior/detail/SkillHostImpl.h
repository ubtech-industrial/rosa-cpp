#pragma once

#include <functional>
#include <memory>
#include <string>
#include <tl/expected.hpp>
#include <tl/optional.hpp>

#include "rosa/behavior/detail/LocalSkillExecutionStore.h"
#include "rosa/behavior/detail/SkillExecutionContextImpl.h"
#include "rosa/behavior/detail/SkillFactoryRegistry.h"
#include "rosa/behavior/detail/SkillHostGateway.h"
#include "rosa/behavior/detail/SkillLifecycleExecutor.h"

namespace rosa::behavior::detail {

enum class LocalSkillHostError {
    kInvalidSession = 0,
    kSkillNotHosted = 1,
    kConcurrencyLimitReached = 2,
    kAlreadyExists = 3,
    kExecutionNotFound = 4,
    kInvalidState = 5,
    kHookFailed = 6,
};

struct LocalSkillHostFailure {
    LocalSkillHostError code{LocalSkillHostError::kHookFailed};
    std::string message;
};

class SkillHostImpl final {
   public:
    SkillHostImpl(SkillFactoryRegistry& factories, LocalSkillExecutionStore& store, SkillExecutionReporter& reporter,
                  ChildSkillClient& childClient, std::function<std::string()> sessionProvider,
                  std::function<bool(const std::string&)> sessionValidator,
                  std::function<std::shared_ptr<SkillContext>(SkillExecution, std::shared_ptr<SkillContext>)>
                      contextDecorator = {},
                  std::function<void(const std::string&)> terminalReleaseCallback = {});

    tl::expected<void, LocalSkillHostFailure> startExecution(std::string sessionId, SkillExecution execution);
    tl::expected<SkillResumeReadiness, LocalSkillHostFailure> restoreExecution(std::string sessionId,
                                                                               SkillExecution execution);
    tl::expected<void, LocalSkillHostFailure> pauseExecution(std::string sessionId, std::string executionId,
                                                             SkillPauseBoundary boundary);
    tl::expected<void, LocalSkillHostFailure> resumeExecution(std::string sessionId, std::string executionId);
    tl::expected<void, LocalSkillHostFailure> stopExecution(std::string sessionId, std::string executionId,
                                                            SkillStopMode mode);
    tl::expected<tl::optional<SkillResumeReadiness>, LocalSkillHostFailure> notifyEStop(std::string sessionId,
                                                                                        std::string executionId,
                                                                                        SkillEStopOutcome outcome);
    bool abortExecution(const std::string& sessionId, const std::string& executionId) noexcept;

    // Dispatch one downward command received on SkillHostGateway::observeCommands
    // and send the matching ack* / reportHookFailed callback.
    void handleCommand(const SkillHostCommand& command);

    // Local safety entry points.
    void eStop(SkillEStopOutcome outcome = SkillEStopOutcome::kStopped) noexcept;
    tl::expected<tl::optional<SkillResumeReadiness>, LocalSkillHostFailure> eStopExecution(
        const std::string& executionId, SkillEStopOutcome outcome) noexcept;
    bool setEStopState(const std::string& executionId, SkillExecutionState state) noexcept;

   private:
    bool validSession(const std::string& sessionId) const;

    SkillFactoryRegistry& factories_;
    LocalSkillExecutionStore& store_;
    SkillExecutionReporter& reporter_;
    ChildSkillClient& childClient_;
    std::function<std::string()> sessionProvider_;
    std::function<bool(const std::string&)> sessionValidator_;
    std::function<std::shared_ptr<SkillContext>(SkillExecution, std::shared_ptr<SkillContext>)> contextDecorator_;
    std::function<void(const std::string&)> terminalReleaseCallback_;
    SkillLifecycleExecutor lifecycle_;
};

} // namespace rosa::behavior::detail
