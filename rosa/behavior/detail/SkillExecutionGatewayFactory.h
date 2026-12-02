// Hand-maintained gRPC transport ownership until ts2x matches.
#pragma once

#include <rosa/behavior/detail/BehaviorRemoteRuntime.h>
#include <rosa/behavior/detail/SkillExecutionGatewayGrpcServantInvoker.h>
#include <rosa/behavior/detail/SkillExecutionGatewayProxy.h>
#include <rosa/context/Context.h>
#include <rosa/context/detail/GrpcServiceHost.h>
#include <rosa/context/detail/ServiceHosting.h>

#include <memory>
#include <optional>
#include <string>
#include <utility>

namespace rosa::detail {

template <>
struct ServiceHostFactory<::rosa::behavior::detail::SkillExecutionGateway> {
    using Service = ::rosa::behavior::detail::SkillExecutionGateway;
    using Invoker = ::rosa::behavior::detail::SkillExecutionGatewayGrpcServantInvoker;

    static ::rosa::service::ServiceKey defaultServiceKey() {
        return ::rosa::behavior::skillExecutionGatewayServiceKey();
    }

    static ::std::unique_ptr<HostedService> create(::std::shared_ptr<Service> implementation) {
        return ::std::make_unique<GrpcServiceHost<Service, Invoker, ::rosa::behavior::detail::RemoteRuntime>>(
            ::std::move(implementation), "rosa.behavior.grpc.SkillExecutionGateway",
            ::rosa::service::EndpointScope::kBaseSubnet);
    }
};

// The Behavior runtime owns the execution gateway; the provider binding
// publishes that runtime-owned object.
template <>
struct ServiceFactory<::rosa::behavior::detail::SkillExecutionGateway> {
    static ::tl::expected<ServiceCreation<::rosa::behavior::detail::SkillExecutionGateway>, RegisterFailure> create(
        const ::rosa::ServiceConstructionContext& context, const RegistrationOptions& options,
        ::std::shared_ptr<::rosa::behavior::detail::SkillExecutionGateway> implementation) {
        return publishService<::rosa::behavior::detail::SkillExecutionGateway>(context, options,
                                                                               ::std::move(implementation));
    }
};

} // namespace rosa::detail

namespace rosa::context {

template <>
struct ServiceTraits<::rosa::behavior::detail::SkillExecutionGateway> {
    static constexpr ::std::string_view kNamespace = ::rosa::behavior::kSkillExecutionGatewayServiceNamespace;
    static constexpr ::std::string_view kService = ::rosa::behavior::kSkillExecutionGatewayServiceName;
    static constexpr ::std::string_view kContract = ::rosa::behavior::kSkillExecutionGatewayGrpcServiceFqn;
    static constexpr ::std::string_view kContractVersion = "1";
    static constexpr ::rosa::service::EndpointKind kChannel = ::rosa::service::EndpointKind::kGrpc;
    static constexpr ::std::string_view kProtocolFqn = ::rosa::behavior::kSkillExecutionGatewayGrpcServiceFqn;
};

} // namespace rosa::context

namespace rosa::context::detail {

template <>
struct GatewayProxyFactory<::rosa::behavior::detail::SkillExecutionGateway> {
    using Service = ::rosa::behavior::detail::SkillExecutionGateway;
    using Proxy = ::rosa::behavior::detail::SkillExecutionGatewayProxy;

    static ::rosa::service::ServiceKey defaultServiceKey() {
        return ::rosa::behavior::skillExecutionGatewayServiceKey();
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
