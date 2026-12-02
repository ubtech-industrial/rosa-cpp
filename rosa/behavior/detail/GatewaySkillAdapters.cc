#include "rosa/behavior/detail/GatewaySkillAdapters.h"

#include <rosa/StateCell.h>

#include <type_traits>
#include <utility>

namespace rosa::behavior::detail {
namespace {

using ReportingError = rosa::Failure<SkillReportingError, rosa::TransportError>;
using ChildError = rosa::Failure<ChildSkillSchedulingError, rosa::TransportError>;
using StartChildError = rosa::Failure<StartChildSkillError, rosa::TransportError>;

ReportingError mapReporting(
    const rosa::Failure<SkillHostSessionError, SkillReportingError, rosa::TransportError>& error) {
    return error.visit([&error](const auto& reason) -> ReportingError {
        using Reason = std::decay_t<decltype(reason)>;
        if constexpr (std::is_same_v<Reason, SkillReportingError>) {
            return ReportingError{reason, error.code(), error.message()};
        } else if constexpr (std::is_same_v<Reason, SkillHostSessionError>) {
            return ReportingError{rosa::TransportError::kUnauthenticated, 0, "Skill Host session is not valid"};
        } else {
            return ReportingError{reason, error.code(), error.message()};
        }
    });
}

ChildError mapChild(
    const rosa::Failure<ChildSkillSchedulingError, SkillHostSessionError, rosa::TransportError>& error) {
    return error.visit([&error](const auto& reason) -> ChildError {
        using Reason = std::decay_t<decltype(reason)>;
        if constexpr (std::is_same_v<Reason, ChildSkillSchedulingError>) {
            return ChildError{reason, error.code(), error.message()};
        } else if constexpr (std::is_same_v<Reason, SkillHostSessionError>) {
            return ChildError{rosa::TransportError::kUnauthenticated, 0, "Skill Host session is not valid"};
        } else {
            return ChildError{reason};
        }
    });
}

StartChildError mapStartChild(
    const rosa::Failure<SkillHostSessionError, StartChildSkillError, rosa::TransportError>& error) {
    return error.visit([&error](const auto& reason) -> StartChildError {
        using Reason = std::decay_t<decltype(reason)>;
        if constexpr (std::is_same_v<Reason, StartChildSkillError>) {
            return StartChildError{reason, error.code(), error.message()};
        } else if constexpr (std::is_same_v<Reason, SkillHostSessionError>) {
            return StartChildError{rosa::TransportError::kUnauthenticated, 0, "Skill Host session is not valid"};
        } else {
            return StartChildError{reason};
        }
    });
}

template <typename Source, typename Public, typename Map>
async::task<tl::expected<void, Public>> mapVoid(async::task<Source> source, Map map) {
    return source.then([map = std::move(map)](async::task<Source> completed) mutable {
        if (completed.canceled())
            return async::make_task(tl::expected<void, Public>(
                tl::make_unexpected(Public{rosa::TransportError::kInternal, 0, "Gateway task failed"})));
        return completed.then([map = std::move(map)](Source result) mutable {
            if (result)
                return tl::expected<void, Public>{};
            return tl::expected<void, Public>(tl::make_unexpected(map(result.error())));
        });
    });
}

} // namespace

async::task<tl::expected<void, ReportingError>> GatewaySkillExecutionReporter::reportProgress(std::string sessionId,
                                                                                              std::string executionId,
                                                                                              JsonDocument progress) {
    return mapVoid<tl::expected<void, rosa::Failure<SkillHostSessionError, SkillReportingError, rosa::TransportError>>,
                   ReportingError>(
        gateway_.reportProgress(std::move(sessionId), std::move(executionId), std::move(progress)), mapReporting);
}

async::task<tl::expected<void, ReportingError>> GatewaySkillExecutionReporter::reportCheckpoint(
    std::string sessionId, std::string executionId, JsonDocument checkpoint) {
    return mapVoid<tl::expected<void, rosa::Failure<SkillHostSessionError, SkillReportingError, rosa::TransportError>>,
                   ReportingError>(
        gateway_.reportCheckpoint(std::move(sessionId), std::move(executionId), std::move(checkpoint)), mapReporting);
}

async::task<tl::expected<void, ReportingError>> GatewaySkillExecutionReporter::reportPaused(std::string sessionId,
                                                                                            std::string executionId) {
    return mapVoid<tl::expected<void, rosa::Failure<SkillHostSessionError, SkillReportingError, rosa::TransportError>>,
                   ReportingError>(gateway_.reportPaused(std::move(sessionId), std::move(executionId)), mapReporting);
}

async::task<tl::expected<void, ReportingError>> GatewaySkillExecutionReporter::reportResumeIntervention(
    std::string sessionId, std::string executionId) {
    return mapVoid<tl::expected<void, rosa::Failure<SkillHostSessionError, SkillReportingError, rosa::TransportError>>,
                   ReportingError>(gateway_.reportResumeIntervention(std::move(sessionId), std::move(executionId)),
                                   mapReporting);
}

async::task<tl::expected<void, ReportingError>> GatewaySkillExecutionReporter::clearResumeIntervention(
    std::string sessionId, std::string executionId) {
    return mapVoid<tl::expected<void, rosa::Failure<SkillHostSessionError, SkillReportingError, rosa::TransportError>>,
                   ReportingError>(gateway_.clearResumeIntervention(std::move(sessionId), std::move(executionId)),
                                   mapReporting);
}

async::task<tl::expected<void, ReportingError>> GatewaySkillExecutionReporter::reportSucceeded(
    std::string sessionId, std::string executionId, tl::optional<JsonDocument> result) {
    return mapVoid<tl::expected<void, rosa::Failure<SkillHostSessionError, SkillReportingError, rosa::TransportError>>,
                   ReportingError>(
        gateway_.reportSucceeded(std::move(sessionId), std::move(executionId), std::move(result)), mapReporting);
}

async::task<tl::expected<void, ReportingError>> GatewaySkillExecutionReporter::reportFailed(std::string sessionId,
                                                                                            std::string executionId,
                                                                                            JsonDocument failure) {
    return mapVoid<tl::expected<void, rosa::Failure<SkillHostSessionError, SkillReportingError, rosa::TransportError>>,
                   ReportingError>(
        gateway_.reportFailed(std::move(sessionId), std::move(executionId), std::move(failure)), mapReporting);
}

async::task<tl::expected<void, ReportingError>> GatewaySkillExecutionReporter::reportStopped(std::string sessionId,
                                                                                             std::string executionId) {
    return mapVoid<tl::expected<void, rosa::Failure<SkillHostSessionError, SkillReportingError, rosa::TransportError>>,
                   ReportingError>(gateway_.reportStopped(std::move(sessionId), std::move(executionId)), mapReporting);
}

async::task<tl::expected<SkillExecution, StartChildError>> GatewayChildSkillClient::startChild(
    std::string sessionId, std::string parentExecutionId, SkillRef skillRef, tl::optional<JsonDocument> instruction) {
    using Source =
        tl::expected<SkillExecution, rosa::Failure<SkillHostSessionError, StartChildSkillError, rosa::TransportError>>;
    return gateway_
        .startChild(std::move(sessionId), std::move(parentExecutionId), std::move(skillRef), std::move(instruction))
        .then([](async::task<Source> completed) {
            if (completed.canceled())
                return async::make_task(tl::expected<SkillExecution, StartChildError>(
                    tl::make_unexpected(StartChildError{rosa::TransportError::kInternal, 0, "Gateway task failed"})));
            return completed.then([](Source result) {
                if (result)
                    return tl::expected<SkillExecution, StartChildError>(std::move(result.value()));
                return tl::expected<SkillExecution, StartChildError>(
                    tl::make_unexpected(mapStartChild(result.error())));
            });
        });
}

async::task<tl::expected<void, ChildError>> GatewayChildSkillClient::pauseChild(std::string sessionId,
                                                                                std::string parentExecutionId,
                                                                                std::string childExecutionId) {
    using Source =
        tl::expected<void, rosa::Failure<ChildSkillSchedulingError, SkillHostSessionError, rosa::TransportError>>;
    return mapVoid<Source, ChildError>(
        gateway_.pauseChild(std::move(sessionId), std::move(parentExecutionId), std::move(childExecutionId)), mapChild);
}

async::task<tl::expected<void, ChildError>> GatewayChildSkillClient::resumeChild(std::string sessionId,
                                                                                 std::string parentExecutionId,
                                                                                 std::string childExecutionId) {
    using Source =
        tl::expected<void, rosa::Failure<ChildSkillSchedulingError, SkillHostSessionError, rosa::TransportError>>;
    return mapVoid<Source, ChildError>(
        gateway_.resumeChild(std::move(sessionId), std::move(parentExecutionId), std::move(childExecutionId)),
        mapChild);
}

async::task<tl::expected<void, ChildError>> GatewayChildSkillClient::stopChild(std::string sessionId,
                                                                               std::string parentExecutionId,
                                                                               std::string childExecutionId) {
    using Source =
        tl::expected<void, rosa::Failure<ChildSkillSchedulingError, SkillHostSessionError, rosa::TransportError>>;
    return mapVoid<Source, ChildError>(
        gateway_.stopChild(std::move(sessionId), std::move(parentExecutionId), std::move(childExecutionId)), mapChild);
}

async::task<tl::expected<std::string, rosa::Failure<RegisterSkillsError, rosa::TransportError>>>
GatewaySkillRegistrationClient::registerSkills(std::string packageId, std::vector<SkillMetadata> skills) {
    std::vector<QualifiedSkillMetadata> qualified;
    qualified.reserve(skills.size());
    for (auto& metadata : skills)
        qualified.push_back(QualifiedSkillMetadata{packageId, std::move(metadata)});
    return registry_.registerSkills(std::move(qualified));
}

async::task<tl::expected<std::string, rosa::Failure<ResumeSkillHostSessionError, rosa::TransportError>>>
GatewaySkillRegistrationClient::resumeSession(std::string sessionId) {
    return registry_.resumeSession(std::move(sessionId));
}

async::task<tl::expected<void, rosa::Failure<UnregisterSkillsError, rosa::TransportError>>>
GatewaySkillRegistrationClient::unregister(std::string sessionId) {
    return registry_.unregisterSkills(std::move(sessionId));
}

namespace {
using MappedIssue = ::rosa::Issue<::rosa::behavior::ChildSkillObservationError, ::rosa::TransportError>;

MappedIssue mapChildIssue(const ::rosa::Issue<::rosa::behavior::ChildSkillObservationError, SkillHostSessionError,
                                              rosa::TransportError>& issue) {
    return issue.visit([](const auto& reason) -> MappedIssue {
        using Reason = std::decay_t<decltype(reason)>;
        if constexpr (std::is_same_v<Reason, SkillHostSessionError>) {
            return MappedIssue{rosa::TransportError::kUnauthenticated, 0, "Skill Host session is not valid"};
        } else {
            return MappedIssue{reason};
        }
    });
}
} // namespace

::rosa::StateView<::rosa::behavior::SkillStatus, MappedIssue> GatewayChildSkillClient::observeChildStatus(
    std::string sessionId, std::string parentExecutionId, std::string childExecutionId) {
    auto source =
        gateway_.observeChildStatus(std::move(sessionId), std::move(parentExecutionId), std::move(childExecutionId));
    auto cell = ::std::make_shared<::rosa::StateCell<::rosa::behavior::SkillStatus, MappedIssue>>(
        ::rosa::behavior::SkillStatus{});
    auto subscription = ::std::make_shared<::rosa::Subscription>(source.observe(
        [cell](const auto& snapshot) {
            if (snapshot.isCurrent()) {
                cell->set(snapshot.current());
            } else if (snapshot.isStale()) {
                cell->set(snapshot.staleValue().last());
                cell->issue(mapChildIssue(snapshot.staleValue().issue));
            } else {
                cell->issue(mapChildIssue(snapshot.unavailableValue().issue));
            }
        },
        [cell] { cell->close(); }));
    return cell->view(subscription);
}

} // namespace rosa::behavior::detail
