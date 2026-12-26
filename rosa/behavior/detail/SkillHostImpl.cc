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

tl::expected<void, LocalSkillHostFailure> SkillHostImpl::startExecution(std::string sessionId,
                                                                        SkillExecution execution) {
    if (!validSession(sessionId))
        return tl::make_unexpected(LocalSkillHostFailure{LocalSkillHostError::kInvalidSession, "session not found"});

    auto created = factories_.create(execution.skillRef);
    if (!created) {
        if (created.error() == SkillFactoryCreateError::kNotHosted)
            return tl::make_unexpected(
                LocalSkillHostFailure{LocalSkillHostError::kSkillNotHosted, "SkillRef is not registered"});
        if (created.error() == SkillFactoryCreateError::kMaximumInstancesReached)
            return tl::make_unexpected(LocalSkillHostFailure{LocalSkillHostError::kConcurrencyLimitReached,
                                                             "local maxConcurrentExecutions reached"});
        return tl::make_unexpected(LocalSkillHostFailure{LocalSkillHostError::kHookFailed, "Skill factory failed"});
    }

    auto skill = std::shared_ptr<Skill>(std::move(created->skill));
    auto baseContext = std::make_shared<SkillExecutionContextImpl>(execution, sessionProvider_, store_, reporter_,
                                                                   childClient_, terminalReleaseCallback_);
    std::shared_ptr<SkillContext> context = std::move(baseContext);
    if (contextDecorator_)
        context = contextDecorator_(execution, std::move(context));
    if (!context)
        return tl::make_unexpected(LocalSkillHostFailure{LocalSkillHostError::kHookFailed, "context factory failed"});

    const auto inserted = store_.insert(execution, skill, context, std::move(created->lease), false);
    if (!inserted)
        return tl::make_unexpected(
            LocalSkillHostFailure{LocalSkillHostError::kAlreadyExists, "execution id already exists"});

    const auto started = lifecycle_.start(execution.executionId, *context, execution.instruction);
    if (!started) {
        store_.erase(execution.executionId);
        const auto code =
            started.error().code == SkillLifecycleError::kNotFound       ? LocalSkillHostError::kExecutionNotFound
            : started.error().code == SkillLifecycleError::kInvalidState ? LocalSkillHostError::kInvalidState
                                                                         : LocalSkillHostError::kHookFailed;
        return tl::make_unexpected(LocalSkillHostFailure{code, started.error().message});
    }
    return {};
}

tl::expected<SkillResumeReadiness, LocalSkillHostFailure> SkillHostImpl::restoreExecution(std::string sessionId,
                                                                                          SkillExecution execution) {
    if (!validSession(sessionId))
        return tl::make_unexpected(LocalSkillHostFailure{LocalSkillHostError::kInvalidSession, "session not found"});
    if (!execution.checkpoint)
        return tl::make_unexpected(
            LocalSkillHostFailure{LocalSkillHostError::kHookFailed, "execution carries no checkpoint"});

    auto created = factories_.create(execution.skillRef);
    if (!created) {
        if (created.error() == SkillFactoryCreateError::kNotHosted)
            return tl::make_unexpected(
                LocalSkillHostFailure{LocalSkillHostError::kSkillNotHosted, "SkillRef is not registered"});
        if (created.error() == SkillFactoryCreateError::kMaximumInstancesReached)
            return tl::make_unexpected(LocalSkillHostFailure{LocalSkillHostError::kConcurrencyLimitReached,
                                                             "restore concurrency limit reached"});
        return tl::make_unexpected(LocalSkillHostFailure{LocalSkillHostError::kHookFailed, "Skill factory failed"});
    }

    auto skill = std::shared_ptr<Skill>(std::move(created->skill));
    if (!skill->metadata().supportsRestore || !skill->metadata().supportsPause)
        return tl::make_unexpected(LocalSkillHostFailure{LocalSkillHostError::kHookFailed,
                                                         "skill does not declare restore and pause support"});

    auto baseContext = std::make_shared<SkillExecutionContextImpl>(execution, sessionProvider_, store_, reporter_,
                                                                   childClient_, terminalReleaseCallback_);
    std::shared_ptr<SkillContext> context = std::move(baseContext);
    if (contextDecorator_)
        context = contextDecorator_(execution, std::move(context));
    if (!context)
        return tl::make_unexpected(LocalSkillHostFailure{LocalSkillHostError::kHookFailed, "context factory failed"});

    const auto inserted = store_.insert(execution, skill, context, std::move(created->lease), true);
    if (!inserted)
        return tl::make_unexpected(
            LocalSkillHostFailure{LocalSkillHostError::kAlreadyExists, "execution id already exists"});

    auto checkpoint = execution.checkpoint;
    const auto restored =
        lifecycle_.restore(execution.executionId, *context, execution.instruction, std::move(*checkpoint));
    if (!restored) {
        store_.erase(execution.executionId);
        const auto code =
            restored.error().code == SkillLifecycleError::kNotFound       ? LocalSkillHostError::kExecutionNotFound
            : restored.error().code == SkillLifecycleError::kInvalidState ? LocalSkillHostError::kInvalidState
                                                                          : LocalSkillHostError::kHookFailed;
        return tl::make_unexpected(LocalSkillHostFailure{code, restored.error().message});
    }
    return restored.value();
}

tl::expected<void, LocalSkillHostFailure> SkillHostImpl::pauseExecution(std::string sessionId, std::string executionId,
                                                                        SkillPauseBoundary boundary) {
    if (!validSession(sessionId))
        return tl::make_unexpected(LocalSkillHostFailure{LocalSkillHostError::kInvalidSession, "session not found"});
    const auto result = lifecycle_.pause(executionId, boundary);
    if (!result) {
        const auto code =
            result.error().code == SkillLifecycleError::kNotFound       ? LocalSkillHostError::kExecutionNotFound
            : result.error().code == SkillLifecycleError::kInvalidState ? LocalSkillHostError::kInvalidState
                                                                        : LocalSkillHostError::kHookFailed;
        return tl::make_unexpected(LocalSkillHostFailure{code, result.error().message});
    }
    return {};
}

tl::expected<void, LocalSkillHostFailure> SkillHostImpl::resumeExecution(std::string sessionId,
                                                                         std::string executionId) {
    if (!validSession(sessionId))
        return tl::make_unexpected(LocalSkillHostFailure{LocalSkillHostError::kInvalidSession, "session not found"});
    const auto result = lifecycle_.resume(executionId);
    if (!result) {
        const auto code =
            result.error().code == SkillLifecycleError::kNotFound       ? LocalSkillHostError::kExecutionNotFound
            : result.error().code == SkillLifecycleError::kInvalidState ? LocalSkillHostError::kInvalidState
                                                                        : LocalSkillHostError::kHookFailed;
        return tl::make_unexpected(LocalSkillHostFailure{code, result.error().message});
    }
    return {};
}

tl::expected<void, LocalSkillHostFailure> SkillHostImpl::stopExecution(std::string sessionId, std::string executionId,
                                                                       SkillStopMode mode) {
    if (!validSession(sessionId))
        return tl::make_unexpected(LocalSkillHostFailure{LocalSkillHostError::kInvalidSession, "session not found"});
    const auto result = lifecycle_.stop(executionId, mode);
    if (!result) {
        const auto code =
            result.error().code == SkillLifecycleError::kNotFound       ? LocalSkillHostError::kExecutionNotFound
            : result.error().code == SkillLifecycleError::kInvalidState ? LocalSkillHostError::kInvalidState
                                                                        : LocalSkillHostError::kHookFailed;
        return tl::make_unexpected(LocalSkillHostFailure{code, result.error().message});
    }
    return {};
}

tl::expected<tl::optional<SkillResumeReadiness>, LocalSkillHostFailure> SkillHostImpl::notifyEStop(
    std::string sessionId, std::string executionId, SkillEStopOutcome outcome) {
    if (!validSession(sessionId))
        return tl::make_unexpected(LocalSkillHostFailure{LocalSkillHostError::kInvalidSession, "session not found"});
    if (!store_.snapshot(executionId))
        return tl::make_unexpected(
            LocalSkillHostFailure{LocalSkillHostError::kExecutionNotFound, "execution not found"});
    return eStopExecution(executionId, outcome);
}

bool SkillHostImpl::abortExecution(const std::string& sessionId, const std::string& executionId) noexcept {
    if (!validSession(sessionId))
        return false;
    const bool erased = lifecycle_.abort(executionId);
    if (erased && terminalReleaseCallback_) {
        try {
            terminalReleaseCallback_(executionId);
        } catch (...) {
        }
    }
    return erased;
}

void SkillHostImpl::handleCommand(const SkillHostCommand& command) {
    const auto sessionId = sessionProvider_ ? sessionProvider_() : std::string{};
    if (sessionId.empty())
        return;

    auto reportFailedSafe = [&](const std::string& diagnostic) {
        try {
            static_cast<void>(reporter_.reportHookFailed(sessionId, command.executionId, diagnostic).get());
        } catch (...) {
        }
    };

    switch (command.kind) {
    case SkillHostCommandKind::kStart: {
        if (!command.execution) {
            reportFailedSafe("Start command missing execution payload");
            return;
        }
        const auto started = startExecution(sessionId, *command.execution);
        if (!started) {
            reportFailedSafe(started.error().message.empty() ? "onStart failed" : started.error().message);
            return;
        }
        try {
            static_cast<void>(reporter_.ackStart(sessionId, command.executionId).get());
        } catch (...) {
        }
        return;
    }
    case SkillHostCommandKind::kRestore: {
        if (!command.execution) {
            reportFailedSafe("Restore command missing execution payload");
            return;
        }
        const auto restored = restoreExecution(sessionId, *command.execution);
        if (!restored) {
            reportFailedSafe(restored.error().message.empty() ? "onRestore failed" : restored.error().message);
            return;
        }
        if (store_.snapshot(command.executionId)) {
            try {
                static_cast<void>(reporter_.ackRestore(sessionId, command.executionId, restored.value()).get());
            } catch (...) {
            }
        }
        return;
    }
    case SkillHostCommandKind::kPause: {
        const auto boundary = command.pauseBoundary.value_or(SkillPauseBoundary::kSafePoint);
        const auto paused = pauseExecution(sessionId, command.executionId, boundary);
        if (!paused && paused.error().code == LocalSkillHostError::kHookFailed)
            reportFailedSafe(paused.error().message.empty() ? "onPause failed" : paused.error().message);
        return;
    }
    case SkillHostCommandKind::kResume: {
        const auto resumed = resumeExecution(sessionId, command.executionId);
        if (!resumed) {
            if (resumed.error().code == LocalSkillHostError::kHookFailed)
                reportFailedSafe(resumed.error().message.empty() ? "onResume failed" : resumed.error().message);
            return;
        }
        try {
            static_cast<void>(reporter_.ackResume(sessionId, command.executionId).get());
        } catch (...) {
        }
        return;
    }
    case SkillHostCommandKind::kStop: {
        const auto mode = command.stopMode.value_or(SkillStopMode::kImmediate);
        const auto stopped = stopExecution(sessionId, command.executionId, mode);
        if (!stopped && stopped.error().code == LocalSkillHostError::kHookFailed)
            reportFailedSafe(stopped.error().message.empty() ? "onStop failed" : stopped.error().message);
        return;
    }
    case SkillHostCommandKind::kEStop: {
        const auto outcome = command.eStopOutcome.value_or(SkillEStopOutcome::kStopped);
        const auto result = notifyEStop(sessionId, command.executionId, outcome);
        if (!result) {
            if (outcome == SkillEStopOutcome::kPaused && result.error().code == LocalSkillHostError::kHookFailed) {
                reportFailedSafe(result.error().message.empty() ? "onEStop failed" : result.error().message);
            } else {
                try {
                    static_cast<void>(reporter_.ackEStop(sessionId, command.executionId, tl::nullopt).get());
                } catch (...) {
                }
            }
            return;
        }
        try {
            static_cast<void>(reporter_.ackEStop(sessionId, command.executionId, result.value()).get());
        } catch (...) {
        }
        return;
    }
    case SkillHostCommandKind::kAbort: {
        static_cast<void>(abortExecution(sessionId, command.executionId));
        return;
    }
    }
}

void SkillHostImpl::eStop(SkillEStopOutcome outcome) noexcept {
    for (const auto& executionId : store_.executionIds())
        static_cast<void>(eStopExecution(executionId, outcome));
}

tl::expected<tl::optional<SkillResumeReadiness>, LocalSkillHostFailure> SkillHostImpl::eStopExecution(
    const std::string& executionId, SkillEStopOutcome outcome) noexcept {
    auto result = lifecycle_.eStop(executionId, outcome);
    if (!result) {
        const auto code =
            result.error().code == SkillLifecycleError::kNotFound       ? LocalSkillHostError::kExecutionNotFound
            : result.error().code == SkillLifecycleError::kInvalidState ? LocalSkillHostError::kInvalidState
                                                                        : LocalSkillHostError::kHookFailed;
        return tl::make_unexpected(LocalSkillHostFailure{code, result.error().message});
    }
    if (outcome == SkillEStopOutcome::kStopped && terminalReleaseCallback_) {
        try {
            terminalReleaseCallback_(executionId);
        } catch (...) {
        }
    }
    return result.value();
}

bool SkillHostImpl::setEStopState(const std::string& executionId, SkillExecutionState state) noexcept {
    return lifecycle_.setEStopState(executionId, state);
}

} // namespace rosa::behavior::detail
