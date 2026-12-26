// Context binding powered by rosa::remote (ServiceBinding + Server + SessionPool + RegistryTargetResolver).
#pragma once

#include <rosa/context/Context.h>
#include <rosa/context/detail/RemoteGateway.h>
#include <rosa/context/detail/RemoteServiceHost.h>
#include <rosa/context/detail/ServiceHosting.h>
#include <rosa/hardware/GripperServiceBinding.h>
#include <rosa/hardware/detail/GripperServiceGatewayProxy.h>

#include <memory>
#include <string>
#include <utility>

namespace rosa::detail {

template <>
struct ServiceHostFactory<::rosa::hardware::GripperService> {
    using Service = ::rosa::hardware::GripperService;

    static ::rosa::service::ServiceKey defaultServiceKey() {
        return ::rosa::hardware::gripperServiceServiceKey();
    }

    static ::std::unique_ptr<HostedService> create(::std::shared_ptr<Service> implementation) {
        return ::std::make_unique<RemoteServiceHost<Service>>(
            ::std::move(implementation), ::rosa::service::EndpointScope::kBaseSubnet,
            ::std::string(::rosa::hardware::kGripperServiceGrpcServiceFqn));
    }
};

} // namespace rosa::detail

namespace rosa::context {

template <>
struct ServiceTraits<::rosa::hardware::GripperService> {
    static constexpr ::std::string_view kNamespace = ::rosa::hardware::kGripperServiceServiceNamespace;
    static constexpr ::std::string_view kService = ::rosa::hardware::kGripperServiceServiceName;
    static constexpr ::std::string_view kContract = ::rosa::hardware::kGripperServiceGrpcServiceFqn;
    static constexpr ::std::string_view kContractVersion = "1";
    static constexpr ::rosa::service::EndpointKind kChannel = ::rosa::service::EndpointKind::kGrpc;
    static constexpr ::std::string_view kProtocolFqn = ::rosa::hardware::kGripperServiceGrpcServiceFqn;
};

} // namespace rosa::context

namespace rosa::context::detail {

template <>
struct GatewayProxyFactory<::rosa::hardware::GripperService> {
    using Service = ::rosa::hardware::GripperService;

    static ::rosa::service::ServiceKey defaultServiceKey() {
        return ::rosa::hardware::gripperServiceServiceKey();
    }

    static ::std::shared_ptr<Service> create(const ::std::shared_ptr<ContextRuntime>& runtime,
                                             ::rosa::service::ServiceKey key, ServiceSelector selector) {
        selector =
            selector.withBinding(::std::string(ServiceTraits<Service>::kContractVersion),
                                 ServiceTraits<Service>::kChannel, ::std::string(ServiceTraits<Service>::kProtocolFqn));
        return makeRemoteGatewayClient<Service>(runtime, ::std::move(key), ::std::move(selector));
    }
};

} // namespace rosa::context::detail
