// ts2x-generated: DO NOT EDIT.
#include "rosa/behavior/system/detail/SystemCodec.h"

namespace rosa::behavior::system {
namespace detail {

::tl::expected<::rosa::Failure<::rosa::behavior::system::SkillSchedulingError, ::rosa::TransportError>,
               TransportFailure>
decodeSkillSchedulerClearResumeInterventionError(
    const ::rosa::behavior::system::grpc::SkillSchedulerClearResumeInterventionError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::behavior::system::grpc::SkillSchedulerClearResumeInterventionError::kSkillSchedulingError: {
        auto reason = decodeSkillSchedulingError(
            static_cast<::rosa::behavior::system::grpc::SkillSchedulingError>(wire.skill_scheduling_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::system::SkillSchedulingError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    case ::rosa::behavior::system::grpc::SkillSchedulerClearResumeInterventionError::kTransportError: {
        auto reason =
            decodeTransportError(static_cast<::rosa::behavior::system::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::system::SkillSchedulingError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::behavior::system::grpc::SkillSchedulerClearResumeInterventionError
encodeSkillSchedulerClearResumeInterventionError(
    const ::rosa::Failure<::rosa::behavior::system::SkillSchedulingError, ::rosa::TransportError>& domain) {
    ::rosa::behavior::system::grpc::SkillSchedulerClearResumeInterventionError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::behavior::system::SkillSchedulingError>()) {
        wire.set_skill_scheduling_error(
            encodeSkillSchedulingError(*domain.getIf<::rosa::behavior::system::SkillSchedulingError>()));
    }
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<SkillSchedulerClearResumeInterventionRequestArguments, TransportFailure>
decodeSkillSchedulerClearResumeInterventionRequest(
    const ::rosa::behavior::system::grpc::SkillSchedulerClearResumeInterventionRequest& wire) {
    SkillSchedulerClearResumeInterventionRequestArguments decoded;
    decoded.executionId = wire.execution_id();
    return decoded;
}

::rosa::behavior::system::grpc::SkillSchedulerClearResumeInterventionRequest
encodeSkillSchedulerClearResumeInterventionRequest(
    const SkillSchedulerClearResumeInterventionRequestArguments& domain) {
    ::rosa::behavior::system::grpc::SkillSchedulerClearResumeInterventionRequest wire;
    wire.set_execution_id(domain.executionId);
    return wire;
}

::tl::expected<
    ::tl::expected<void, ::rosa::Failure<::rosa::behavior::system::SkillSchedulingError, ::rosa::TransportError>>,
    TransportFailure>
decodeSkillSchedulerClearResumeInterventionResponse(
    const ::rosa::behavior::system::grpc::SkillSchedulerClearResumeInterventionResponse& wire) {
    if (wire.result_case() == ::rosa::behavior::system::grpc::SkillSchedulerClearResumeInterventionResponse::kError) {
        auto decoded = decodeSkillSchedulerClearResumeInterventionError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<void,
                              ::rosa::Failure<::rosa::behavior::system::SkillSchedulingError, ::rosa::TransportError>>(
            ::tl::unexpected(::std::move(*decoded)));
    }
    return ::tl::expected<void,
                          ::rosa::Failure<::rosa::behavior::system::SkillSchedulingError, ::rosa::TransportError>>();
}

::rosa::behavior::system::grpc::SkillSchedulerClearResumeInterventionResponse
encodeSkillSchedulerClearResumeInterventionResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::behavior::system::SkillSchedulingError, ::rosa::TransportError>>&
        domain) {
    ::rosa::behavior::system::grpc::SkillSchedulerClearResumeInterventionResponse wire;
    if (domain.has_value()) {
        // A void success sets no arm.
    } else {
        *wire.mutable_error() = encodeSkillSchedulerClearResumeInterventionError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::TransportError>, TransportFailure>
decodeSkillSchedulerGetInFlightSkillExecutionError(
    const ::rosa::behavior::system::grpc::SkillSchedulerGetInFlightSkillExecutionError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::behavior::system::grpc::SkillSchedulerGetInFlightSkillExecutionError::kTransportError: {
        auto reason =
            decodeTransportError(static_cast<::rosa::behavior::system::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::TransportError>(::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::behavior::system::grpc::SkillSchedulerGetInFlightSkillExecutionError
encodeSkillSchedulerGetInFlightSkillExecutionError(const ::rosa::Failure<::rosa::TransportError>& domain) {
    ::rosa::behavior::system::grpc::SkillSchedulerGetInFlightSkillExecutionError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<SkillSchedulerGetInFlightSkillExecutionRequestArguments, TransportFailure>
decodeSkillSchedulerGetInFlightSkillExecutionRequest(
    const ::rosa::behavior::system::grpc::SkillSchedulerGetInFlightSkillExecutionRequest& wire) {
    SkillSchedulerGetInFlightSkillExecutionRequestArguments decoded;
    decoded.executionId = wire.execution_id();
    return decoded;
}

::rosa::behavior::system::grpc::SkillSchedulerGetInFlightSkillExecutionRequest
encodeSkillSchedulerGetInFlightSkillExecutionRequest(
    const SkillSchedulerGetInFlightSkillExecutionRequestArguments& domain) {
    ::rosa::behavior::system::grpc::SkillSchedulerGetInFlightSkillExecutionRequest wire;
    wire.set_execution_id(domain.executionId);
    return wire;
}

::tl::expected<
    ::tl::expected<::tl::optional<::rosa::behavior::SkillExecution>, ::rosa::Failure<::rosa::TransportError>>,
    TransportFailure>
decodeSkillSchedulerGetInFlightSkillExecutionResponse(
    const ::rosa::behavior::system::grpc::SkillSchedulerGetInFlightSkillExecutionResponse& wire) {
    if (wire.result_case() == ::rosa::behavior::system::grpc::SkillSchedulerGetInFlightSkillExecutionResponse::kError) {
        auto decoded = decodeSkillSchedulerGetInFlightSkillExecutionError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<::tl::optional<::rosa::behavior::SkillExecution>,
                              ::rosa::Failure<::rosa::TransportError>>(::tl::unexpected(::std::move(*decoded)));
    }
    ::tl::optional<::rosa::behavior::SkillExecution> decoded;
    if (wire.has_ok()) {
        auto ok_value = ::rosa::behavior::detail::decodeSkillExecution(wire.ok());
        if (!ok_value) {
            return ::tl::unexpected(decodeAt(ok_value.error(), "ok"));
        }
        decoded = ::std::move(*ok_value);
    }
    return ::tl::expected<::tl::optional<::rosa::behavior::SkillExecution>, ::rosa::Failure<::rosa::TransportError>>(
        ::std::move(decoded));
}

::rosa::behavior::system::grpc::SkillSchedulerGetInFlightSkillExecutionResponse
encodeSkillSchedulerGetInFlightSkillExecutionResponse(
    const ::tl::expected<::tl::optional<::rosa::behavior::SkillExecution>, ::rosa::Failure<::rosa::TransportError>>&
        domain) {
    ::rosa::behavior::system::grpc::SkillSchedulerGetInFlightSkillExecutionResponse wire;
    if (domain.has_value()) {
        if (domain.value()) {
            *wire.mutable_ok() = ::rosa::behavior::detail::encodeSkillExecution(*domain.value());
        }
    } else {
        *wire.mutable_error() = encodeSkillSchedulerGetInFlightSkillExecutionError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::TransportError>, TransportFailure>
decodeSkillSchedulerListInFlightSkillExecutionsError(
    const ::rosa::behavior::system::grpc::SkillSchedulerListInFlightSkillExecutionsError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::behavior::system::grpc::SkillSchedulerListInFlightSkillExecutionsError::kTransportError: {
        auto reason =
            decodeTransportError(static_cast<::rosa::behavior::system::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::TransportError>(::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::behavior::system::grpc::SkillSchedulerListInFlightSkillExecutionsError
encodeSkillSchedulerListInFlightSkillExecutionsError(const ::rosa::Failure<::rosa::TransportError>& domain) {
    ::rosa::behavior::system::grpc::SkillSchedulerListInFlightSkillExecutionsError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<SkillSchedulerListInFlightSkillExecutionsRequestArguments, TransportFailure>
decodeSkillSchedulerListInFlightSkillExecutionsRequest(
    const ::rosa::behavior::system::grpc::SkillSchedulerListInFlightSkillExecutionsRequest&) {
    SkillSchedulerListInFlightSkillExecutionsRequestArguments decoded;
    return decoded;
}

::rosa::behavior::system::grpc::SkillSchedulerListInFlightSkillExecutionsRequest
encodeSkillSchedulerListInFlightSkillExecutionsRequest(
    const SkillSchedulerListInFlightSkillExecutionsRequestArguments&) {
    ::rosa::behavior::system::grpc::SkillSchedulerListInFlightSkillExecutionsRequest wire;
    return wire;
}

::tl::expected<::tl::expected<::std::vector<::rosa::behavior::SkillExecution>, ::rosa::Failure<::rosa::TransportError>>,
               TransportFailure>
decodeSkillSchedulerListInFlightSkillExecutionsResponse(
    const ::rosa::behavior::system::grpc::SkillSchedulerListInFlightSkillExecutionsResponse& wire) {
    if (wire.result_case() ==
        ::rosa::behavior::system::grpc::SkillSchedulerListInFlightSkillExecutionsResponse::kError) {
        auto decoded = decodeSkillSchedulerListInFlightSkillExecutionsError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<::std::vector<::rosa::behavior::SkillExecution>, ::rosa::Failure<::rosa::TransportError>>(
            ::tl::unexpected(::std::move(*decoded)));
    }
    ::std::vector<::rosa::behavior::SkillExecution> decoded;
    if (!wire.has_ok()) {
        return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field ok"));
    }
    {
        ::std::vector<::rosa::behavior::SkillExecution> collected;
        for (const auto& element : wire.ok().value()) {
            auto leaf_value = ::rosa::behavior::detail::decodeSkillExecution(element);
            if (!leaf_value) {
                return ::tl::unexpected(
                    decodeAt(leaf_value.error(), "value[" + ::std::to_string(collected.size()) + "]"));
            }
            collected.push_back(::std::move(*leaf_value));
        }
        decoded = ::std::move(collected);
    }
    return ::tl::expected<::std::vector<::rosa::behavior::SkillExecution>, ::rosa::Failure<::rosa::TransportError>>(
        ::std::move(decoded));
}

::rosa::behavior::system::grpc::SkillSchedulerListInFlightSkillExecutionsResponse
encodeSkillSchedulerListInFlightSkillExecutionsResponse(
    const ::tl::expected<::std::vector<::rosa::behavior::SkillExecution>, ::rosa::Failure<::rosa::TransportError>>&
        domain) {
    ::rosa::behavior::system::grpc::SkillSchedulerListInFlightSkillExecutionsResponse wire;
    if (domain.has_value()) {
        wire.mutable_ok();
        for (const auto& item : domain.value()) {
            *(*wire.mutable_ok()).add_value() = ::rosa::behavior::detail::encodeSkillExecution(item);
        }
    } else {
        *wire.mutable_error() = encodeSkillSchedulerListInFlightSkillExecutionsError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::Issue<::rosa::behavior::system::SkillObservationError, ::rosa::TransportError>, TransportFailure>
decodeSkillSchedulerObserveSkillStatusIssue(
    const ::rosa::behavior::system::grpc::SkillSchedulerObserveSkillStatusIssue& wire) {
    switch (wire.reason_case()) {
    case ::rosa::behavior::system::grpc::SkillSchedulerObserveSkillStatusIssue::kSkillObservationError: {
        auto reason = decodeSkillObservationError(
            static_cast<::rosa::behavior::system::grpc::SkillObservationError>(wire.skill_observation_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Issue<::rosa::behavior::system::SkillObservationError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    case ::rosa::behavior::system::grpc::SkillSchedulerObserveSkillStatusIssue::kTransportError: {
        auto reason =
            decodeTransportError(static_cast<::rosa::behavior::system::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Issue<::rosa::behavior::system::SkillObservationError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::behavior::system::grpc::SkillSchedulerObserveSkillStatusIssue encodeSkillSchedulerObserveSkillStatusIssue(
    const ::rosa::Issue<::rosa::behavior::system::SkillObservationError, ::rosa::TransportError>& domain) {
    ::rosa::behavior::system::grpc::SkillSchedulerObserveSkillStatusIssue wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::behavior::system::SkillObservationError>()) {
        wire.set_skill_observation_error(
            encodeSkillObservationError(*domain.getIf<::rosa::behavior::system::SkillObservationError>()));
    }
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<
    ::rosa::StateSnapshot<::rosa::behavior::SkillStatus,
                          ::rosa::Issue<::rosa::behavior::system::SkillObservationError, ::rosa::TransportError>>,
    TransportFailure>
decodeSkillSchedulerObserveSkillStatusNotification(
    const ::rosa::behavior::system::grpc::SkillSchedulerObserveSkillStatusNotification& wire) {
    if (wire.snapshot_case() ==
        ::rosa::behavior::system::grpc::SkillSchedulerObserveSkillStatusNotification::kCurrent) {
        ::rosa::behavior::SkillStatus decoded;
        if (!wire.has_current()) {
            return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field current"));
        }
        auto current_value = ::rosa::behavior::detail::decodeSkillStatus(wire.current());
        if (!current_value) {
            return ::tl::unexpected(decodeAt(current_value.error(), "current"));
        }
        decoded = ::std::move(*current_value);
        return ::rosa::StateSnapshot<::rosa::behavior::SkillStatus,
                                     ::rosa::Issue<::rosa::behavior::system::SkillObservationError,
                                                   ::rosa::TransportError>>::current(::std::move(decoded));
    }
    if (wire.snapshot_case() == ::rosa::behavior::system::grpc::SkillSchedulerObserveSkillStatusNotification::kStale) {
        const ::rosa::behavior::system::grpc::SkillSchedulerObserveSkillStatusNotificationStale& snapshot =
            wire.stale();
        auto stale_issue = decodeSkillSchedulerObserveSkillStatusIssue(snapshot.issue());
        if (!stale_issue) {
            return ::tl::unexpected(stale_issue.error());
        }
        if (snapshot.has_last()) {
            ::rosa::behavior::SkillStatus stale_last;
            if (!snapshot.has_last()) {
                return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field last"));
            }
            auto last_value = ::rosa::behavior::detail::decodeSkillStatus(snapshot.last());
            if (!last_value) {
                return ::tl::unexpected(decodeAt(last_value.error(), "last"));
            }
            stale_last = ::std::move(*last_value);
            return ::rosa::StateSnapshot<::rosa::behavior::SkillStatus,
                                         ::rosa::Issue<::rosa::behavior::system::SkillObservationError,
                                                       ::rosa::TransportError>>::stale(::std::move(stale_last),
                                                                                       ::std::move(*stale_issue));
        }
        return ::rosa::StateSnapshot<::rosa::behavior::SkillStatus,
                                     ::rosa::Issue<::rosa::behavior::system::SkillObservationError,
                                                   ::rosa::TransportError>>::unavailable(::std::move(*stale_issue));
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing snapshot"));
}

::rosa::behavior::system::grpc::SkillSchedulerObserveSkillStatusNotification
encodeSkillSchedulerObserveSkillStatusNotificationCurrent(const ::rosa::behavior::SkillStatus& domain) {
    ::rosa::behavior::system::grpc::SkillSchedulerObserveSkillStatusNotification wire;
    *wire.mutable_current() = ::rosa::behavior::detail::encodeSkillStatus(domain);
    return wire;
}

::rosa::behavior::system::grpc::SkillSchedulerObserveSkillStatusNotification
encodeSkillSchedulerObserveSkillStatusNotificationStale(
    const ::rosa::behavior::SkillStatus& last,
    const ::rosa::Issue<::rosa::behavior::system::SkillObservationError, ::rosa::TransportError>& issue) {
    ::rosa::behavior::system::grpc::SkillSchedulerObserveSkillStatusNotification wire;
    auto& snapshot = *wire.mutable_stale();
    *snapshot.mutable_last() = ::rosa::behavior::detail::encodeSkillStatus(last);
    *snapshot.mutable_issue() = encodeSkillSchedulerObserveSkillStatusIssue(issue);
    return wire;
}

::rosa::behavior::system::grpc::SkillSchedulerObserveSkillStatusNotification
encodeSkillSchedulerObserveSkillStatusNotificationUnavailable(
    const ::rosa::Issue<::rosa::behavior::system::SkillObservationError, ::rosa::TransportError>& issue) {
    ::rosa::behavior::system::grpc::SkillSchedulerObserveSkillStatusNotification wire;
    auto& snapshot = *wire.mutable_stale();
    *snapshot.mutable_issue() = encodeSkillSchedulerObserveSkillStatusIssue(issue);
    return wire;
}

::tl::expected<SkillSchedulerObserveSkillStatusRequestArguments, TransportFailure>
decodeSkillSchedulerObserveSkillStatusRequest(
    const ::rosa::behavior::system::grpc::SkillSchedulerObserveSkillStatusRequest& wire) {
    SkillSchedulerObserveSkillStatusRequestArguments decoded;
    decoded.executionId = wire.execution_id();
    return decoded;
}

::rosa::behavior::system::grpc::SkillSchedulerObserveSkillStatusRequest encodeSkillSchedulerObserveSkillStatusRequest(
    const SkillSchedulerObserveSkillStatusRequestArguments& domain) {
    ::rosa::behavior::system::grpc::SkillSchedulerObserveSkillStatusRequest wire;
    wire.set_execution_id(domain.executionId);
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::behavior::system::SkillSchedulingError, ::rosa::TransportError>,
               TransportFailure>
decodeSkillSchedulerPauseSkillError(const ::rosa::behavior::system::grpc::SkillSchedulerPauseSkillError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::behavior::system::grpc::SkillSchedulerPauseSkillError::kSkillSchedulingError: {
        auto reason = decodeSkillSchedulingError(
            static_cast<::rosa::behavior::system::grpc::SkillSchedulingError>(wire.skill_scheduling_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::system::SkillSchedulingError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    case ::rosa::behavior::system::grpc::SkillSchedulerPauseSkillError::kTransportError: {
        auto reason =
            decodeTransportError(static_cast<::rosa::behavior::system::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::system::SkillSchedulingError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::behavior::system::grpc::SkillSchedulerPauseSkillError encodeSkillSchedulerPauseSkillError(
    const ::rosa::Failure<::rosa::behavior::system::SkillSchedulingError, ::rosa::TransportError>& domain) {
    ::rosa::behavior::system::grpc::SkillSchedulerPauseSkillError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::behavior::system::SkillSchedulingError>()) {
        wire.set_skill_scheduling_error(
            encodeSkillSchedulingError(*domain.getIf<::rosa::behavior::system::SkillSchedulingError>()));
    }
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<SkillSchedulerPauseSkillRequestArguments, TransportFailure> decodeSkillSchedulerPauseSkillRequest(
    const ::rosa::behavior::system::grpc::SkillSchedulerPauseSkillRequest& wire) {
    SkillSchedulerPauseSkillRequestArguments decoded;
    decoded.executionId = wire.execution_id();
    return decoded;
}

::rosa::behavior::system::grpc::SkillSchedulerPauseSkillRequest encodeSkillSchedulerPauseSkillRequest(
    const SkillSchedulerPauseSkillRequestArguments& domain) {
    ::rosa::behavior::system::grpc::SkillSchedulerPauseSkillRequest wire;
    wire.set_execution_id(domain.executionId);
    return wire;
}

::tl::expected<
    ::tl::expected<void, ::rosa::Failure<::rosa::behavior::system::SkillSchedulingError, ::rosa::TransportError>>,
    TransportFailure>
decodeSkillSchedulerPauseSkillResponse(const ::rosa::behavior::system::grpc::SkillSchedulerPauseSkillResponse& wire) {
    if (wire.result_case() == ::rosa::behavior::system::grpc::SkillSchedulerPauseSkillResponse::kError) {
        auto decoded = decodeSkillSchedulerPauseSkillError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<void,
                              ::rosa::Failure<::rosa::behavior::system::SkillSchedulingError, ::rosa::TransportError>>(
            ::tl::unexpected(::std::move(*decoded)));
    }
    return ::tl::expected<void,
                          ::rosa::Failure<::rosa::behavior::system::SkillSchedulingError, ::rosa::TransportError>>();
}

::rosa::behavior::system::grpc::SkillSchedulerPauseSkillResponse encodeSkillSchedulerPauseSkillResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::behavior::system::SkillSchedulingError, ::rosa::TransportError>>&
        domain) {
    ::rosa::behavior::system::grpc::SkillSchedulerPauseSkillResponse wire;
    if (domain.has_value()) {
        // A void success sets no arm.
    } else {
        *wire.mutable_error() = encodeSkillSchedulerPauseSkillError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::behavior::system::SkillObservationError, ::rosa::TransportError>,
               TransportFailure>
decodeSkillSchedulerQueryResumeInterventionRequiredError(
    const ::rosa::behavior::system::grpc::SkillSchedulerQueryResumeInterventionRequiredError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::behavior::system::grpc::SkillSchedulerQueryResumeInterventionRequiredError::kSkillObservationError: {
        auto reason = decodeSkillObservationError(
            static_cast<::rosa::behavior::system::grpc::SkillObservationError>(wire.skill_observation_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::system::SkillObservationError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    case ::rosa::behavior::system::grpc::SkillSchedulerQueryResumeInterventionRequiredError::kTransportError: {
        auto reason =
            decodeTransportError(static_cast<::rosa::behavior::system::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::system::SkillObservationError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::behavior::system::grpc::SkillSchedulerQueryResumeInterventionRequiredError
encodeSkillSchedulerQueryResumeInterventionRequiredError(
    const ::rosa::Failure<::rosa::behavior::system::SkillObservationError, ::rosa::TransportError>& domain) {
    ::rosa::behavior::system::grpc::SkillSchedulerQueryResumeInterventionRequiredError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::behavior::system::SkillObservationError>()) {
        wire.set_skill_observation_error(
            encodeSkillObservationError(*domain.getIf<::rosa::behavior::system::SkillObservationError>()));
    }
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<SkillSchedulerQueryResumeInterventionRequiredRequestArguments, TransportFailure>
decodeSkillSchedulerQueryResumeInterventionRequiredRequest(
    const ::rosa::behavior::system::grpc::SkillSchedulerQueryResumeInterventionRequiredRequest& wire) {
    SkillSchedulerQueryResumeInterventionRequiredRequestArguments decoded;
    decoded.executionId = wire.execution_id();
    return decoded;
}

::rosa::behavior::system::grpc::SkillSchedulerQueryResumeInterventionRequiredRequest
encodeSkillSchedulerQueryResumeInterventionRequiredRequest(
    const SkillSchedulerQueryResumeInterventionRequiredRequestArguments& domain) {
    ::rosa::behavior::system::grpc::SkillSchedulerQueryResumeInterventionRequiredRequest wire;
    wire.set_execution_id(domain.executionId);
    return wire;
}

::tl::expected<
    ::tl::expected<bool, ::rosa::Failure<::rosa::behavior::system::SkillObservationError, ::rosa::TransportError>>,
    TransportFailure>
decodeSkillSchedulerQueryResumeInterventionRequiredResponse(
    const ::rosa::behavior::system::grpc::SkillSchedulerQueryResumeInterventionRequiredResponse& wire) {
    if (wire.result_case() ==
        ::rosa::behavior::system::grpc::SkillSchedulerQueryResumeInterventionRequiredResponse::kError) {
        auto decoded = decodeSkillSchedulerQueryResumeInterventionRequiredError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<bool,
                              ::rosa::Failure<::rosa::behavior::system::SkillObservationError, ::rosa::TransportError>>(
            ::tl::unexpected(::std::move(*decoded)));
    }
    bool decoded;
    if (!wire.has_ok()) {
        return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field ok"));
    }
    decoded = wire.ok();
    return ::tl::expected<bool,
                          ::rosa::Failure<::rosa::behavior::system::SkillObservationError, ::rosa::TransportError>>(
        ::std::move(decoded));
}

::rosa::behavior::system::grpc::SkillSchedulerQueryResumeInterventionRequiredResponse
encodeSkillSchedulerQueryResumeInterventionRequiredResponse(
    const ::tl::expected<
        bool, ::rosa::Failure<::rosa::behavior::system::SkillObservationError, ::rosa::TransportError>>& domain) {
    ::rosa::behavior::system::grpc::SkillSchedulerQueryResumeInterventionRequiredResponse wire;
    if (domain.has_value()) {
        wire.set_ok(domain.value());
    } else {
        *wire.mutable_error() = encodeSkillSchedulerQueryResumeInterventionRequiredError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::behavior::system::RestoreSkillError, ::rosa::TransportError>, TransportFailure>
decodeSkillSchedulerRestoreSkillError(const ::rosa::behavior::system::grpc::SkillSchedulerRestoreSkillError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::behavior::system::grpc::SkillSchedulerRestoreSkillError::kRestoreSkillError: {
        auto reason = decodeRestoreSkillError(
            static_cast<::rosa::behavior::system::grpc::RestoreSkillError>(wire.restore_skill_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::system::RestoreSkillError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    case ::rosa::behavior::system::grpc::SkillSchedulerRestoreSkillError::kTransportError: {
        auto reason =
            decodeTransportError(static_cast<::rosa::behavior::system::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::system::RestoreSkillError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::behavior::system::grpc::SkillSchedulerRestoreSkillError encodeSkillSchedulerRestoreSkillError(
    const ::rosa::Failure<::rosa::behavior::system::RestoreSkillError, ::rosa::TransportError>& domain) {
    ::rosa::behavior::system::grpc::SkillSchedulerRestoreSkillError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::behavior::system::RestoreSkillError>()) {
        wire.set_restore_skill_error(
            encodeRestoreSkillError(*domain.getIf<::rosa::behavior::system::RestoreSkillError>()));
    }
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<SkillSchedulerRestoreSkillRequestArguments, TransportFailure> decodeSkillSchedulerRestoreSkillRequest(
    const ::rosa::behavior::system::grpc::SkillSchedulerRestoreSkillRequest& wire) {
    SkillSchedulerRestoreSkillRequestArguments decoded;
    decoded.checkpoint = wire.checkpoint();
    if (wire.has_instruction()) {
        decoded.instruction = wire.instruction();
    }
    if (!wire.has_skill_ref()) {
        return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field skill_ref"));
    }
    auto skill_ref_value = ::rosa::behavior::detail::decodeSkillRef(wire.skill_ref());
    if (!skill_ref_value) {
        return ::tl::unexpected(decodeAt(skill_ref_value.error(), "skill_ref"));
    }
    decoded.skillRef = ::std::move(*skill_ref_value);
    return decoded;
}

::rosa::behavior::system::grpc::SkillSchedulerRestoreSkillRequest encodeSkillSchedulerRestoreSkillRequest(
    const SkillSchedulerRestoreSkillRequestArguments& domain) {
    ::rosa::behavior::system::grpc::SkillSchedulerRestoreSkillRequest wire;
    wire.set_checkpoint(domain.checkpoint);
    if (domain.instruction) {
        wire.set_instruction(*domain.instruction);
    }
    *wire.mutable_skill_ref() = ::rosa::behavior::detail::encodeSkillRef(domain.skillRef);
    return wire;
}

::tl::expected<::tl::expected<::rosa::behavior::SkillExecution,
                              ::rosa::Failure<::rosa::behavior::system::RestoreSkillError, ::rosa::TransportError>>,
               TransportFailure>
decodeSkillSchedulerRestoreSkillResponse(
    const ::rosa::behavior::system::grpc::SkillSchedulerRestoreSkillResponse& wire) {
    if (wire.result_case() == ::rosa::behavior::system::grpc::SkillSchedulerRestoreSkillResponse::kError) {
        auto decoded = decodeSkillSchedulerRestoreSkillError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<::rosa::behavior::SkillExecution,
                              ::rosa::Failure<::rosa::behavior::system::RestoreSkillError, ::rosa::TransportError>>(
            ::tl::unexpected(::std::move(*decoded)));
    }
    ::rosa::behavior::SkillExecution decoded;
    if (!wire.has_ok()) {
        return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field ok"));
    }
    auto ok_value = ::rosa::behavior::detail::decodeSkillExecution(wire.ok());
    if (!ok_value) {
        return ::tl::unexpected(decodeAt(ok_value.error(), "ok"));
    }
    decoded = ::std::move(*ok_value);
    return ::tl::expected<::rosa::behavior::SkillExecution,
                          ::rosa::Failure<::rosa::behavior::system::RestoreSkillError, ::rosa::TransportError>>(
        ::std::move(decoded));
}

::rosa::behavior::system::grpc::SkillSchedulerRestoreSkillResponse encodeSkillSchedulerRestoreSkillResponse(
    const ::tl::expected<::rosa::behavior::SkillExecution,
                         ::rosa::Failure<::rosa::behavior::system::RestoreSkillError, ::rosa::TransportError>>&
        domain) {
    ::rosa::behavior::system::grpc::SkillSchedulerRestoreSkillResponse wire;
    if (domain.has_value()) {
        *wire.mutable_ok() = ::rosa::behavior::detail::encodeSkillExecution(domain.value());
    } else {
        *wire.mutable_error() = encodeSkillSchedulerRestoreSkillError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::behavior::system::SkillSchedulingError, ::rosa::TransportError>,
               TransportFailure>
decodeSkillSchedulerResumeSkillError(const ::rosa::behavior::system::grpc::SkillSchedulerResumeSkillError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::behavior::system::grpc::SkillSchedulerResumeSkillError::kSkillSchedulingError: {
        auto reason = decodeSkillSchedulingError(
            static_cast<::rosa::behavior::system::grpc::SkillSchedulingError>(wire.skill_scheduling_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::system::SkillSchedulingError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    case ::rosa::behavior::system::grpc::SkillSchedulerResumeSkillError::kTransportError: {
        auto reason =
            decodeTransportError(static_cast<::rosa::behavior::system::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::system::SkillSchedulingError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::behavior::system::grpc::SkillSchedulerResumeSkillError encodeSkillSchedulerResumeSkillError(
    const ::rosa::Failure<::rosa::behavior::system::SkillSchedulingError, ::rosa::TransportError>& domain) {
    ::rosa::behavior::system::grpc::SkillSchedulerResumeSkillError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::behavior::system::SkillSchedulingError>()) {
        wire.set_skill_scheduling_error(
            encodeSkillSchedulingError(*domain.getIf<::rosa::behavior::system::SkillSchedulingError>()));
    }
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<SkillSchedulerResumeSkillRequestArguments, TransportFailure> decodeSkillSchedulerResumeSkillRequest(
    const ::rosa::behavior::system::grpc::SkillSchedulerResumeSkillRequest& wire) {
    SkillSchedulerResumeSkillRequestArguments decoded;
    decoded.executionId = wire.execution_id();
    return decoded;
}

::rosa::behavior::system::grpc::SkillSchedulerResumeSkillRequest encodeSkillSchedulerResumeSkillRequest(
    const SkillSchedulerResumeSkillRequestArguments& domain) {
    ::rosa::behavior::system::grpc::SkillSchedulerResumeSkillRequest wire;
    wire.set_execution_id(domain.executionId);
    return wire;
}

::tl::expected<
    ::tl::expected<void, ::rosa::Failure<::rosa::behavior::system::SkillSchedulingError, ::rosa::TransportError>>,
    TransportFailure>
decodeSkillSchedulerResumeSkillResponse(const ::rosa::behavior::system::grpc::SkillSchedulerResumeSkillResponse& wire) {
    if (wire.result_case() == ::rosa::behavior::system::grpc::SkillSchedulerResumeSkillResponse::kError) {
        auto decoded = decodeSkillSchedulerResumeSkillError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<void,
                              ::rosa::Failure<::rosa::behavior::system::SkillSchedulingError, ::rosa::TransportError>>(
            ::tl::unexpected(::std::move(*decoded)));
    }
    return ::tl::expected<void,
                          ::rosa::Failure<::rosa::behavior::system::SkillSchedulingError, ::rosa::TransportError>>();
}

::rosa::behavior::system::grpc::SkillSchedulerResumeSkillResponse encodeSkillSchedulerResumeSkillResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::behavior::system::SkillSchedulingError, ::rosa::TransportError>>&
        domain) {
    ::rosa::behavior::system::grpc::SkillSchedulerResumeSkillResponse wire;
    if (domain.has_value()) {
        // A void success sets no arm.
    } else {
        *wire.mutable_error() = encodeSkillSchedulerResumeSkillError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::behavior::system::StartSkillError, ::rosa::TransportError>, TransportFailure>
decodeSkillSchedulerStartSkillError(const ::rosa::behavior::system::grpc::SkillSchedulerStartSkillError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::behavior::system::grpc::SkillSchedulerStartSkillError::kStartSkillError: {
        auto reason = decodeStartSkillError(
            static_cast<::rosa::behavior::system::grpc::StartSkillError>(wire.start_skill_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::system::StartSkillError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    case ::rosa::behavior::system::grpc::SkillSchedulerStartSkillError::kTransportError: {
        auto reason =
            decodeTransportError(static_cast<::rosa::behavior::system::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::system::StartSkillError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::behavior::system::grpc::SkillSchedulerStartSkillError encodeSkillSchedulerStartSkillError(
    const ::rosa::Failure<::rosa::behavior::system::StartSkillError, ::rosa::TransportError>& domain) {
    ::rosa::behavior::system::grpc::SkillSchedulerStartSkillError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::behavior::system::StartSkillError>()) {
        wire.set_start_skill_error(encodeStartSkillError(*domain.getIf<::rosa::behavior::system::StartSkillError>()));
    }
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<SkillSchedulerStartSkillRequestArguments, TransportFailure> decodeSkillSchedulerStartSkillRequest(
    const ::rosa::behavior::system::grpc::SkillSchedulerStartSkillRequest& wire) {
    SkillSchedulerStartSkillRequestArguments decoded;
    if (wire.has_instruction()) {
        decoded.instruction = wire.instruction();
    }
    if (!wire.has_skill_ref()) {
        return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field skill_ref"));
    }
    auto skill_ref_value = ::rosa::behavior::detail::decodeSkillRef(wire.skill_ref());
    if (!skill_ref_value) {
        return ::tl::unexpected(decodeAt(skill_ref_value.error(), "skill_ref"));
    }
    decoded.skillRef = ::std::move(*skill_ref_value);
    return decoded;
}

::rosa::behavior::system::grpc::SkillSchedulerStartSkillRequest encodeSkillSchedulerStartSkillRequest(
    const SkillSchedulerStartSkillRequestArguments& domain) {
    ::rosa::behavior::system::grpc::SkillSchedulerStartSkillRequest wire;
    if (domain.instruction) {
        wire.set_instruction(*domain.instruction);
    }
    *wire.mutable_skill_ref() = ::rosa::behavior::detail::encodeSkillRef(domain.skillRef);
    return wire;
}

::tl::expected<::tl::expected<::rosa::behavior::SkillExecution,
                              ::rosa::Failure<::rosa::behavior::system::StartSkillError, ::rosa::TransportError>>,
               TransportFailure>
decodeSkillSchedulerStartSkillResponse(const ::rosa::behavior::system::grpc::SkillSchedulerStartSkillResponse& wire) {
    if (wire.result_case() == ::rosa::behavior::system::grpc::SkillSchedulerStartSkillResponse::kError) {
        auto decoded = decodeSkillSchedulerStartSkillError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<::rosa::behavior::SkillExecution,
                              ::rosa::Failure<::rosa::behavior::system::StartSkillError, ::rosa::TransportError>>(
            ::tl::unexpected(::std::move(*decoded)));
    }
    ::rosa::behavior::SkillExecution decoded;
    if (!wire.has_ok()) {
        return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field ok"));
    }
    auto ok_value = ::rosa::behavior::detail::decodeSkillExecution(wire.ok());
    if (!ok_value) {
        return ::tl::unexpected(decodeAt(ok_value.error(), "ok"));
    }
    decoded = ::std::move(*ok_value);
    return ::tl::expected<::rosa::behavior::SkillExecution,
                          ::rosa::Failure<::rosa::behavior::system::StartSkillError, ::rosa::TransportError>>(
        ::std::move(decoded));
}

::rosa::behavior::system::grpc::SkillSchedulerStartSkillResponse encodeSkillSchedulerStartSkillResponse(
    const ::tl::expected<::rosa::behavior::SkillExecution,
                         ::rosa::Failure<::rosa::behavior::system::StartSkillError, ::rosa::TransportError>>& domain) {
    ::rosa::behavior::system::grpc::SkillSchedulerStartSkillResponse wire;
    if (domain.has_value()) {
        *wire.mutable_ok() = ::rosa::behavior::detail::encodeSkillExecution(domain.value());
    } else {
        *wire.mutable_error() = encodeSkillSchedulerStartSkillError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::behavior::system::SkillSchedulingError, ::rosa::TransportError>,
               TransportFailure>
decodeSkillSchedulerStopSkillError(const ::rosa::behavior::system::grpc::SkillSchedulerStopSkillError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::behavior::system::grpc::SkillSchedulerStopSkillError::kSkillSchedulingError: {
        auto reason = decodeSkillSchedulingError(
            static_cast<::rosa::behavior::system::grpc::SkillSchedulingError>(wire.skill_scheduling_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::system::SkillSchedulingError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    case ::rosa::behavior::system::grpc::SkillSchedulerStopSkillError::kTransportError: {
        auto reason =
            decodeTransportError(static_cast<::rosa::behavior::system::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::behavior::system::SkillSchedulingError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::behavior::system::grpc::SkillSchedulerStopSkillError encodeSkillSchedulerStopSkillError(
    const ::rosa::Failure<::rosa::behavior::system::SkillSchedulingError, ::rosa::TransportError>& domain) {
    ::rosa::behavior::system::grpc::SkillSchedulerStopSkillError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::behavior::system::SkillSchedulingError>()) {
        wire.set_skill_scheduling_error(
            encodeSkillSchedulingError(*domain.getIf<::rosa::behavior::system::SkillSchedulingError>()));
    }
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<SkillSchedulerStopSkillRequestArguments, TransportFailure> decodeSkillSchedulerStopSkillRequest(
    const ::rosa::behavior::system::grpc::SkillSchedulerStopSkillRequest& wire) {
    SkillSchedulerStopSkillRequestArguments decoded;
    decoded.executionId = wire.execution_id();
    return decoded;
}

::rosa::behavior::system::grpc::SkillSchedulerStopSkillRequest encodeSkillSchedulerStopSkillRequest(
    const SkillSchedulerStopSkillRequestArguments& domain) {
    ::rosa::behavior::system::grpc::SkillSchedulerStopSkillRequest wire;
    wire.set_execution_id(domain.executionId);
    return wire;
}

::tl::expected<
    ::tl::expected<void, ::rosa::Failure<::rosa::behavior::system::SkillSchedulingError, ::rosa::TransportError>>,
    TransportFailure>
decodeSkillSchedulerStopSkillResponse(const ::rosa::behavior::system::grpc::SkillSchedulerStopSkillResponse& wire) {
    if (wire.result_case() == ::rosa::behavior::system::grpc::SkillSchedulerStopSkillResponse::kError) {
        auto decoded = decodeSkillSchedulerStopSkillError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<void,
                              ::rosa::Failure<::rosa::behavior::system::SkillSchedulingError, ::rosa::TransportError>>(
            ::tl::unexpected(::std::move(*decoded)));
    }
    return ::tl::expected<void,
                          ::rosa::Failure<::rosa::behavior::system::SkillSchedulingError, ::rosa::TransportError>>();
}

::rosa::behavior::system::grpc::SkillSchedulerStopSkillResponse encodeSkillSchedulerStopSkillResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::behavior::system::SkillSchedulingError, ::rosa::TransportError>>&
        domain) {
    ::rosa::behavior::system::grpc::SkillSchedulerStopSkillResponse wire;
    if (domain.has_value()) {
        // A void success sets no arm.
    } else {
        *wire.mutable_error() = encodeSkillSchedulerStopSkillError(domain.error());
    }
    return wire;
}

::rosa::behavior::system::grpc::RestoreSkillError encodeRestoreSkillError(
    ::rosa::behavior::system::RestoreSkillError domain) {
    switch (domain) {
    case ::rosa::behavior::system::RestoreSkillError::kInstructionValidationFailed:
        return ::rosa::behavior::system::grpc::RestoreSkillError::RESTORE_SKILL_ERROR_INSTRUCTION_VALIDATION_FAILED;
    case ::rosa::behavior::system::RestoreSkillError::kRestoreNotSupported:
        return ::rosa::behavior::system::grpc::RestoreSkillError::RESTORE_SKILL_ERROR_RESTORE_NOT_SUPPORTED;
    case ::rosa::behavior::system::RestoreSkillError::kSkillConcurrencyConflict:
        return ::rosa::behavior::system::grpc::RestoreSkillError::RESTORE_SKILL_ERROR_SKILL_CONCURRENCY_CONFLICT;
    case ::rosa::behavior::system::RestoreSkillError::kSkillNotAvailable:
        return ::rosa::behavior::system::grpc::RestoreSkillError::RESTORE_SKILL_ERROR_SKILL_NOT_AVAILABLE;
    }
    throw ::std::invalid_argument("unknown Domain enum value");
}

::tl::expected<::rosa::behavior::system::RestoreSkillError, TransportFailure> decodeRestoreSkillError(
    ::rosa::behavior::system::grpc::RestoreSkillError wire) {
    return decodeEnumChecked(
        wire, ::rosa::behavior::system::grpc::RestoreSkillError_IsValid,
        [](const ::rosa::behavior::system::grpc::RestoreSkillError value) {
            switch (value) {
            case ::rosa::behavior::system::grpc::RestoreSkillError::RESTORE_SKILL_ERROR_INSTRUCTION_VALIDATION_FAILED:
                return ::rosa::behavior::system::RestoreSkillError::kInstructionValidationFailed;
            case ::rosa::behavior::system::grpc::RestoreSkillError::RESTORE_SKILL_ERROR_RESTORE_NOT_SUPPORTED:
                return ::rosa::behavior::system::RestoreSkillError::kRestoreNotSupported;
            case ::rosa::behavior::system::grpc::RestoreSkillError::RESTORE_SKILL_ERROR_SKILL_CONCURRENCY_CONFLICT:
                return ::rosa::behavior::system::RestoreSkillError::kSkillConcurrencyConflict;
            case ::rosa::behavior::system::grpc::RestoreSkillError::RESTORE_SKILL_ERROR_SKILL_NOT_AVAILABLE:
                return ::rosa::behavior::system::RestoreSkillError::kSkillNotAvailable;
            default:
                break;
            }
            return ::rosa::behavior::system::RestoreSkillError::kInstructionValidationFailed;
        });
}

::rosa::behavior::system::grpc::SkillObservationError encodeSkillObservationError(
    ::rosa::behavior::system::SkillObservationError domain) {
    switch (domain) {
    case ::rosa::behavior::system::SkillObservationError::kSkillExecutionNotFound:
        return ::rosa::behavior::system::grpc::SkillObservationError::SKILL_OBSERVATION_ERROR_SKILL_EXECUTION_NOT_FOUND;
    }
    throw ::std::invalid_argument("unknown Domain enum value");
}

::tl::expected<::rosa::behavior::system::SkillObservationError, TransportFailure> decodeSkillObservationError(
    ::rosa::behavior::system::grpc::SkillObservationError wire) {
    return decodeEnumChecked(wire, ::rosa::behavior::system::grpc::SkillObservationError_IsValid,
                             [](const ::rosa::behavior::system::grpc::SkillObservationError value) {
                                 switch (value) {
                                 case ::rosa::behavior::system::grpc::SkillObservationError::
                                     SKILL_OBSERVATION_ERROR_SKILL_EXECUTION_NOT_FOUND:
                                     return ::rosa::behavior::system::SkillObservationError::kSkillExecutionNotFound;
                                 default:
                                     break;
                                 }
                                 return ::rosa::behavior::system::SkillObservationError::kSkillExecutionNotFound;
                             });
}

::rosa::behavior::system::grpc::SkillSchedulingError encodeSkillSchedulingError(
    ::rosa::behavior::system::SkillSchedulingError domain) {
    switch (domain) {
    case ::rosa::behavior::system::SkillSchedulingError::kInvalidSkillExecutionState:
        return ::rosa::behavior::system::grpc::SkillSchedulingError::
            SKILL_SCHEDULING_ERROR_INVALID_SKILL_EXECUTION_STATE;
    case ::rosa::behavior::system::SkillSchedulingError::kPauseNotSupported:
        return ::rosa::behavior::system::grpc::SkillSchedulingError::SKILL_SCHEDULING_ERROR_PAUSE_NOT_SUPPORTED;
    case ::rosa::behavior::system::SkillSchedulingError::kResumeInterventionRequired:
        return ::rosa::behavior::system::grpc::SkillSchedulingError::
            SKILL_SCHEDULING_ERROR_RESUME_INTERVENTION_REQUIRED;
    case ::rosa::behavior::system::SkillSchedulingError::kSkillExecutionAlreadyTerminated:
        return ::rosa::behavior::system::grpc::SkillSchedulingError::
            SKILL_SCHEDULING_ERROR_SKILL_EXECUTION_ALREADY_TERMINATED;
    case ::rosa::behavior::system::SkillSchedulingError::kSkillExecutionNotFound:
        return ::rosa::behavior::system::grpc::SkillSchedulingError::SKILL_SCHEDULING_ERROR_SKILL_EXECUTION_NOT_FOUND;
    }
    throw ::std::invalid_argument("unknown Domain enum value");
}

::tl::expected<::rosa::behavior::system::SkillSchedulingError, TransportFailure> decodeSkillSchedulingError(
    ::rosa::behavior::system::grpc::SkillSchedulingError wire) {
    return decodeEnumChecked(
        wire, ::rosa::behavior::system::grpc::SkillSchedulingError_IsValid,
        [](const ::rosa::behavior::system::grpc::SkillSchedulingError value) {
            switch (value) {
            case ::rosa::behavior::system::grpc::SkillSchedulingError::
                SKILL_SCHEDULING_ERROR_INVALID_SKILL_EXECUTION_STATE:
                return ::rosa::behavior::system::SkillSchedulingError::kInvalidSkillExecutionState;
            case ::rosa::behavior::system::grpc::SkillSchedulingError::SKILL_SCHEDULING_ERROR_PAUSE_NOT_SUPPORTED:
                return ::rosa::behavior::system::SkillSchedulingError::kPauseNotSupported;
            case ::rosa::behavior::system::grpc::SkillSchedulingError::
                SKILL_SCHEDULING_ERROR_RESUME_INTERVENTION_REQUIRED:
                return ::rosa::behavior::system::SkillSchedulingError::kResumeInterventionRequired;
            case ::rosa::behavior::system::grpc::SkillSchedulingError::
                SKILL_SCHEDULING_ERROR_SKILL_EXECUTION_ALREADY_TERMINATED:
                return ::rosa::behavior::system::SkillSchedulingError::kSkillExecutionAlreadyTerminated;
            case ::rosa::behavior::system::grpc::SkillSchedulingError::SKILL_SCHEDULING_ERROR_SKILL_EXECUTION_NOT_FOUND:
                return ::rosa::behavior::system::SkillSchedulingError::kSkillExecutionNotFound;
            default:
                break;
            }
            return ::rosa::behavior::system::SkillSchedulingError::kInvalidSkillExecutionState;
        });
}

::rosa::behavior::system::grpc::StartSkillError encodeStartSkillError(
    ::rosa::behavior::system::StartSkillError domain) {
    switch (domain) {
    case ::rosa::behavior::system::StartSkillError::kInstructionValidationFailed:
        return ::rosa::behavior::system::grpc::StartSkillError::START_SKILL_ERROR_INSTRUCTION_VALIDATION_FAILED;
    case ::rosa::behavior::system::StartSkillError::kSkillConcurrencyConflict:
        return ::rosa::behavior::system::grpc::StartSkillError::START_SKILL_ERROR_SKILL_CONCURRENCY_CONFLICT;
    case ::rosa::behavior::system::StartSkillError::kSkillNotAvailable:
        return ::rosa::behavior::system::grpc::StartSkillError::START_SKILL_ERROR_SKILL_NOT_AVAILABLE;
    }
    throw ::std::invalid_argument("unknown Domain enum value");
}

::tl::expected<::rosa::behavior::system::StartSkillError, TransportFailure> decodeStartSkillError(
    ::rosa::behavior::system::grpc::StartSkillError wire) {
    return decodeEnumChecked(
        wire, ::rosa::behavior::system::grpc::StartSkillError_IsValid,
        [](const ::rosa::behavior::system::grpc::StartSkillError value) {
            switch (value) {
            case ::rosa::behavior::system::grpc::StartSkillError::START_SKILL_ERROR_INSTRUCTION_VALIDATION_FAILED:
                return ::rosa::behavior::system::StartSkillError::kInstructionValidationFailed;
            case ::rosa::behavior::system::grpc::StartSkillError::START_SKILL_ERROR_SKILL_CONCURRENCY_CONFLICT:
                return ::rosa::behavior::system::StartSkillError::kSkillConcurrencyConflict;
            case ::rosa::behavior::system::grpc::StartSkillError::START_SKILL_ERROR_SKILL_NOT_AVAILABLE:
                return ::rosa::behavior::system::StartSkillError::kSkillNotAvailable;
            default:
                break;
            }
            return ::rosa::behavior::system::StartSkillError::kInstructionValidationFailed;
        });
}

::rosa::behavior::system::grpc::TransportError encodeTransportError(::rosa::TransportError domain) {
    switch (domain) {
    case ::rosa::TransportError::kCancelled:
        return ::rosa::behavior::system::grpc::TransportError::TRANSPORT_ERROR_CANCELLED;
    case ::rosa::TransportError::kUnknown:
        return ::rosa::behavior::system::grpc::TransportError::TRANSPORT_ERROR_UNKNOWN;
    case ::rosa::TransportError::kInvalidArgument:
        return ::rosa::behavior::system::grpc::TransportError::TRANSPORT_ERROR_INVALID_ARGUMENT;
    case ::rosa::TransportError::kDeadlineExceeded:
        return ::rosa::behavior::system::grpc::TransportError::TRANSPORT_ERROR_DEADLINE_EXCEEDED;
    case ::rosa::TransportError::kNotFound:
        return ::rosa::behavior::system::grpc::TransportError::TRANSPORT_ERROR_NOT_FOUND;
    case ::rosa::TransportError::kAlreadyExists:
        return ::rosa::behavior::system::grpc::TransportError::TRANSPORT_ERROR_ALREADY_EXISTS;
    case ::rosa::TransportError::kPermissionDenied:
        return ::rosa::behavior::system::grpc::TransportError::TRANSPORT_ERROR_PERMISSION_DENIED;
    case ::rosa::TransportError::kResourceExhausted:
        return ::rosa::behavior::system::grpc::TransportError::TRANSPORT_ERROR_RESOURCE_EXHAUSTED;
    case ::rosa::TransportError::kFailedPrecondition:
        return ::rosa::behavior::system::grpc::TransportError::TRANSPORT_ERROR_FAILED_PRECONDITION;
    case ::rosa::TransportError::kAborted:
        return ::rosa::behavior::system::grpc::TransportError::TRANSPORT_ERROR_ABORTED;
    case ::rosa::TransportError::kOutOfRange:
        return ::rosa::behavior::system::grpc::TransportError::TRANSPORT_ERROR_OUT_OF_RANGE;
    case ::rosa::TransportError::kUnimplemented:
        return ::rosa::behavior::system::grpc::TransportError::TRANSPORT_ERROR_UNIMPLEMENTED;
    case ::rosa::TransportError::kInternal:
        return ::rosa::behavior::system::grpc::TransportError::TRANSPORT_ERROR_INTERNAL;
    case ::rosa::TransportError::kUnavailable:
        return ::rosa::behavior::system::grpc::TransportError::TRANSPORT_ERROR_UNAVAILABLE;
    case ::rosa::TransportError::kUnauthenticated:
        return ::rosa::behavior::system::grpc::TransportError::TRANSPORT_ERROR_UNAUTHENTICATED;
    }
    throw ::std::invalid_argument("unknown Domain enum value");
}

::tl::expected<::rosa::TransportError, TransportFailure> decodeTransportError(
    ::rosa::behavior::system::grpc::TransportError wire) {
    return decodeEnumChecked(
        wire, ::rosa::behavior::system::grpc::TransportError_IsValid,
        [](const ::rosa::behavior::system::grpc::TransportError value) {
            switch (value) {
            case ::rosa::behavior::system::grpc::TransportError::TRANSPORT_ERROR_CANCELLED:
                return ::rosa::TransportError::kCancelled;
            case ::rosa::behavior::system::grpc::TransportError::TRANSPORT_ERROR_UNKNOWN:
                return ::rosa::TransportError::kUnknown;
            case ::rosa::behavior::system::grpc::TransportError::TRANSPORT_ERROR_INVALID_ARGUMENT:
                return ::rosa::TransportError::kInvalidArgument;
            case ::rosa::behavior::system::grpc::TransportError::TRANSPORT_ERROR_DEADLINE_EXCEEDED:
                return ::rosa::TransportError::kDeadlineExceeded;
            case ::rosa::behavior::system::grpc::TransportError::TRANSPORT_ERROR_NOT_FOUND:
                return ::rosa::TransportError::kNotFound;
            case ::rosa::behavior::system::grpc::TransportError::TRANSPORT_ERROR_ALREADY_EXISTS:
                return ::rosa::TransportError::kAlreadyExists;
            case ::rosa::behavior::system::grpc::TransportError::TRANSPORT_ERROR_PERMISSION_DENIED:
                return ::rosa::TransportError::kPermissionDenied;
            case ::rosa::behavior::system::grpc::TransportError::TRANSPORT_ERROR_RESOURCE_EXHAUSTED:
                return ::rosa::TransportError::kResourceExhausted;
            case ::rosa::behavior::system::grpc::TransportError::TRANSPORT_ERROR_FAILED_PRECONDITION:
                return ::rosa::TransportError::kFailedPrecondition;
            case ::rosa::behavior::system::grpc::TransportError::TRANSPORT_ERROR_ABORTED:
                return ::rosa::TransportError::kAborted;
            case ::rosa::behavior::system::grpc::TransportError::TRANSPORT_ERROR_OUT_OF_RANGE:
                return ::rosa::TransportError::kOutOfRange;
            case ::rosa::behavior::system::grpc::TransportError::TRANSPORT_ERROR_UNIMPLEMENTED:
                return ::rosa::TransportError::kUnimplemented;
            case ::rosa::behavior::system::grpc::TransportError::TRANSPORT_ERROR_INTERNAL:
                return ::rosa::TransportError::kInternal;
            case ::rosa::behavior::system::grpc::TransportError::TRANSPORT_ERROR_UNAVAILABLE:
                return ::rosa::TransportError::kUnavailable;
            case ::rosa::behavior::system::grpc::TransportError::TRANSPORT_ERROR_UNAUTHENTICATED:
                return ::rosa::TransportError::kUnauthenticated;
            default:
                break;
            }
            return ::rosa::TransportError::kCancelled;
        });
}

} // namespace detail
} // namespace rosa::behavior::system
