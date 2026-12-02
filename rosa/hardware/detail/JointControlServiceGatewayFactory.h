// Hand-maintained gRPC transport ownership until ts2x matches.
#pragma once

#include <rosa/context/Context.h>
#include <rosa/context/detail/GrpcServiceHost.h>
#include <rosa/context/detail/ServiceHosting.h>
#include <rosa/hardware/detail/HardwareRemoteRuntime.h>
#include <rosa/hardware/detail/JointControlServiceGatewayProxy.h>
#include <rosa/hardware/detail/JointControlServiceGrpcServantInvoker.h>
#include <rosa/hardware/detail/JointEntity.h>

#include <memory>
#include <optional>
#include <string>
#include <utility>

namespace rosa::detail {

template <>
struct ServiceHostFactory<::rosa::hardware::JointControlService> {
    using Service = ::rosa::hardware::JointControlService;
    using Invoker = ::rosa::hardware::detail::JointControlServiceGrpcServantInvoker;

    static ::rosa::service::ServiceKey defaultServiceKey() {
        return ::rosa::hardware::jointControlServiceServiceKey();
    }

    static ::std::unique_ptr<HostedService> create(::std::shared_ptr<Service> implementation) {
        return ::std::make_unique<GrpcServiceHost<Service, Invoker, ::rosa::hardware::detail::RemoteRuntime>>(
            ::std::move(implementation), "rosa.hardware.grpc.JointControlService",
            ::rosa::service::EndpointScope::kBaseSubnet);
    }
};

} // namespace rosa::detail

namespace rosa::context {

template <>
struct ServiceTraits<::rosa::hardware::JointControlService> {
    static constexpr ::std::string_view kNamespace = ::rosa::hardware::kJointControlServiceServiceNamespace;
    static constexpr ::std::string_view kService = ::rosa::hardware::kJointControlServiceServiceName;
    static constexpr ::std::string_view kContract = ::rosa::hardware::kJointControlServiceGrpcServiceFqn;
    static constexpr ::std::string_view kContractVersion = "1";
    static constexpr ::rosa::service::EndpointKind kChannel = ::rosa::service::EndpointKind::kGrpc;
    static constexpr ::std::string_view kProtocolFqn = ::rosa::hardware::kJointControlServiceGrpcServiceFqn;
};

} // namespace rosa::context

namespace rosa::context::detail {

template <>
struct GatewayProxyFactory<::rosa::hardware::JointControlService> {
    using Service = ::rosa::hardware::JointControlService;
    using Proxy = ::rosa::hardware::detail::JointControlServiceGatewayProxy;

    static ::rosa::service::ServiceKey defaultServiceKey() {
        return ::rosa::hardware::jointControlServiceServiceKey();
    }

    static ::std::shared_ptr<Service> create(const ::std::shared_ptr<ContextRuntime>& runtime,
                                             ::rosa::service::ServiceKey key, ServiceSelector selector) {
        selector =
            selector.withBinding(::std::string(ServiceTraits<Service>::kContractVersion),
                                 ServiceTraits<Service>::kChannel, ::std::string(ServiceTraits<Service>::kProtocolFqn));
        return ::std::make_shared<Proxy>(runtime, ::std::move(key), ::std::move(selector));
    }
};

template <>
struct EntityFactory<::rosa::hardware::Joint> {
    static ::std::shared_ptr<::rosa::hardware::Joint> create(const Context& context, ::std::string id,
                                                             ServiceSelector selector) {
        return ::std::make_shared<::rosa::hardware::detail::JointEntity>(
            context.getSystemService<::rosa::hardware::JointControlService>(::std::move(selector)), ::std::move(id));
    }
};

} // namespace rosa::context::detail
