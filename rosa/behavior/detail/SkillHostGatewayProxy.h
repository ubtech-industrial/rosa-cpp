// Hand-written ROSA binding for the generated gRPC client (see GENERATION_NOTES.md).
#pragma once

#include <rosa/behavior/detail/SkillHost.h>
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
inline constexpr ::std::string_view kSkillHostServiceNamespace = "behavior.grpc";
inline constexpr ::std::string_view kSkillHostServiceName = "SkillHost";
inline constexpr ::std::string_view kSkillHostGrpcServiceFqn = "rosa.behavior.grpc.SkillHost";

inline ::rosa::service::ServiceKey skillHostServiceKey() {
    return {::std::string(kSkillHostServiceNamespace), ::std::string(kSkillHostServiceName), {}};
}
} // namespace rosa::behavior

namespace rosa::behavior::detail {

class SkillHostGatewayProxy final : public ::rosa::behavior::detail::SkillHost {
   public:
    explicit SkillHostGatewayProxy(::std::shared_ptr<::rosa::context::detail::ContextRuntime> runtime,
                                   ::rosa::service::ServiceKey key, ::rosa::context::ServiceSelector selector);
    ~SkillHostGatewayProxy() override;

    SkillHostGatewayProxy(const SkillHostGatewayProxy&) = delete;
    SkillHostGatewayProxy& operator=(const SkillHostGatewayProxy&) = delete;

    ::async::task<::tl::expected<
        void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                              ::rosa::behavior::detail::StartSkillExecutionError, ::rosa::TransportError>>>
    startExecution(::rosa::behavior::SkillHostSessionId sessionId, ::rosa::behavior::SkillExecution execution) override;

    ::async::task<
        ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::RestoreSkillExecutionError,
                                             ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>>
    restoreExecution(::rosa::behavior::SkillHostSessionId sessionId,
                     ::rosa::behavior::SkillExecution execution) override;

    ::async::task<
        ::tl::expected<::std::chrono::duration<int64_t, ::std::nano>,
                       ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                                       ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>>
    pauseExecution(::rosa::behavior::SkillHostSessionId sessionId,
                   ::rosa::behavior::SkillExecutionId executionId) override;

    ::async::task<
        ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                                             ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>>
    resumeExecution(::rosa::behavior::SkillHostSessionId sessionId,
                    ::rosa::behavior::SkillExecutionId executionId) override;

    ::async::task<
        ::tl::expected<::std::chrono::duration<int64_t, ::std::nano>,
                       ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                                       ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>>
    stopExecution(::rosa::behavior::SkillHostSessionId sessionId,
                  ::rosa::behavior::SkillExecutionId executionId) override;

    ::async::task<
        ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                                             ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>>
    notifyEStop(::rosa::behavior::SkillHostSessionId sessionId, ::rosa::behavior::SkillExecutionId executionId,
                ::rosa::behavior::EStopAction action) override;

   public:
    struct Impl;

   private:
    ::std::unique_ptr<Impl> impl_;
};

} // namespace rosa::behavior::detail
