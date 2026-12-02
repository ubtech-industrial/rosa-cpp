// Hand-maintained gRPC transport ownership until ts2x matches.
#pragma once

#include <rosa/behavior/detail/BehaviorRemoteRuntime.h>
#include <rosa/behavior/detail/SkillRegistryGatewayProxy.h>
#include <rosa/behavior/detail/SkillRegistryGrpcServantInvoker.h>
#include <rosa/context/Context.h>
#include <rosa/context/detail/GrpcServiceHost.h>
#include <rosa/context/detail/ServiceHosting.h>

#include <memory>
#include <optional>
#include <string>
#include <utility>

namespace rosa::detail {

template <>
struct ServiceHostFactory<::rosa::behavior::detail::SkillRegistry> {
    using Service = ::rosa::behavior::detail::SkillRegistry;
    using Invoker = ::rosa::behavior::detail::SkillRegistryGrpcServantInvoker;

    static ::rosa::service::ServiceKey defaultServiceKey() {
        return ::rosa::behavior::skillRegistryServiceKey();
    }

    static ::std::unique_ptr<HostedService> create(::std::shared_ptr<Service> implementation) {
        return ::std::make_unique<GrpcServiceHost<Service, Invoker, ::rosa::behavior::detail::RemoteRuntime>>(
            ::std::move(implementation), "rosa.behavior.grpc.SkillRegistry",
            ::rosa::service::EndpointScope::kBaseSubnet);
    }
};

// The Behavior runtime owns the registry implementation; the provider binding
// publishes that runtime-owned object.
template <>
struct ServiceFactory<::rosa::behavior::detail::SkillRegistry> {
    static ::tl::expected<ServiceCreation<::rosa::behavior::detail::SkillRegistry>, RegisterFailure> create(
        const ::rosa::ServiceConstructionContext& context, const RegistrationOptions& options,
        ::std::shared_ptr<::rosa::behavior::detail::SkillRegistry> implementation) {
        return publishService<::rosa::behavior::detail::SkillRegistry>(context, options, ::std::move(implementation));
    }
};

} // namespace rosa::detail

namespace rosa::context {

template <>
struct ServiceTraits<::rosa::behavior::detail::SkillRegistry> {
    static constexpr ::std::string_view kNamespace = ::rosa::behavior::kSkillRegistryServiceNamespace;
    static constexpr ::std::string_view kService = ::rosa::behavior::kSkillRegistryServiceName;
    static constexpr ::std::string_view kContract = ::rosa::behavior::kSkillRegistryGrpcServiceFqn;
    static constexpr ::std::string_view kContractVersion = "1";
    static constexpr ::rosa::service::EndpointKind kChannel = ::rosa::service::EndpointKind::kGrpc;
    static constexpr ::std::string_view kProtocolFqn = ::rosa::behavior::kSkillRegistryGrpcServiceFqn;
};

} // namespace rosa::context

namespace rosa::context::detail {

template <>
struct GatewayProxyFactory<::rosa::behavior::detail::SkillRegistry> {
    using Service = ::rosa::behavior::detail::SkillRegistry;
    using Proxy = ::rosa::behavior::detail::SkillRegistryGatewayProxy;

    static ::rosa::service::ServiceKey defaultServiceKey() {
        return ::rosa::behavior::skillRegistryServiceKey();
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
