// Hand-maintained gRPC transport ownership until ts2x matches.
#pragma once

#include <rosa/behavior/detail/BehaviorRemoteRuntime.h>
#include <rosa/behavior/detail/SkillHostGatewayProxy.h>
#include <rosa/behavior/detail/SkillHostGrpcServantInvoker.h>
#include <rosa/context/Context.h>
#include <rosa/context/detail/GrpcServiceHost.h>
#include <rosa/context/detail/ServiceHosting.h>

#include <memory>
#include <optional>
#include <string>
#include <utility>

namespace rosa::detail {

template <>
struct ServiceHostFactory<::rosa::behavior::detail::SkillHost> {
    using Service = ::rosa::behavior::detail::SkillHost;
    using Invoker = ::rosa::behavior::detail::SkillHostGrpcServantInvoker;

    static ::rosa::service::ServiceKey defaultServiceKey() {
        return ::rosa::behavior::skillHostServiceKey();
    }

    static ::std::unique_ptr<HostedService> create(::std::shared_ptr<Service> implementation) {
        return ::std::make_unique<GrpcServiceHost<Service, Invoker, ::rosa::behavior::detail::RemoteRuntime>>(
            ::std::move(implementation), "rosa.behavior.grpc.SkillHost", ::rosa::service::EndpointScope::kBaseSubnet);
    }
};

// The Skill registry creates and owns the SkillHost object; the provider
// binding publishes that runtime-owned object. The specialization lives in the
// binding header so every provider TU that calls registerService<SkillHost>
// sees it.
template <>
struct ServiceFactory<::rosa::behavior::detail::SkillHost> {
    static ::tl::expected<ServiceCreation<::rosa::behavior::detail::SkillHost>, RegisterFailure> create(
        const ::rosa::ServiceConstructionContext& context, const RegistrationOptions& options,
        ::std::shared_ptr<::rosa::behavior::detail::SkillHost> host) {
        return publishService<::rosa::behavior::detail::SkillHost>(context, options, ::std::move(host));
    }
};

} // namespace rosa::detail

namespace rosa::context {

template <>
struct ServiceTraits<::rosa::behavior::detail::SkillHost> {
    static constexpr ::std::string_view kNamespace = ::rosa::behavior::kSkillHostServiceNamespace;
    static constexpr ::std::string_view kService = ::rosa::behavior::kSkillHostServiceName;
    static constexpr ::std::string_view kContract = ::rosa::behavior::kSkillHostGrpcServiceFqn;
    static constexpr ::std::string_view kContractVersion = "1";
    static constexpr ::rosa::service::EndpointKind kChannel = ::rosa::service::EndpointKind::kGrpc;
    static constexpr ::std::string_view kProtocolFqn = ::rosa::behavior::kSkillHostGrpcServiceFqn;
};

} // namespace rosa::context

namespace rosa::context::detail {

template <>
struct GatewayProxyFactory<::rosa::behavior::detail::SkillHost> {
    using Service = ::rosa::behavior::detail::SkillHost;
    using Proxy = ::rosa::behavior::detail::SkillHostGatewayProxy;

    static ::rosa::service::ServiceKey defaultServiceKey() {
        return ::rosa::behavior::skillHostServiceKey();
    }

    static ::std::shared_ptr<Service> create(const ::std::shared_ptr<ContextRuntime>& runtime,
                                             ::rosa::service::ServiceKey key, ServiceSelector selector) {
        selector =
            selector.withBinding(::std::string(ServiceTraits<Service>::kContractVersion),
                                 ServiceTraits<Service>::kChannel, ::std::string(ServiceTraits<Service>::kProtocolFqn));
        return ::std::make_shared<Proxy>(runtime, ::std::move(key), ::std::move(selector));
    }
};

} // namespace rosa::context::detail
