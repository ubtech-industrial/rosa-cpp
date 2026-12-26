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
    const auto record = store_.snapshot(execution_.executionId);
    return record && record->localState != LocalExecutionState::kTerminal &&
           record->localState != LocalExecutionState::kStopped &&
           (allowStopping || record->localState != LocalExecutionState::kStopping) && !record->terminalClaimed;
}

SkillExecutionContextImpl::ReportingError SkillExecutionContextImpl::localReportingError(SkillReportingError reason,
                                                                                         std::string message) {
    return ReportingError{reason, 0, std::move(message)};
}

SkillExecutionContextImpl::ChildError SkillExecutionContextImpl::localChildError(SkillExecutionError reason,
                                                                                 std::string message) {
    return ChildError{reason, 0, std::move(message)};
}

async::task<tl::expected<void, SkillExecutionContextImpl::ReportingError>> SkillExecutionContextImpl::reportProgress(
    JsonDocument progress) {
    if (!active(true))
        return async::make_task(tl::expected<void, ReportingError>(
            tl::make_unexpected(localReportingError(SkillReportingError::kAlreadyTerminal, "execution is terminal"))));
    try {
        return reporter_.reportProgress(sessionProvider_(), execution_.executionId, std::move(progress));
    } catch (const std::exception& error) {
        return async::make_task(tl::expected<void, ReportingError>(
            tl::make_unexpected(ReportingError{rosa::remote::TransportError::kPeerFault, 0, error.what()})));
    } catch (...) {
        return async::make_task(tl::expected<void, ReportingError>(
            tl::make_unexpected(ReportingError{rosa::remote::TransportError::kPeerFault, 0, "reportProgress failed"})));
    }
}

async::task<tl::expected<void, SkillExecutionContextImpl::ReportingError>> SkillExecutionContextImpl::reportCheckpoint(
    JsonDocument checkpoint) {
    if (!active(true))
        return async::make_task(tl::expected<void, ReportingError>(
            tl::make_unexpected(localReportingError(SkillReportingError::kAlreadyTerminal, "execution is terminal"))));
    try {
        return reporter_.reportCheckpoint(sessionProvider_(), execution_.executionId, std::move(checkpoint));
    } catch (const std::exception& error) {
        return async::make_task(tl::expected<void, ReportingError>(
            tl::make_unexpected(ReportingError{rosa::remote::TransportError::kPeerFault, 0, error.what()})));
    } catch (...) {
        return async::make_task(tl::expected<void, ReportingError>(tl::make_unexpected(
            ReportingError{rosa::remote::TransportError::kPeerFault, 0, "reportCheckpoint failed"})));
    }
}

async::task<tl::expected<void, SkillExecutionContextImpl::ReportingError>> SkillExecutionContextImpl::reportPaused(
    SkillResumeReadiness readiness) {
    if (!active(true))
        return async::make_task(tl::expected<void, ReportingError>(
            tl::make_unexpected(localReportingError(SkillReportingError::kAlreadyTerminal, "execution is terminal"))));
    try {
        auto task = reporter_.reportPaused(sessionProvider_(), execution_.executionId, readiness);
        auto self = shared_from_this();
        return task.then([self](tl::expected<void, ReportingError> result) {
            if (result)
                static_cast<void>(self->store_.setState(self->execution_.executionId, LocalExecutionState::kPaused,
                                                        SkillExecutionState::kPaused));
            return result;
        });
    } catch (...) {
        return async::make_task(tl::expected<void, ReportingError>(
            tl::make_unexpected(ReportingError{rosa::remote::TransportError::kPeerFault, 0, "reportPaused failed"})));
    }
}

async::task<tl::expected<void, SkillExecutionContextImpl::ReportingError>>
SkillExecutionContextImpl::requireResumeIntervention() {
    if (!active(true))
        return async::make_task(tl::expected<void, ReportingError>(
            tl::make_unexpected(localReportingError(SkillReportingError::kAlreadyTerminal, "execution is terminal"))));
    try {
        return reporter_.requireResumeIntervention(sessionProvider_(), execution_.executionId);
    } catch (const std::exception& error) {
        return async::make_task(tl::expected<void, ReportingError>(
            tl::make_unexpected(ReportingError{rosa::remote::TransportError::kPeerFault, 0, error.what()})));
    } catch (...) {
        return async::make_task(tl::expected<void, ReportingError>(tl::make_unexpected(
            ReportingError{rosa::remote::TransportError::kPeerFault, 0, "requireResumeIntervention failed"})));
    }
}

async::task<tl::expected<void, SkillExecutionContextImpl::ReportingError>>
SkillExecutionContextImpl::clearResumeIntervention() {
    if (!active(true))
        return async::make_task(tl::expected<void, ReportingError>(
            tl::make_unexpected(localReportingError(SkillReportingError::kAlreadyTerminal, "execution is terminal"))));
    try {
        return reporter_.clearResumeIntervention(sessionProvider_(), execution_.executionId);
    } catch (const std::exception& error) {
        return async::make_task(tl::expected<void, ReportingError>(
            tl::make_unexpected(ReportingError{rosa::remote::TransportError::kPeerFault, 0, error.what()})));
    } catch (...) {
        return async::make_task(tl::expected<void, ReportingError>(tl::make_unexpected(
            ReportingError{rosa::remote::TransportError::kPeerFault, 0, "clearResumeIntervention failed"})));
    }
}

template <typename Call>
async::task<tl::expected<void, SkillExecutionContextImpl::ReportingError>> SkillExecutionContextImpl::terminal(
    Call&& call, SkillExecutionState state, bool allowStopping) {
    const auto claim = store_.claimTerminal(execution_.executionId, LocalExecutionState::kStopping, allowStopping);
    if (!claim)
        return async::make_task(tl::expected<void, ReportingError>(tl::make_unexpected(
            localReportingError(SkillReportingError::kAlreadyTerminal, "terminal state already claimed"))));
    async::task<tl::expected<void, ReportingError>> task;
    try {
        task = call();
    } catch (const std::exception& error) {
        store_.releaseTerminalClaim(execution_.executionId);
        return async::make_task(tl::expected<void, ReportingError>(
            tl::make_unexpected(ReportingError{rosa::remote::TransportError::kPeerFault, 0, error.what()})));
    } catch (...) {
        store_.releaseTerminalClaim(execution_.executionId);
        return async::make_task(tl::expected<void, ReportingError>(tl::make_unexpected(
            ReportingError{rosa::remote::TransportError::kPeerFault, 0, "terminal report failed"})));
    }
    auto self = shared_from_this();
    return task.then([self, state](tl::expected<void, ReportingError> result) {
        if (!result) {
            self->store_.releaseTerminalClaim(self->execution_.executionId);
            return result;
        }
        if (!self->store_.completeTerminal(self->execution_.executionId, state))
            return result;
        if (self->terminalReleaseCallback_)
            self->terminalReleaseCallback_(self->execution_.executionId);
        return result;
    });
}

async::task<tl::expected<void, SkillExecutionContextImpl::ReportingError>> SkillExecutionContextImpl::reportSucceeded(
    tl::optional<JsonDocument> result) {
    if (!active(true))
        return async::make_task(tl::expected<void, ReportingError>(
            tl::make_unexpected(localReportingError(SkillReportingError::kAlreadyTerminal, "execution is terminal"))));
    return terminal(
        [this, result = std::move(result)]() mutable {
            return reporter_.reportSucceeded(sessionProvider_(), execution_.executionId, std::move(result));
        },
        SkillExecutionState::kSucceeded, true);
}

async::task<tl::expected<void, SkillExecutionContextImpl::ReportingError>> SkillExecutionContextImpl::reportFailed(
    JsonDocument failure) {
    if (!active(true))
        return async::make_task(tl::expected<void, ReportingError>(
            tl::make_unexpected(localReportingError(SkillReportingError::kAlreadyTerminal, "execution is terminal"))));
    return terminal(
        [this, failure = std::move(failure)]() mutable {
            return reporter_.reportFailed(sessionProvider_(), execution_.executionId, std::move(failure));
        },
        SkillExecutionState::kFailed, true);
}

async::task<tl::expected<void, SkillExecutionContextImpl::ReportingError>> SkillExecutionContextImpl::reportStopped() {
    if (!active(true))
        return async::make_task(tl::expected<void, ReportingError>(
            tl::make_unexpected(localReportingError(SkillReportingError::kAlreadyTerminal, "execution is terminal"))));
    return terminal([this] { return reporter_.reportStopped(sessionProvider_(), execution_.executionId); },
                    SkillExecutionState::kStopped, true);
}

async::task<tl::expected<SkillExecution, SkillExecutionContextImpl::ChildError>> SkillExecutionContextImpl::startChild(
    SkillRef skillRef, tl::optional<JsonDocument> instruction) {
    if (!active(true))
        return async::make_task(tl::expected<SkillExecution, ChildError>(
            tl::make_unexpected(localChildError(SkillExecutionError::kAlreadyTerminal, "execution is terminal"))));
    try {
        return childClient_.startChild(sessionProvider_(), execution_.executionId, std::move(skillRef),
                                       std::move(instruction));
    } catch (...) {
        return async::make_task(tl::expected<SkillExecution, ChildError>(
            tl::make_unexpected(ChildError{rosa::remote::TransportError::kPeerFault, 0, "startChild failed"})));
    }
}

template <typename Result, typename Call>
async::task<tl::expected<Result, SkillExecutionContextImpl::ChildError>> childControl(Call&& call) {
    try {
        return call();
    } catch (...) {
        return async::make_task(tl::expected<Result, SkillExecutionContextImpl::ChildError>(
            tl::make_unexpected(SkillExecutionContextImpl::ChildError{rosa::remote::TransportError::kPeerFault, 0,
                                                                      "child control failed"})));
    }
}

async::task<tl::expected<void, SkillExecutionContextImpl::ChildError>> SkillExecutionContextImpl::pauseChild(
    SkillExecutionId childExecutionId, SkillPauseBoundary boundary) {
    if (!active(true))
        return async::make_task(tl::expected<void, ChildError>(
            tl::make_unexpected(localChildError(SkillExecutionError::kAlreadyTerminal, "execution is terminal"))));
    return childControl<void>([this, childExecutionId = std::move(childExecutionId), boundary]() mutable {
        return childClient_.pauseChild(sessionProvider_(), execution_.executionId, std::move(childExecutionId),
                                       boundary);
    });
}

async::task<tl::expected<void, SkillExecutionContextImpl::ChildError>> SkillExecutionContextImpl::resumeChild(
    SkillExecutionId childExecutionId) {
    if (!active(true))
        return async::make_task(tl::expected<void, ChildError>(
            tl::make_unexpected(localChildError(SkillExecutionError::kAlreadyTerminal, "execution is terminal"))));
    return childControl<void>([this, childExecutionId = std::move(childExecutionId)]() mutable {
        return childClient_.resumeChild(sessionProvider_(), execution_.executionId, std::move(childExecutionId));
    });
}

async::task<tl::expected<SkillStopOutcome, SkillExecutionContextImpl::ChildError>> SkillExecutionContextImpl::stopChild(
    SkillExecutionId childExecutionId, SkillStopMode mode) {
    if (!active(true))
        return async::make_task(tl::expected<SkillStopOutcome, ChildError>(
            tl::make_unexpected(localChildError(SkillExecutionError::kAlreadyTerminal, "execution is terminal"))));
    return childControl<SkillStopOutcome>([this, childExecutionId = std::move(childExecutionId), mode]() mutable {
        return childClient_.stopChild(sessionProvider_(), execution_.executionId, std::move(childExecutionId), mode);
    });
}

::rosa::StateView<::rosa::behavior::SkillExecutionStatus,
                  ::rosa::ErrorSet<::rosa::behavior::SkillExecutionError, ::rosa::remote::TransportError>>
SkillExecutionContextImpl::observeChildStatus(SkillExecutionId childExecutionId) const {
    if (!active(true))
        return {};
    return childClient_.observeChildStatus(sessionProvider_(), execution_.executionId, std::move(childExecutionId));
}

} // namespace rosa::behavior::detail
