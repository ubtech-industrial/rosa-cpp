// Hand-written ROSA binding for the generated gRPC client (see GENERATION_NOTES.md).
#pragma once

#include <rosa/behavior/detail/SkillRegistry.h>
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
inline constexpr ::std::string_view kSkillRegistryServiceNamespace = "behavior.grpc";
inline constexpr ::std::string_view kSkillRegistryServiceName = "SkillRegistry";
inline constexpr ::std::string_view kSkillRegistryGrpcServiceFqn = "rosa.behavior.grpc.SkillRegistry";

inline ::rosa::service::ServiceKey skillRegistryServiceKey() {
    return {::std::string(kSkillRegistryServiceNamespace), ::std::string(kSkillRegistryServiceName), {}};
}
} // namespace rosa::behavior

namespace rosa::behavior::detail {

class SkillRegistryGatewayProxy final : public ::rosa::behavior::detail::SkillRegistry {
   public:
    explicit SkillRegistryGatewayProxy(::std::shared_ptr<::rosa::context::detail::ContextRuntime> runtime,
                                       ::rosa::service::ServiceKey key, ::rosa::context::ServiceSelector selector);
    ~SkillRegistryGatewayProxy() override;

    SkillRegistryGatewayProxy(const SkillRegistryGatewayProxy&) = delete;
    SkillRegistryGatewayProxy& operator=(const SkillRegistryGatewayProxy&) = delete;

    ::async::task<::tl::expected<
        ::std::string, ::rosa::Failure<::rosa::behavior::detail::RegisterSkillsError, ::rosa::TransportError>>>
    registerSkills(::std::vector<::rosa::behavior::QualifiedSkillMetadata> skills) override;

    ::async::task<::tl::expected<
        ::std::string, ::rosa::Failure<::rosa::behavior::detail::ResumeSkillHostSessionError, ::rosa::TransportError>>>
    resumeSession(::rosa::behavior::SkillHostSessionId sessionId) override;

    ::async::task<
        ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::UnregisterSkillsError, ::rosa::TransportError>>>
    unregisterSkills(::rosa::behavior::SkillHostSessionId sessionId) override;

   public:
    struct Impl;

   private:
    ::std::unique_ptr<Impl> impl_;
};

} // namespace rosa::behavior::detail
