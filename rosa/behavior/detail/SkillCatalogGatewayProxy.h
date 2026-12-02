// Hand-written ROSA binding for the generated gRPC client (see GENERATION_NOTES.md).
#pragma once

#include <rosa/behavior/SkillCatalog.h>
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
inline constexpr ::std::string_view kSkillCatalogServiceNamespace = "behavior.grpc";
inline constexpr ::std::string_view kSkillCatalogServiceName = "SkillCatalog";
inline constexpr ::std::string_view kSkillCatalogGrpcServiceFqn = "rosa.behavior.grpc.SkillCatalog";

inline ::rosa::service::ServiceKey skillCatalogServiceKey() {
    return {::std::string(kSkillCatalogServiceNamespace), ::std::string(kSkillCatalogServiceName), {}};
}
} // namespace rosa::behavior

namespace rosa::behavior::detail {

class SkillCatalogGatewayProxy final : public ::rosa::behavior::SkillCatalog {
   public:
    explicit SkillCatalogGatewayProxy(::std::shared_ptr<::rosa::context::detail::ContextRuntime> runtime,
                                      ::rosa::service::ServiceKey key, ::rosa::context::ServiceSelector selector);
    ~SkillCatalogGatewayProxy() override;

    SkillCatalogGatewayProxy(const SkillCatalogGatewayProxy&) = delete;
    SkillCatalogGatewayProxy& operator=(const SkillCatalogGatewayProxy&) = delete;

    ::async::task<::tl::expected<::std::vector<::rosa::behavior::QualifiedSkillMetadata>,
                                 ::rosa::Failure<::rosa::TransportError>>>
    listSkills(::tl::optional<::std::unordered_set<::std::string>> tags) const override;

    ::async::task<::tl::expected<::std::vector<::rosa::behavior::QualifiedSkillMetadata>,
                                 ::rosa::Failure<::rosa::TransportError>>>
    listSkillVersions(::rosa::behavior::SkillKey skillKey) const override;

    ::async::task<::tl::expected<::tl::optional<::rosa::behavior::QualifiedSkillMetadata>,
                                 ::rosa::Failure<::rosa::TransportError>>>
    getSkill(::rosa::behavior::SkillRef skillRef) const override;

   public:
    struct Impl;

   private:
    ::std::unique_ptr<Impl> impl_;
};

} // namespace rosa::behavior::detail
