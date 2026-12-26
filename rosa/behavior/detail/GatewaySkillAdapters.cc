#include "rosa/behavior/detail/GatewaySkillAdapters.h"

#include <rosa/StateSnapshot.h>
#include <rosa/StateView.h>

#include <atomic>
#include <memory>
#include <type_traits>
#include <utility>

namespace rosa::behavior::detail {
namespace {

using ReportingError = SkillExecutionReporter::ReportingError;
using ChildError = ChildSkillClient::ChildError;

using GatewayReportingError =
    rosa::ErrorInfo<rosa::ErrorSet<SkillHostSessionError, SkillReportingError, rosa::remote::TransportError>>;
using GatewayChildError =
    rosa::ErrorInfo<rosa::ErrorSet<SkillExecutionError, SkillHostSessionError, rosa::remote::TransportError>>;

ReportingError mapReporting(const GatewayReportingError& error) {
    return error.visit([&error](const auto& reason) -> ReportingError {
        using Reason = std::decay_t<decltype(reason)>;
        if constexpr (std::is_same_v<Reason, SkillReportingError>) {
            return ReportingError{reason, error.code(), error.message(), error.retryAfter(), error.details()};
        } else if constexpr (std::is_same_v<Reason, SkillHostSessionError>) {
            return ReportingError{rosa::remote::TransportError::kAccessDenied, 0, "Skill Host session is not valid"};
        } else {
            return ReportingError{reason, error.code(), error.message(), error.retryAfter(), error.details()};
        }
    });
}

ChildError mapChild(const GatewayChildError& error) {
    return error.visit([&error](const auto& reason) -> ChildError {
        using Reason = std::decay_t<decltype(reason)>;
        if constexpr (std::is_same_v<Reason, SkillExecutionError>) {
            return ChildError{reason, error.code(), error.message(), error.retryAfter(), error.details()};
        } else if constexpr (std::is_same_v<Reason, SkillHostSessionError>) {
            return ChildError{rosa::remote::TransportError::kAccessDenied, 0, "Skill Host session is not valid"};
        } else {
            return ChildError{reason, error.code(), error.message(), error.retryAfter(), error.details()};
        }
    });
}

template <typename Source, typename Public, typename Map>
async::task<tl::expected<void, Public>> mapVoid(async::task<Source> source, Map map) {
    return source.then([map = std::move(map)](async::task<Source> completed) mutable {
        if (completed.canceled())
            return async::make_task(tl::expected<void, Public>(
                tl::make_unexpected(Public{rosa::remote::TransportError::kPeerFault, 0, "Gateway task failed"})));
        return completed.then([map = std::move(map)](Source result) mutable {
            if (result)
                return tl::expected<void, Public>{};
            return tl::expected<void, Public>(tl::make_unexpected(map(result.error())));
        });
    });
}

template <typename Value, typename Source, typename Public, typename Map>
async::task<tl::expected<Value, Public>> mapValue(async::task<Source> source, Map map) {
    return source.then([map = std::move(map)](async::task<Source> completed) mutable {
        if (completed.canceled())
            return async::make_task(tl::expected<Value, Public>(
                tl::make_unexpected(Public{rosa::remote::TransportError::kPeerFault, 0, "Gateway task failed"})));
        return completed.then([map = std::move(map)](Source result) mutable {
            if (result)
                return tl::expected<Value, Public>(std::move(result.value()));
            return tl::expected<Value, Public>(tl::make_unexpected(map(result.error())));
        });
    });
}

} // namespace

async::task<tl::expected<void, ReportingError>> GatewaySkillExecutionReporter::reportProgress(std::string sessionId,
                                                                                              std::string executionId,
                                                                                              JsonDocument progress) {
    return mapVoid<tl::expected<void, GatewayReportingError>, ReportingError>(
        gateway_.reportProgress(HostedExecutionKey{std::move(sessionId), std::move(executionId)}, std::move(progress)),
        mapReporting);
}

async::task<tl::expected<void, ReportingError>> GatewaySkillExecutionReporter::reportCheckpoint(
    std::string sessionId, std::string executionId, JsonDocument checkpoint) {
    return mapVoid<tl::expected<void, GatewayReportingError>, ReportingError>(
        gateway_.reportCheckpoint(HostedExecutionKey{std::move(sessionId), std::move(executionId)},
                                  std::move(checkpoint)),
        mapReporting);
}

async::task<tl::expected<void, ReportingError>> GatewaySkillExecutionReporter::reportPaused(
    std::string sessionId, std::string executionId, SkillResumeReadiness readiness) {
    return mapVoid<tl::expected<void, GatewayReportingError>, ReportingError>(
        gateway_.reportPaused(HostedExecutionKey{std::move(sessionId), std::move(executionId)}, readiness),
        mapReporting);
}

async::task<tl::expected<void, ReportingError>> GatewaySkillExecutionReporter::requireResumeIntervention(
    std::string sessionId, std::string executionId) {
    return mapVoid<tl::expected<void, GatewayReportingError>, ReportingError>(
        gateway_.requireResumeIntervention(HostedExecutionKey{std::move(sessionId), std::move(executionId)}),
        mapReporting);
}

async::task<tl::expected<void, ReportingError>> GatewaySkillExecutionReporter::clearResumeIntervention(
    std::string sessionId, std::string executionId) {
    return mapVoid<tl::expected<void, GatewayReportingError>, ReportingError>(
        gateway_.clearResumeIntervention(HostedExecutionKey{std::move(sessionId), std::move(executionId)}),
        mapReporting);
}

async::task<tl::expected<void, ReportingError>> GatewaySkillExecutionReporter::reportSucceeded(
    std::string sessionId, std::string executionId, tl::optional<JsonDocument> result) {
    return mapVoid<tl::expected<void, GatewayReportingError>, ReportingError>(
        gateway_.reportSucceeded(HostedExecutionKey{std::move(sessionId), std::move(executionId)}, std::move(result)),
        mapReporting);
}

async::task<tl::expected<void, ReportingError>> GatewaySkillExecutionReporter::reportFailed(std::string sessionId,
                                                                                            std::string executionId,
                                                                                            JsonDocument failure) {
    return mapVoid<tl::expected<void, GatewayReportingError>, ReportingError>(
        gateway_.reportFailed(HostedExecutionKey{std::move(sessionId), std::move(executionId)}, std::move(failure)),
        mapReporting);
}

async::task<tl::expected<void, ReportingError>> GatewaySkillExecutionReporter::reportStopped(std::string sessionId,
                                                                                             std::string executionId) {
    return mapVoid<tl::expected<void, GatewayReportingError>, ReportingError>(
        gateway_.reportStopped(HostedExecutionKey{std::move(sessionId), std::move(executionId)}), mapReporting);
}

async::task<tl::expected<void, ReportingError>> GatewaySkillExecutionReporter::ackStart(std::string sessionId,
                                                                                        std::string executionId) {
    return mapVoid<tl::expected<void, GatewayReportingError>, ReportingError>(
        gateway_.ackStart(HostedExecutionKey{std::move(sessionId), std::move(executionId)}), mapReporting);
}

async::task<tl::expected<void, ReportingError>> GatewaySkillExecutionReporter::ackRestore(
    std::string sessionId, std::string executionId, SkillResumeReadiness readiness) {
    return mapVoid<tl::expected<void, GatewayReportingError>, ReportingError>(
        gateway_.ackRestore(HostedExecutionKey{std::move(sessionId), std::move(executionId)}, readiness), mapReporting);
}

async::task<tl::expected<void, ReportingError>> GatewaySkillExecutionReporter::ackResume(std::string sessionId,
                                                                                         std::string executionId) {
    return mapVoid<tl::expected<void, GatewayReportingError>, ReportingError>(
        gateway_.ackResume(HostedExecutionKey{std::move(sessionId), std::move(executionId)}), mapReporting);
}

async::task<tl::expected<void, ReportingError>> GatewaySkillExecutionReporter::ackEStop(
    std::string sessionId, std::string executionId, tl::optional<SkillResumeReadiness> readiness) {
    return mapVoid<tl::expected<void, GatewayReportingError>, ReportingError>(
        gateway_.ackEStop(HostedExecutionKey{std::move(sessionId), std::move(executionId)}, readiness), mapReporting);
}

async::task<tl::expected<void, ReportingError>> GatewaySkillExecutionReporter::reportHookFailed(
    std::string sessionId, std::string executionId, std::string diagnosticMessage) {
    return mapVoid<tl::expected<void, GatewayReportingError>, ReportingError>(
        gateway_.reportHookFailed(HostedExecutionKey{std::move(sessionId), std::move(executionId)},
                                  std::move(diagnosticMessage)),
        mapReporting);
}

async::task<tl::expected<SkillExecution, ChildError>> GatewayChildSkillClient::startChild(
    std::string sessionId, std::string parentExecutionId, SkillRef skillRef, tl::optional<JsonDocument> instruction) {
    using Source = tl::expected<SkillExecution, GatewayChildError>;
    return mapValue<SkillExecution, Source, ChildError>(
        gateway_.startChild(HostedExecutionKey{std::move(sessionId), std::move(parentExecutionId)}, std::move(skillRef),
                            std::move(instruction)),
        mapChild);
}

async::task<tl::expected<void, ChildError>> GatewayChildSkillClient::pauseChild(std::string sessionId,
                                                                                std::string parentExecutionId,
                                                                                std::string childExecutionId,
                                                                                SkillPauseBoundary boundary) {
    using Source = tl::expected<void, GatewayChildError>;
    return mapVoid<Source, ChildError>(
        gateway_.pauseChild(
            HostedChildExecutionKey{std::move(sessionId), std::move(parentExecutionId), std::move(childExecutionId)},
            boundary),
        mapChild);
}

async::task<tl::expected<void, ChildError>> GatewayChildSkillClient::resumeChild(std::string sessionId,
                                                                                 std::string parentExecutionId,
                                                                                 std::string childExecutionId) {
    using Source = tl::expected<void, GatewayChildError>;
    return mapVoid<Source, ChildError>(
        gateway_.resumeChild(
            HostedChildExecutionKey{std::move(sessionId), std::move(parentExecutionId), std::move(childExecutionId)}),
        mapChild);
}

async::task<tl::expected<SkillStopOutcome, ChildError>> GatewayChildSkillClient::stopChild(
    std::string sessionId, std::string parentExecutionId, std::string childExecutionId, SkillStopMode mode) {
    using Source = tl::expected<SkillStopOutcome, GatewayChildError>;
    return mapValue<SkillStopOutcome, Source, ChildError>(
        gateway_.stopChild(
            HostedChildExecutionKey{std::move(sessionId), std::move(parentExecutionId), std::move(childExecutionId)},
            mode),
        mapChild);
}

async::task<tl::expected<SkillHostSessionLease, SkillRegistrationClient::OpenSessionError>>
GatewaySkillRegistrationClient::openSession(SkillHostId hostId, tl::optional<std::chrono::nanoseconds> staleTimeout) {
    return gateway_.openSession(std::move(hostId), staleTimeout);
}

async::task<tl::expected<void, SkillRegistrationClient::KeepAliveError>> GatewaySkillRegistrationClient::keepAlive(
    SkillHostSessionId sessionId) {
    return gateway_.keepAlive(std::move(sessionId));
}

async::task<tl::expected<void, SkillRegistrationClient::RegisterSkillsError>>
GatewaySkillRegistrationClient::registerSkills(SkillHostSessionId sessionId, std::vector<SkillMetadata> skills) {
    return gateway_.registerSkills(std::move(sessionId), std::move(skills));
}

SkillRegistrationClient::CommandStream GatewaySkillRegistrationClient::observeCommands(
    SkillHostSessionId sessionId) const {
    return gateway_.observeCommands(std::move(sessionId));
}

async::task<tl::expected<void, SkillRegistrationClient::CloseSessionError>>
GatewaySkillRegistrationClient::closeSession(SkillHostSessionId sessionId) {
    return gateway_.closeSession(std::move(sessionId));
}

namespace {
using MappedChildObservationError =
    ::rosa::ErrorSet<::rosa::behavior::SkillExecutionError, ::rosa::remote::TransportError>;
using MappedChildFault = ::rosa::ErrorInfo<MappedChildObservationError>;
using GatewayChildFault = ::rosa::ErrorInfo<
    ::rosa::ErrorSet<::rosa::behavior::SkillExecutionError, SkillHostSessionError, ::rosa::remote::TransportError>>;

MappedChildFault mapChildFault(const GatewayChildFault& fault) {
    return fault.visit([&fault](const auto& reason) -> MappedChildFault {
        using Reason = std::decay_t<decltype(reason)>;
        if constexpr (std::is_same_v<Reason, SkillHostSessionError>) {
            return MappedChildFault{::rosa::remote::TransportError::kAccessDenied, 0,
                                    "Skill Host session is not valid"};
        } else {
            return MappedChildFault{reason, fault.code(), fault.message(), fault.retryAfter(), fault.details()};
        }
    });
}
} // namespace

::rosa::StateView<::rosa::behavior::SkillExecutionStatus, MappedChildObservationError>
GatewayChildSkillClient::observeChildStatus(std::string sessionId, std::string parentExecutionId,
                                            std::string childExecutionId) {
    auto source = gateway_.observeChildStatus(
        HostedChildExecutionKey{std::move(sessionId), std::move(parentExecutionId), std::move(childExecutionId)});
    return ::rosa::StateView<::rosa::behavior::SkillExecutionStatus, MappedChildObservationError>::fromSource(
        [source = std::move(source)](
            ::rosa::StateSink<::rosa::behavior::SkillExecutionStatus, MappedChildObservationError> sink) {
            auto delivered = std::make_shared<std::atomic<bool>>(false);
            const auto forward = [sink, delivered](const auto& snapshot) {
                delivered->store(true, std::memory_order_release);
                if (snapshot.isCurrent()) {
                    sink.set(snapshot.current());
                } else if (snapshot.isStale()) {
                    sink.publish(
                        ::rosa::StateSnapshot<::rosa::behavior::SkillExecutionStatus,
                                              MappedChildObservationError>::stale(snapshot.stale().lastValue(),
                                                                                  mapChildFault(
                                                                                      snapshot.stale().fault())));
                } else {
                    sink.invalidate(mapChildFault(snapshot.faulted().fault()));
                }
            };
            auto subscription =
                std::make_shared<::rosa::Subscription>(source.subscribe(forward, [sink, source, forward, delivered] {
                    if (!delivered->load(std::memory_order_acquire)) {
                        if (const auto finalSnapshot = source.snapshot())
                            forward(*finalSnapshot);
                    }
                    sink.complete();
                }));
            return ::rosa::ActivationHandle([subscription = std::move(subscription)] { subscription->unsubscribe(); });
        });
}

} // namespace rosa::behavior::detail
