#pragma once

#include <rosa/context/Context.h>
#include <rosa/context/detail/RemoteGateway.h>
#include <rosa/context/detail/RemoteServiceHost.h>
#include <rosa/context/detail/ServiceHosting.h>
#include <rosa/hardware/Lidar2DServiceBinding.h>
#include <rosa/hardware/detail/Lidar2DEntity.h>
#include <rosa/hardware/detail/Lidar2DServiceGatewayProxy.h>

#include <memory>
#include <string>
#include <utility>

namespace rosa::detail {

template <>
struct ServiceHostFactory<::rosa::hardware::Lidar2DService> {
    using Service = ::rosa::hardware::Lidar2DService;

    static ::rosa::service::ServiceKey defaultServiceKey() {
        return ::rosa::hardware::lidar2DServiceServiceKey();
    }

    static ::std::unique_ptr<HostedService> create(::std::shared_ptr<Service> implementation) {
        return ::std::make_unique<RemoteServiceHost<Service>>(
            ::std::move(implementation), ::rosa::service::EndpointScope::kBaseSubnet,
            ::std::string(::rosa::hardware::kLidar2DServiceGrpcServiceFqn));
    }
};

} // namespace rosa::detail

namespace rosa::context {

template <>
struct ServiceTraits<::rosa::hardware::Lidar2DService> {
    static constexpr ::std::string_view kNamespace = ::rosa::hardware::kLidar2DServiceServiceNamespace;
    static constexpr ::std::string_view kService = ::rosa::hardware::kLidar2DServiceServiceName;
    static constexpr ::std::string_view kContract = ::rosa::hardware::kLidar2DServiceGrpcServiceFqn;
    static constexpr ::std::string_view kContractVersion = "1";
    static constexpr ::rosa::service::EndpointKind kChannel = ::rosa::service::EndpointKind::kGrpc;
    static constexpr ::std::string_view kProtocolFqn = ::rosa::hardware::kLidar2DServiceGrpcServiceFqn;
};

} // namespace rosa::context

namespace rosa::context::detail {

template <>
struct GatewayProxyFactory<::rosa::hardware::Lidar2DService> {
    using Service = ::rosa::hardware::Lidar2DService;

    static ::rosa::service::ServiceKey defaultServiceKey() {
        return ::rosa::hardware::lidar2DServiceServiceKey();
    }

    static ::std::shared_ptr<Service> create(const ::std::shared_ptr<ContextRuntime>& runtime,
                                             ::rosa::service::ServiceKey key, ServiceSelector selector) {
        selector =
            selector.withBinding(::std::string(ServiceTraits<Service>::kContractVersion),
                                 ServiceTraits<Service>::kChannel, ::std::string(ServiceTraits<Service>::kProtocolFqn));
        return makeRemoteGatewayClient<Service>(runtime, ::std::move(key), ::std::move(selector));
    }
};

template <>
struct EntityFactory<::rosa::hardware::Lidar2D> {
    static ::std::shared_ptr<::rosa::hardware::Lidar2D> create(const Context& context, ::std::string id,
                                                               ServiceSelector selector) {
        return ::std::make_shared<::rosa::hardware::detail::Lidar2DEntity>(
            context.getSystemService<::rosa::hardware::Lidar2DService>(::std::move(selector)), ::std::move(id));
    }
};

} // namespace rosa::context::detail
