#pragma once

#include <functional>
#include <memory>
#include <string>

#include "rosa/behavior/detail/LocalSkillExecutionStore.h"
#include "rosa/behavior/detail/SkillExecutionContextImpl.h"
#include "rosa/behavior/detail/SkillFactoryRegistry.h"
#include "rosa/behavior/detail/SkillHost.h"
#include "rosa/behavior/detail/SkillLifecycleExecutor.h"

namespace rosa::behavior::detail {

class SkillHostImpl final : public SkillHost {
   public:
    SkillHostImpl(SkillFactoryRegistry& factories, LocalSkillExecutionStore& store, SkillExecutionReporter& reporter,
                  ChildSkillClient& childClient, std::function<std::string()> sessionProvider,
                  std::function<bool(const std::string&)> sessionValidator,
                  std::function<std::shared_ptr<SkillContext>(SkillExecution, std::shared_ptr<SkillContext>)>
                      contextDecorator = {},
                  std::function<void(const std::string&)> terminalReleaseCallback = {});

    async::task<
        tl::expected<void, rosa::Failure<SkillHostSessionError, StartSkillExecutionError, rosa::TransportError>>>
    startExecution(std::string sessionId, SkillExecution execution) override;
    async::task<
        tl::expected<void, rosa::Failure<RestoreSkillExecutionError, SkillHostSessionError, rosa::TransportError>>>
    restoreExecution(std::string sessionId, SkillExecution execution) override;
    async::task<tl::expected<std::chrono::duration<int64_t, std::nano>,
                             rosa::Failure<ControlSkillExecutionError, SkillHostSessionError, rosa::TransportError>>>
    pauseExecution(std::string sessionId, std::string executionId) override;
    async::task<
        tl::expected<void, rosa::Failure<ControlSkillExecutionError, SkillHostSessionError, rosa::TransportError>>>
    resumeExecution(std::string sessionId, std::string executionId) override;
    async::task<tl::expected<std::chrono::duration<int64_t, std::nano>,
                             rosa::Failure<ControlSkillExecutionError, SkillHostSessionError, rosa::TransportError>>>
    stopExecution(std::string sessionId, std::string executionId) override;
    async::task<
        tl::expected<void, rosa::Failure<ControlSkillExecutionError, SkillHostSessionError, rosa::TransportError>>>
    notifyEStop(std::string sessionId, std::string executionId, rosa::behavior::EStopAction action) override;

    // Local safety entry point.  It is intentionally not part of the
    // generated remote SkillHost contract.
    void eStop(bool pausedOrStopped = false) noexcept;
    bool eStopExecution(const std::string& executionId, bool pausedOrStopped) noexcept;
    bool setEStopState(const std::string& executionId, SkillState state) noexcept;

   private:
    using StartError = rosa::Failure<SkillHostSessionError, StartSkillExecutionError, rosa::TransportError>;
    using ControlError = rosa::Failure<ControlSkillExecutionError, SkillHostSessionError, rosa::TransportError>;

    bool validSession(const std::string& sessionId) const;
    static StartError startError(StartSkillExecutionError reason, std::string message = {});
    static ControlError controlError(ControlSkillExecutionError reason, std::string message = {});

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
