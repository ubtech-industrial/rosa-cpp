#include "rosa/behavior/detail/SkillExecutionContextImpl.h"

#include <exception>
#include <utility>

namespace rosa::behavior::detail {

SkillExecutionContextImpl::SkillExecutionContextImpl(SkillExecution execution,
                                                     std::function<std::string()> sessionProvider,
                                                     LocalSkillExecutionStore& store, SkillExecutionReporter& reporter,
                                                     ChildSkillClient& childClient,
                                                     std::function<void(const std::string&)> terminalReleaseCallback)
    : execution_(std::move(execution)),
      sessionProvider_(std::move(sessionProvider)),
      store_(store),
      reporter_(reporter),
      childClient_(childClient),
      terminalReleaseCallback_(std::move(terminalReleaseCallback)) {
}

bool SkillExecutionContextImpl::active(bool allowStopping) const {
    const auto record = store_.snapshot(execution_.id);
    return record && record->localState != LocalExecutionState::kTerminal &&
           record->localState != LocalExecutionState::kStopped &&
           (allowStopping || record->localState != LocalExecutionState::kStopping) && !record->terminalClaimed;
}

SkillExecutionContextImpl::ReportingError SkillExecutionContextImpl::localReportingError(SkillReportingError reason,
                                                                                         std::string message) {
    return ReportingError{reason, 0, std::move(message)};
}

SkillExecutionContextImpl::ChildError SkillExecutionContextImpl::localChildError(ChildSkillSchedulingError reason,
                                                                                 std::string message) {
    return ChildError{reason, 0, std::move(message)};
}

async::task<tl::expected<void, SkillExecutionContextImpl::ReportingError>> SkillExecutionContextImpl::reportProgress(
    JsonDocument progress) {
    if (!active())
        return async::make_task(tl::expected<void, ReportingError>(tl::make_unexpected(
            localReportingError(SkillReportingError::kSkillExecutionAlreadyTerminated, "execution is terminal"))));
    try {
        return reporter_.reportProgress(sessionProvider_(), execution_.id, std::move(progress));
    } catch (const std::exception& error) {
        return async::make_task(tl::expected<void, ReportingError>(
            tl::make_unexpected(ReportingError{rosa::TransportError::kInternal, 0, error.what()})));
    } catch (...) {
        return async::make_task(tl::expected<void, ReportingError>(
            tl::make_unexpected(ReportingError{rosa::TransportError::kInternal, 0, "reportProgress failed"})));
    }
}

async::task<tl::expected<void, SkillExecutionContextImpl::ReportingError>> SkillExecutionContextImpl::reportCheckpoint(
    JsonDocument checkpoint) {
    if (!active(true))
        return async::make_task(tl::expected<void, ReportingError>(tl::make_unexpected(
            localReportingError(SkillReportingError::kSkillExecutionAlreadyTerminated, "execution is terminal"))));
    try {
        return reporter_.reportCheckpoint(sessionProvider_(), execution_.id, std::move(checkpoint));
    } catch (const std::exception& error) {
        return async::make_task(tl::expected<void, ReportingError>(
            tl::make_unexpected(ReportingError{rosa::TransportError::kInternal, 0, error.what()})));
    } catch (...) {
        return async::make_task(tl::expected<void, ReportingError>(
            tl::make_unexpected(ReportingError{rosa::TransportError::kInternal, 0, "reportCheckpoint failed"})));
    }
}

async::task<tl::expected<void, SkillExecutionContextImpl::ReportingError>> SkillExecutionContextImpl::reportPaused() {
    if (!active())
        return async::make_task(tl::expected<void, ReportingError>(tl::make_unexpected(
            localReportingError(SkillReportingError::kSkillExecutionAlreadyTerminated, "execution is terminal"))));
    try {
        auto task = reporter_.reportPaused(sessionProvider_(), execution_.id);
        auto self = shared_from_this();
        return task.then([self](tl::expected<void, ReportingError> result) {
            if (result)
                static_cast<void>(
                    self->store_.setState(self->execution_.id, LocalExecutionState::kPaused, SkillState::kPaused));
            return result;
        });
    } catch (...) {
        return async::make_task(tl::expected<void, ReportingError>(
            tl::make_unexpected(ReportingError{rosa::TransportError::kInternal, 0, "reportPaused failed"})));
    }
}

async::task<tl::expected<void, SkillExecutionContextImpl::ReportingError>>
SkillExecutionContextImpl::reportResumeIntervention() {
    if (!active(true))
        return async::make_task(tl::expected<void, ReportingError>(tl::make_unexpected(
            localReportingError(SkillReportingError::kSkillExecutionAlreadyTerminated, "execution is terminal"))));
    try {
        return reporter_.reportResumeIntervention(sessionProvider_(), execution_.id);
    } catch (const std::exception& error) {
        return async::make_task(tl::expected<void, ReportingError>(
            tl::make_unexpected(ReportingError{rosa::TransportError::kInternal, 0, error.what()})));
    } catch (...) {
        return async::make_task(tl::expected<void, ReportingError>(tl::make_unexpected(
            ReportingError{rosa::TransportError::kInternal, 0, "reportResumeIntervention failed"})));
    }
}

async::task<tl::expected<void, SkillExecutionContextImpl::ReportingError>>
SkillExecutionContextImpl::clearResumeIntervention() {
    if (!active(true))
        return async::make_task(tl::expected<void, ReportingError>(tl::make_unexpected(
            localReportingError(SkillReportingError::kSkillExecutionAlreadyTerminated, "execution is terminal"))));
    try {
        return reporter_.clearResumeIntervention(sessionProvider_(), execution_.id);
    } catch (const std::exception& error) {
        return async::make_task(tl::expected<void, ReportingError>(
            tl::make_unexpected(ReportingError{rosa::TransportError::kInternal, 0, error.what()})));
    } catch (...) {
        return async::make_task(tl::expected<void, ReportingError>(
            tl::make_unexpected(ReportingError{rosa::TransportError::kInternal, 0, "clearResumeIntervention failed"})));
    }
}

template <typename Call>
async::task<tl::expected<void, SkillExecutionContextImpl::ReportingError>> SkillExecutionContextImpl::terminal(
    Call&& call, SkillState state, bool allowStopping) {
    const auto claim = store_.claimTerminal(execution_.id, LocalExecutionState::kStopping, allowStopping);
    if (!claim)
        return async::make_task(tl::expected<void, ReportingError>(tl::make_unexpected(localReportingError(
            SkillReportingError::kSkillExecutionAlreadyTerminated, "terminal state already claimed"))));
    async::task<tl::expected<void, ReportingError>> task;
    try {
        task = call();
    } catch (const std::exception& error) {
        store_.releaseTerminalClaim(execution_.id);
        return async::make_task(tl::expected<void, ReportingError>(
            tl::make_unexpected(ReportingError{rosa::TransportError::kInternal, 0, error.what()})));
    } catch (...) {
        store_.releaseTerminalClaim(execution_.id);
        return async::make_task(tl::expected<void, ReportingError>(
            tl::make_unexpected(ReportingError{rosa::TransportError::kInternal, 0, "terminal report failed"})));
    }
    auto self = shared_from_this();
    return task.then([self, state](tl::expected<void, ReportingError> result) {
        if (!result) {
            self->store_.releaseTerminalClaim(self->execution_.id);
            return result;
        }
        if (!self->store_.completeTerminal(self->execution_.id, state))
            return result;
        if (self->terminalReleaseCallback_)
            self->terminalReleaseCallback_(self->execution_.id);
        return result;
    });
}

async::task<tl::expected<void, SkillExecutionContextImpl::ReportingError>> SkillExecutionContextImpl::reportSucceeded(
    tl::optional<JsonDocument> result) {
    // 停止请求（kStopping）期间也接受成功/失败上报：子执行在 onStop() 里做“优雅收尾”
    // 时，动作可能在停止请求之后才自然完成或中止，这个结果不应该被丢弃。
    if (!active(true))
        return async::make_task(tl::expected<void, ReportingError>(tl::make_unexpected(
            localReportingError(SkillReportingError::kSkillExecutionAlreadyTerminated, "execution is terminal"))));
    return terminal(
        [this, result = std::move(result)]() mutable {
            return reporter_.reportSucceeded(sessionProvider_(), execution_.id, std::move(result));
        },
        SkillState::kSucceeded, true);
}

async::task<tl::expected<void, SkillExecutionContextImpl::ReportingError>> SkillExecutionContextImpl::reportFailed(
    JsonDocument failure) {
    // 与 succeed 同理：收尾阶段判定动作中止时要能带回原始错误码。
    if (!active(true))
        return async::make_task(tl::expected<void, ReportingError>(tl::make_unexpected(
            localReportingError(SkillReportingError::kSkillExecutionAlreadyTerminated, "execution is terminal"))));
    return terminal(
        [this, failure = std::move(failure)]() mutable {
            return reporter_.reportFailed(sessionProvider_(), execution_.id, std::move(failure));
        },
        SkillState::kFailed, true);
}

async::task<tl::expected<void, SkillExecutionContextImpl::ReportingError>> SkillExecutionContextImpl::reportStopped() {
    if (!active(true))
        return async::make_task(tl::expected<void, ReportingError>(tl::make_unexpected(
            localReportingError(SkillReportingError::kSkillExecutionAlreadyTerminated, "execution is terminal"))));
    return terminal([this] { return reporter_.reportStopped(sessionProvider_(), execution_.id); }, SkillState::kStopped,
                    true);
}

async::task<tl::expected<SkillExecution, rosa::Failure<StartChildSkillError, rosa::TransportError>>>
SkillExecutionContextImpl::startChild(SkillRef skillRef, tl::optional<JsonDocument> instruction) {
    if (!active())
        return async::make_task(tl::expected<SkillExecution, rosa::Failure<StartChildSkillError, rosa::TransportError>>(
            tl::make_unexpected(rosa::Failure<StartChildSkillError, rosa::TransportError>(
                StartChildSkillError::kSkillExecutionAlreadyTerminated))));
    try {
        return childClient_.startChild(sessionProvider_(), execution_.id, std::move(skillRef), std::move(instruction));
    } catch (...) {
        return async::make_task(tl::expected<SkillExecution, rosa::Failure<StartChildSkillError, rosa::TransportError>>(
            tl::make_unexpected(rosa::Failure<StartChildSkillError, rosa::TransportError>(
                rosa::TransportError::kInternal, 0, "startChild failed"))));
    }
}

template <typename Call>
async::task<tl::expected<void, SkillExecutionContextImpl::ChildError>> childControl(Call&& call) {
    try {
        return call();
    } catch (...) {
        return async::make_task(tl::expected<void, SkillExecutionContextImpl::ChildError>(tl::make_unexpected(
            SkillExecutionContextImpl::ChildError{rosa::TransportError::kInternal, 0, "child control failed"})));
    }
}

async::task<tl::expected<void, SkillExecutionContextImpl::ChildError>> SkillExecutionContextImpl::pauseChild(
    std::string childExecutionId) {
    if (!active())
        return async::make_task(tl::expected<void, ChildError>(tl::make_unexpected(
            localChildError(ChildSkillSchedulingError::kSkillExecutionAlreadyTerminated, "execution is terminal"))));
    return childControl([this, childExecutionId = std::move(childExecutionId)]() mutable {
        return childClient_.pauseChild(sessionProvider_(), execution_.id, std::move(childExecutionId));
    });
}

async::task<tl::expected<void, SkillExecutionContextImpl::ChildError>> SkillExecutionContextImpl::resumeChild(
    std::string childExecutionId) {
    if (!active())
        return async::make_task(tl::expected<void, ChildError>(tl::make_unexpected(
            localChildError(ChildSkillSchedulingError::kSkillExecutionAlreadyTerminated, "execution is terminal"))));
    return childControl([this, childExecutionId = std::move(childExecutionId)]() mutable {
        return childClient_.resumeChild(sessionProvider_(), execution_.id, std::move(childExecutionId));
    });
}

async::task<tl::expected<void, SkillExecutionContextImpl::ChildError>> SkillExecutionContextImpl::stopChild(
    std::string childExecutionId) {
    if (!active())
        return async::make_task(tl::expected<void, ChildError>(tl::make_unexpected(
            localChildError(ChildSkillSchedulingError::kSkillExecutionAlreadyTerminated, "execution is terminal"))));
    return childControl([this, childExecutionId = std::move(childExecutionId)]() mutable {
        return childClient_.stopChild(sessionProvider_(), execution_.id, std::move(childExecutionId));
    });
}

::rosa::StateView<::rosa::behavior::SkillStatus,
                  ::rosa::Issue<::rosa::behavior::ChildSkillObservationError, ::rosa::TransportError>>
SkillExecutionContextImpl::observeChildStatus(SkillExecutionId childExecutionId) const {
    if (!active())
        return {};
    return childClient_.observeChildStatus(sessionProvider_(), execution_.id, std::move(childExecutionId));
}

} // namespace rosa::behavior::detail
