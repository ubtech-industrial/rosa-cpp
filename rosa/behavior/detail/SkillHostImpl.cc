#include "rosa/behavior/detail/SkillHostImpl.h"

#include <utility>

namespace rosa::behavior::detail {

SkillHostImpl::SkillHostImpl(
    SkillFactoryRegistry& factories, LocalSkillExecutionStore& store, SkillExecutionReporter& reporter,
    ChildSkillClient& childClient, std::function<std::string()> sessionProvider,
    std::function<bool(const std::string&)> sessionValidator,
    std::function<std::shared_ptr<SkillContext>(SkillExecution, std::shared_ptr<SkillContext>)> contextDecorator,
    std::function<void(const std::string&)> terminalReleaseCallback)
    : factories_(factories),
      store_(store),
      reporter_(reporter),
      childClient_(childClient),
      sessionProvider_(std::move(sessionProvider)),
      sessionValidator_(std::move(sessionValidator)),
      contextDecorator_(std::move(contextDecorator)),
      terminalReleaseCallback_(std::move(terminalReleaseCallback)),
      lifecycle_(store) {
}

bool SkillHostImpl::validSession(const std::string& sessionId) const {
    return sessionValidator_ && sessionValidator_(sessionId);
}

SkillHostImpl::StartError SkillHostImpl::startError(StartSkillExecutionError reason, std::string message) {
    return StartError{reason, 0, std::move(message)};
}

SkillHostImpl::ControlError SkillHostImpl::controlError(ControlSkillExecutionError reason, std::string message) {
    return ControlError{reason, 0, std::move(message)};
}

async::task<tl::expected<void, SkillHostImpl::StartError>> SkillHostImpl::startExecution(std::string sessionId,
                                                                                         SkillExecution execution) {
    if (!validSession(sessionId))
        return async::make_task(tl::expected<void, StartError>(
            tl::make_unexpected(StartError{SkillHostSessionError::kSkillHostSessionNotFound})));
    execution.skillRef.version = execution.skillRef.version.value_or(1);

    auto created = factories_.create(execution.skillRef);
    if (!created) {
        const auto message = created.error() == SkillFactoryCreateError::kNotHosted ? "SkillRef is not registered"
                             : created.error() == SkillFactoryCreateError::kMaximumInstancesReached
                                 ? "local maximumInstances reached"
                                 : "Skill factory failed";
        return async::make_task(tl::expected<void, StartError>(
            tl::make_unexpected(startError(created.error() == SkillFactoryCreateError::kMaximumInstancesReached
                                               ? StartSkillExecutionError::kSkillExecutionStartFailed
                                               : StartSkillExecutionError::kSkillNotHosted,
                                           message))));
    }

    auto skill = std::shared_ptr<Skill>(std::move(created->skill));
    auto baseContext = std::make_shared<SkillExecutionContextImpl>(execution, sessionProvider_, store_, reporter_,
                                                                   childClient_, terminalReleaseCallback_);
    std::shared_ptr<SkillContext> context = std::move(baseContext);
    if (contextDecorator_)
        context = contextDecorator_(execution, std::move(context));
    if (!context)
        return async::make_task(tl::expected<void, StartError>(tl::make_unexpected(
            startError(StartSkillExecutionError::kSkillExecutionStartFailed, "context factory failed"))));
    const auto inserted = store_.insert(execution, skill, context, std::move(created->lease));
    if (!inserted)
        return async::make_task(tl::expected<void, StartError>(tl::make_unexpected(
            startError(StartSkillExecutionError::kSkillExecutionAlreadyExists, "execution id already exists"))));

    const auto started = lifecycle_.start(execution.id, *context, execution.instruction);
    if (!started) {
        store_.erase(execution.id);
        const auto message = started.error() == SkillLifecycleError::kNotFound ? "local execution was not stored"
                             : started.error() == SkillLifecycleError::kInvalidState
                                 ? "local execution was in an invalid state"
                                 : "local lifecycle callback failed";
        return async::make_task(tl::expected<void, StartError>(
            tl::make_unexpected(startError(StartSkillExecutionError::kSkillExecutionStartFailed, message))));
    }
    return async::make_task(tl::expected<void, StartError>{});
}

async::task<tl::expected<void, rosa::Failure<RestoreSkillExecutionError, SkillHostSessionError, rosa::TransportError>>>
SkillHostImpl::restoreExecution(std::string sessionId, SkillExecution execution) {
    using RestoreError = rosa::Failure<RestoreSkillExecutionError, SkillHostSessionError, rosa::TransportError>;
    if (!validSession(sessionId))
        return async::make_task(tl::expected<void, RestoreError>(
            tl::make_unexpected(RestoreError{SkillHostSessionError::kSkillHostSessionNotFound})));
    if (!execution.checkpoint)
        return async::make_task(tl::expected<void, RestoreError>(tl::make_unexpected(RestoreError{
            RestoreSkillExecutionError::kSkillExecutionRestoreFailed, 0, "execution carries no checkpoint"})));
    execution.skillRef.version = execution.skillRef.version.value_or(1);

    auto created = factories_.create(execution.skillRef);
    if (!created) {
        if (created.error() == SkillFactoryCreateError::kMaximumInstancesReached)
            return async::make_task(tl::expected<void, RestoreError>(tl::make_unexpected(
                RestoreError{rosa::TransportError::kResourceExhausted, 0, "restore instance limit reached"})));
        const auto reason = created.error() == SkillFactoryCreateError::kNotHosted
                                ? RestoreSkillExecutionError::kSkillNotHosted
                                : RestoreSkillExecutionError::kSkillExecutionRestoreFailed;
        return async::make_task(
            tl::expected<void, RestoreError>(tl::make_unexpected(RestoreError{reason, 0, "Skill factory failed"})));
    }
    auto skill = std::shared_ptr<Skill>(std::move(created->skill));
    if (!skill->metadata().supportsRestore || !skill->metadata().supportsPause)
        return async::make_task(tl::expected<void, RestoreError>(
            tl::make_unexpected(RestoreError{RestoreSkillExecutionError::kSkillExecutionRestoreFailed, 0,
                                             "skill does not declare restore and pause support"})));
    auto baseContext = std::make_shared<SkillExecutionContextImpl>(execution, sessionProvider_, store_, reporter_,
                                                                   childClient_, terminalReleaseCallback_);
    std::shared_ptr<SkillContext> context = std::move(baseContext);
    if (contextDecorator_)
        context = contextDecorator_(execution, std::move(context));
    if (!context)
        return async::make_task(tl::expected<void, RestoreError>(tl::make_unexpected(
            RestoreError{RestoreSkillExecutionError::kSkillExecutionRestoreFailed, 0, "context factory failed"})));
    const auto inserted = store_.insert(execution, skill, context, std::move(created->lease));
    if (!inserted)
        return async::make_task(tl::expected<void, RestoreError>(tl::make_unexpected(
            RestoreError{RestoreSkillExecutionError::kSkillExecutionAlreadyExists, 0, "execution id already exists"})));

    auto checkpoint = execution.checkpoint;
    if (!checkpoint)
        return async::make_task(tl::expected<void, RestoreError>(tl::make_unexpected(RestoreError{
            RestoreSkillExecutionError::kSkillExecutionRestoreFailed, 0, "execution carries no checkpoint"})));
    const auto restored = lifecycle_.restore(execution.id, *context, execution.instruction, std::move(*checkpoint));
    if (!restored) {
        store_.erase(execution.id);
        return async::make_task(tl::expected<void, RestoreError>(tl::make_unexpected(
            RestoreError{RestoreSkillExecutionError::kSkillExecutionRestoreFailed, 0, "local restore hook failed"})));
    }
    return async::make_task(tl::expected<void, RestoreError>{});
}

async::task<tl::expected<std::chrono::duration<int64_t, std::nano>, SkillHostImpl::ControlError>>
SkillHostImpl::pauseExecution(std::string sessionId, std::string executionId) {
    if (!validSession(sessionId))
        return async::make_task(tl::expected<std::chrono::duration<int64_t, std::nano>, ControlError>(
            tl::make_unexpected(ControlError{SkillHostSessionError::kSkillHostSessionNotFound})));
    const auto result = lifecycle_.pause(executionId);
    if (!result)
        return async::make_task(tl::expected<std::chrono::duration<int64_t, std::nano>, ControlError>(
            tl::make_unexpected(controlError(result.error() == SkillLifecycleError::kNotFound
                                                 ? ControlSkillExecutionError::kSkillExecutionNotFound
                                                 : ControlSkillExecutionError::kInvalidSkillExecutionState))));
    return async::make_task(tl::expected<std::chrono::duration<int64_t, std::nano>, ControlError>(result.value()));
}

async::task<tl::expected<void, SkillHostImpl::ControlError>> SkillHostImpl::resumeExecution(std::string sessionId,
                                                                                            std::string executionId) {
    if (!validSession(sessionId))
        return async::make_task(tl::expected<void, ControlError>(
            tl::make_unexpected(ControlError{SkillHostSessionError::kSkillHostSessionNotFound})));
    const auto result = lifecycle_.resume(executionId);
    if (!result)
        return async::make_task(tl::expected<void, ControlError>(
            tl::make_unexpected(controlError(result.error() == SkillLifecycleError::kNotFound
                                                 ? ControlSkillExecutionError::kSkillExecutionNotFound
                                                 : ControlSkillExecutionError::kInvalidSkillExecutionState))));
    return async::make_task(tl::expected<void, ControlError>{});
}

async::task<tl::expected<std::chrono::duration<int64_t, std::nano>, SkillHostImpl::ControlError>>
SkillHostImpl::stopExecution(std::string sessionId, std::string executionId) {
    if (!validSession(sessionId))
        return async::make_task(tl::expected<std::chrono::duration<int64_t, std::nano>, ControlError>(
            tl::make_unexpected(ControlError{SkillHostSessionError::kSkillHostSessionNotFound})));
    const auto result = lifecycle_.stop(executionId);
    if (!result)
        return async::make_task(tl::expected<std::chrono::duration<int64_t, std::nano>, ControlError>(
            tl::make_unexpected(controlError(result.error() == SkillLifecycleError::kNotFound
                                                 ? ControlSkillExecutionError::kSkillExecutionNotFound
                                                 : ControlSkillExecutionError::kInvalidSkillExecutionState))));
    return async::make_task(tl::expected<std::chrono::duration<int64_t, std::nano>, ControlError>(result.value()));
}

async::task<tl::expected<void, SkillHostImpl::ControlError>> SkillHostImpl::notifyEStop(
    std::string sessionId, std::string executionId, rosa::behavior::EStopAction action) {
    if (!validSession(sessionId))
        return async::make_task(tl::expected<void, ControlError>(
            tl::make_unexpected(ControlError{SkillHostSessionError::kSkillHostSessionNotFound})));
    if (!store_.snapshot(executionId))
        return async::make_task(tl::expected<void, ControlError>(
            tl::make_unexpected(controlError(ControlSkillExecutionError::kSkillExecutionNotFound))));
    if (!eStopExecution(executionId, action == rosa::behavior::EStopAction::kPaused))
        return async::make_task(tl::expected<void, ControlError>(
            tl::make_unexpected(controlError(ControlSkillExecutionError::kSkillExecutionControlFailed,
                                             "EStop callback or Host state synchronization failed"))));
    return async::make_task(tl::expected<void, ControlError>{});
}

void SkillHostImpl::eStop(bool pausedOrStopped) noexcept {
    for (const auto& executionId : store_.executionIds())
        static_cast<void>(eStopExecution(executionId, pausedOrStopped));
}

bool SkillHostImpl::eStopExecution(const std::string& executionId, bool pausedOrStopped) noexcept {
    if (!lifecycle_.eStop(executionId, pausedOrStopped))
        return false;
    if (!pausedOrStopped && terminalReleaseCallback_) {
        try {
            terminalReleaseCallback_(executionId);
        } catch (...) {
            return false;
        }
    }
    return true;
}

bool SkillHostImpl::setEStopState(const std::string& executionId, SkillState state) noexcept {
    return lifecycle_.setEStopState(executionId, state);
}

} // namespace rosa::behavior::detail
