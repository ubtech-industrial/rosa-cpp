// Hand-maintained gRPC transport ownership until ts2x matches.
#pragma once

#include <rosa/context/Context.h>
#include <rosa/context/detail/GrpcServiceHost.h>
#include <rosa/context/detail/ServiceHosting.h>
#include <rosa/hardware/detail/HardwareRemoteRuntime.h>
#include <rosa/hardware/detail/Lidar2DSensorEntity.h>
#include <rosa/hardware/detail/Lidar2DSensorServiceGatewayProxy.h>
#include <rosa/hardware/detail/Lidar2DSensorServiceGrpcServantInvoker.h>

#include <memory>
#include <optional>
#include <string>
#include <utility>

namespace rosa::detail {

template <>
struct ServiceHostFactory<::rosa::hardware::Lidar2DSensorService> {
    using Service = ::rosa::hardware::Lidar2DSensorService;
    using Invoker = ::rosa::hardware::detail::Lidar2DSensorServiceGrpcServantInvoker;

    static ::rosa::service::ServiceKey defaultServiceKey() {
        return ::rosa::hardware::lidar2DSensorServiceServiceKey();
    }

    static ::std::unique_ptr<HostedService> create(::std::shared_ptr<Service> implementation) {
        return ::std::make_unique<GrpcServiceHost<Service, Invoker, ::rosa::hardware::detail::RemoteRuntime>>(
            ::std::move(implementation), "rosa.hardware.grpc.Lidar2DSensorService",
            ::rosa::service::EndpointScope::kBaseSubnet);
    }
};

} // namespace rosa::detail

namespace rosa::context {

template <>
struct ServiceTraits<::rosa::hardware::Lidar2DSensorService> {
    static constexpr ::std::string_view kNamespace = ::rosa::hardware::kLidar2DSensorServiceServiceNamespace;
    static constexpr ::std::string_view kService = ::rosa::hardware::kLidar2DSensorServiceServiceName;
    static constexpr ::std::string_view kContract = ::rosa::hardware::kLidar2DSensorServiceGrpcServiceFqn;
    static constexpr ::std::string_view kContractVersion = "1";
    static constexpr ::rosa::service::EndpointKind kChannel = ::rosa::service::EndpointKind::kGrpc;
    static constexpr ::std::string_view kProtocolFqn = ::rosa::hardware::kLidar2DSensorServiceGrpcServiceFqn;
};

} // namespace rosa::context

namespace rosa::context::detail {

template <>
struct GatewayProxyFactory<::rosa::hardware::Lidar2DSensorService> {
    using Service = ::rosa::hardware::Lidar2DSensorService;
    using Proxy = ::rosa::hardware::detail::Lidar2DSensorServiceGatewayProxy;

    static ::rosa::service::ServiceKey defaultServiceKey() {
        return ::rosa::hardware::lidar2DSensorServiceServiceKey();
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
struct EntityFactory<::rosa::hardware::Lidar2DSensor> {
    static ::std::shared_ptr<::rosa::hardware::Lidar2DSensor> create(const Context& context, ::std::string id,
                                                                     ServiceSelector selector) {
        return ::std::make_shared<::rosa::hardware::detail::Lidar2DSensorEntity>(
            context.getSystemService<::rosa::hardware::Lidar2DSensorService>(::std::move(selector)), ::std::move(id));
    }
};

} // namespace rosa::context::detail
