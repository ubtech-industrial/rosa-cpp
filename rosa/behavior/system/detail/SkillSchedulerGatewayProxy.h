// Hand-written ROSA binding for the generated gRPC client (see GENERATION_NOTES.md).
#pragma once

#include <rosa/behavior/system/SkillScheduler.h>
#include <rosa/context/ServiceSelector.h>
#include <rosa/service/ServiceTypes.h>

#include <memory>
#include <optional>
#include <string>
#include <string_view>

namespace rosa::context::detail {
class ContextRuntime;
}

namespace rosa::behavior::system {
inline constexpr ::std::string_view kSkillSchedulerServiceNamespace = "behavior.system.grpc";
inline constexpr ::std::string_view kSkillSchedulerServiceName = "SkillScheduler";
inline constexpr ::std::string_view kSkillSchedulerGrpcServiceFqn = "rosa.behavior.system.grpc.SkillScheduler";

inline ::rosa::service::ServiceKey skillSchedulerServiceKey() {
    return {::std::string(kSkillSchedulerServiceNamespace), ::std::string(kSkillSchedulerServiceName), {}};
}
} // namespace rosa::behavior::system

namespace rosa::behavior::system::detail {

class SkillSchedulerGatewayProxy final : public ::rosa::behavior::system::SkillScheduler {
   public:
    explicit SkillSchedulerGatewayProxy(::std::shared_ptr<::rosa::context::detail::ContextRuntime> runtime,
                                        ::rosa::service::ServiceKey key, ::rosa::context::ServiceSelector selector);
    ~SkillSchedulerGatewayProxy() override;

    SkillSchedulerGatewayProxy(const SkillSchedulerGatewayProxy&) = delete;
    SkillSchedulerGatewayProxy& operator=(const SkillSchedulerGatewayProxy&) = delete;

    ::async::task<::tl::expected<::rosa::behavior::SkillExecution,
                                 ::rosa::Failure<::rosa::behavior::system::StartSkillError, ::rosa::TransportError>>>
    startSkill(::rosa::behavior::SkillRef skillRef,
               ::tl::optional<::rosa::behavior::JsonDocument> instruction) override;

    ::async::task<::tl::expected<::rosa::behavior::SkillExecution,
                                 ::rosa::Failure<::rosa::behavior::system::RestoreSkillError, ::rosa::TransportError>>>
    restoreSkill(::rosa::behavior::SkillRef skillRef, ::tl::optional<::rosa::behavior::JsonDocument> instruction,
                 ::rosa::behavior::JsonDocument checkpoint) override;

    ::async::task<
        ::tl::expected<void, ::rosa::Failure<::rosa::behavior::system::SkillSchedulingError, ::rosa::TransportError>>>
    pauseSkill(::rosa::behavior::SkillExecutionId executionId) override;

    ::async::task<
        ::tl::expected<void, ::rosa::Failure<::rosa::behavior::system::SkillSchedulingError, ::rosa::TransportError>>>
    resumeSkill(::rosa::behavior::SkillExecutionId executionId) override;

    ::async::task<
        ::tl::expected<void, ::rosa::Failure<::rosa::behavior::system::SkillSchedulingError, ::rosa::TransportError>>>
    clearResumeIntervention(::rosa::behavior::SkillExecutionId executionId) override;

    ::async::task<
        ::tl::expected<void, ::rosa::Failure<::rosa::behavior::system::SkillSchedulingError, ::rosa::TransportError>>>
    stopSkill(::rosa::behavior::SkillExecutionId executionId) override;

    ::async::task<
        ::tl::expected<::std::vector<::rosa::behavior::SkillExecution>, ::rosa::Failure<::rosa::TransportError>>>
    listInFlightSkillExecutions() const override;

    ::async::task<
        ::tl::expected<::tl::optional<::rosa::behavior::SkillExecution>, ::rosa::Failure<::rosa::TransportError>>>
    getInFlightSkillExecution(::rosa::behavior::SkillExecutionId executionId) const override;

    ::rosa::StateView<::rosa::behavior::SkillStatus,
                      ::rosa::Issue<::rosa::behavior::system::SkillObservationError, ::rosa::TransportError>>
    observeSkillStatus(::rosa::behavior::SkillExecutionId executionId) const override;

    ::async::task<
        ::tl::expected<bool, ::rosa::Failure<::rosa::behavior::system::SkillObservationError, ::rosa::TransportError>>>
    queryResumeInterventionRequired(::rosa::behavior::SkillExecutionId executionId) const override;

   public:
    struct Impl;

   private:
    ::std::unique_ptr<Impl> impl_;
};

} // namespace rosa::behavior::system::detail
