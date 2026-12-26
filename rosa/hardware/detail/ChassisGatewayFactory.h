// Context binding powered by rosa::remote (ServiceBinding + Server + SessionPool + RegistryTargetResolver).
#pragma once

#include <rosa/context/Context.h>
#include <rosa/context/detail/RemoteGateway.h>
#include <rosa/context/detail/RemoteServiceHost.h>
#include <rosa/context/detail/ServiceHosting.h>
#include <rosa/hardware/ChassisBinding.h>
#include <rosa/hardware/detail/ChassisGatewayProxy.h>

#include <memory>
#include <string>
#include <utility>

namespace rosa::detail {

template <>
struct ServiceHostFactory<::rosa::hardware::Chassis> {
    using Service = ::rosa::hardware::Chassis;

    static ::rosa::service::ServiceKey defaultServiceKey() {
        return ::rosa::hardware::chassisServiceKey();
    }

    static ::std::unique_ptr<HostedService> create(::std::shared_ptr<Service> implementation) {
        return ::std::make_unique<RemoteServiceHost<Service>>(::std::move(implementation),
                                                              ::rosa::service::EndpointScope::kBaseSubnet,
                                                              ::std::string(::rosa::hardware::kChassisGrpcServiceFqn));
    }
};

} // namespace rosa::detail

namespace rosa::context {

template <>
struct ServiceTraits<::rosa::hardware::Chassis> {
    static constexpr ::std::string_view kNamespace = ::rosa::hardware::kChassisServiceNamespace;
    static constexpr ::std::string_view kService = ::rosa::hardware::kChassisServiceName;
    static constexpr ::std::string_view kContract = ::rosa::hardware::kChassisGrpcServiceFqn;
    static constexpr ::std::string_view kContractVersion = "1";
    static constexpr ::rosa::service::EndpointKind kChannel = ::rosa::service::EndpointKind::kGrpc;
    static constexpr ::std::string_view kProtocolFqn = ::rosa::hardware::kChassisGrpcServiceFqn;
};

} // namespace rosa::context

namespace rosa::context::detail {

template <>
struct GatewayProxyFactory<::rosa::hardware::Chassis> {
    using Service = ::rosa::hardware::Chassis;

    static ::rosa::service::ServiceKey defaultServiceKey() {
        return ::rosa::hardware::chassisServiceKey();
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
