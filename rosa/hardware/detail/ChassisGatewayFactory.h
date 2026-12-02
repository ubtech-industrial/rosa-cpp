// Hand-maintained gRPC transport ownership until ts2x matches.
#pragma once

#include <rosa/context/Context.h>
#include <rosa/context/detail/GrpcServiceHost.h>
#include <rosa/context/detail/ServiceHosting.h>
#include <rosa/hardware/detail/ChassisGatewayProxy.h>
#include <rosa/hardware/detail/ChassisGrpcServantInvoker.h>
#include <rosa/hardware/detail/HardwareRemoteRuntime.h>

#include <memory>
#include <optional>
#include <string>
#include <utility>

namespace rosa::detail {

template <>
struct ServiceHostFactory<::rosa::hardware::Chassis> {
    using Service = ::rosa::hardware::Chassis;
    using Invoker = ::rosa::hardware::detail::ChassisGrpcServantInvoker;

    static ::rosa::service::ServiceKey defaultServiceKey() {
        return ::rosa::hardware::chassisServiceKey();
    }

    static ::std::unique_ptr<HostedService> create(::std::shared_ptr<Service> implementation) {
        return ::std::make_unique<GrpcServiceHost<Service, Invoker, ::rosa::hardware::detail::RemoteRuntime>>(
            ::std::move(implementation), "rosa.hardware.grpc.Chassis", ::rosa::service::EndpointScope::kBaseSubnet);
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
    using Proxy = ::rosa::hardware::detail::ChassisGatewayProxy;

    static ::rosa::service::ServiceKey defaultServiceKey() {
        return ::rosa::hardware::chassisServiceKey();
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
