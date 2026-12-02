// Hand-written ROSA binding for the generated gRPC client (see GENERATION_NOTES.md).
#pragma once

#include <rosa/behavior/detail/SkillExecutionGateway.h>
#include <rosa/context/ServiceSelector.h>
#include <rosa/service/ServiceTypes.h>

#include <memory>
#include <optional>
#include <string>
#include <string_view>

namespace rosa::context::detail {
class ContextRuntime;
}

namespace rosa::behavior {
inline constexpr ::std::string_view kSkillExecutionGatewayServiceNamespace = "behavior.grpc";
inline constexpr ::std::string_view kSkillExecutionGatewayServiceName = "SkillExecutionGateway";
inline constexpr ::std::string_view kSkillExecutionGatewayGrpcServiceFqn = "rosa.behavior.grpc.SkillExecutionGateway";

inline ::rosa::service::ServiceKey skillExecutionGatewayServiceKey() {
    return {
        ::std::string(kSkillExecutionGatewayServiceNamespace), ::std::string(kSkillExecutionGatewayServiceName), {}};
}
} // namespace rosa::behavior

namespace rosa::behavior::detail {

class SkillExecutionGatewayProxy final : public ::rosa::behavior::detail::SkillExecutionGateway {
   public:
    explicit SkillExecutionGatewayProxy(::std::shared_ptr<::rosa::context::detail::ContextRuntime> runtime,
                                        ::rosa::service::ServiceKey key, ::rosa::context::ServiceSelector selector);
    ~SkillExecutionGatewayProxy() override;

    SkillExecutionGatewayProxy(const SkillExecutionGatewayProxy&) = delete;
    SkillExecutionGatewayProxy& operator=(const SkillExecutionGatewayProxy&) = delete;

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                       ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>>
    reportProgress(::rosa::behavior::SkillHostSessionId sessionId, ::rosa::behavior::SkillExecutionId executionId,
                   ::rosa::behavior::JsonDocument progress) override;

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                       ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>>
    reportCheckpoint(::rosa::behavior::SkillHostSessionId sessionId, ::rosa::behavior::SkillExecutionId executionId,
                     ::rosa::behavior::JsonDocument checkpoint) override;

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                       ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>>
    reportPaused(::rosa::behavior::SkillHostSessionId sessionId,
                 ::rosa::behavior::SkillExecutionId executionId) override;

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                       ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>>
    reportResumeIntervention(::rosa::behavior::SkillHostSessionId sessionId,
                             ::rosa::behavior::SkillExecutionId executionId) override;

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                       ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>>
    clearResumeIntervention(::rosa::behavior::SkillHostSessionId sessionId,
                            ::rosa::behavior::SkillExecutionId executionId) override;

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                       ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>>
    reportSucceeded(::rosa::behavior::SkillHostSessionId sessionId, ::rosa::behavior::SkillExecutionId executionId,
                    ::tl::optional<::rosa::behavior::JsonDocument> result) override;

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                       ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>>
    reportFailed(::rosa::behavior::SkillHostSessionId sessionId, ::rosa::behavior::SkillExecutionId executionId,
                 ::rosa::behavior::JsonDocument failure) override;

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                       ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>>
    reportStopped(::rosa::behavior::SkillHostSessionId sessionId,
                  ::rosa::behavior::SkillExecutionId executionId) override;

    ::async::task<::tl::expected<::rosa::behavior::SkillExecution,
                                 ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                 ::rosa::behavior::StartChildSkillError, ::rosa::TransportError>>>
    startChild(::rosa::behavior::SkillHostSessionId sessionId, ::rosa::behavior::SkillExecutionId parentExecutionId,
               ::rosa::behavior::SkillRef skillRef,
               ::tl::optional<::rosa::behavior::JsonDocument> instruction) override;

    ::async::task<
        ::tl::expected<void, ::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError,
                                             ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>>
    pauseChild(::rosa::behavior::SkillHostSessionId sessionId, ::rosa::behavior::SkillExecutionId parentExecutionId,
               ::rosa::behavior::SkillExecutionId childExecutionId) override;

    ::async::task<
        ::tl::expected<void, ::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError,
                                             ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>>
    resumeChild(::rosa::behavior::SkillHostSessionId sessionId, ::rosa::behavior::SkillExecutionId parentExecutionId,
                ::rosa::behavior::SkillExecutionId childExecutionId) override;

    ::async::task<
        ::tl::expected<void, ::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError,
                                             ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>>
    stopChild(::rosa::behavior::SkillHostSessionId sessionId, ::rosa::behavior::SkillExecutionId parentExecutionId,
              ::rosa::behavior::SkillExecutionId childExecutionId) override;

    ::rosa::StateView<::rosa::behavior::SkillStatus,
                      ::rosa::Issue<::rosa::behavior::ChildSkillObservationError,
                                    ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>
    observeChildStatus(::rosa::behavior::SkillHostSessionId sessionId,
                       ::rosa::behavior::SkillExecutionId parentExecutionId,
                       ::rosa::behavior::SkillExecutionId childExecutionId) const override;

   public:
    struct Impl;

   private:
    ::std::unique_ptr<Impl> impl_;
};

} // namespace rosa::behavior::detail
