// Context binding powered by rosa::remote (ServiceBinding + Server + SessionPool + RegistryTargetResolver).
#pragma once

#include <rosa/context/Context.h>
#include <rosa/context/detail/RemoteGateway.h>
#include <rosa/context/detail/RemoteServiceHost.h>
#include <rosa/context/detail/ServiceHosting.h>
#include <rosa/hardware/CameraServiceBinding.h>
#include <rosa/hardware/detail/CameraEntity.h>
#include <rosa/hardware/detail/CameraServiceGatewayProxy.h>

#include <memory>
#include <string>
#include <utility>

namespace rosa::detail {

template <>
struct ServiceHostFactory<::rosa::hardware::CameraService> {
    using Service = ::rosa::hardware::CameraService;

    static ::rosa::service::ServiceKey defaultServiceKey() {
        return ::rosa::hardware::cameraServiceServiceKey();
    }

    static ::std::unique_ptr<HostedService> create(::std::shared_ptr<Service> implementation) {
        return ::std::make_unique<RemoteServiceHost<Service>>(
            ::std::move(implementation), ::rosa::service::EndpointScope::kBaseSubnet,
            ::std::string(::rosa::hardware::kCameraServiceGrpcServiceFqn));
    }
};

} // namespace rosa::detail

namespace rosa::context {

template <>
struct ServiceTraits<::rosa::hardware::CameraService> {
    static constexpr ::std::string_view kNamespace = ::rosa::hardware::kCameraServiceServiceNamespace;
    static constexpr ::std::string_view kService = ::rosa::hardware::kCameraServiceServiceName;
    static constexpr ::std::string_view kContract = ::rosa::hardware::kCameraServiceGrpcServiceFqn;
    static constexpr ::std::string_view kContractVersion = "1";
    static constexpr ::rosa::service::EndpointKind kChannel = ::rosa::service::EndpointKind::kGrpc;
    static constexpr ::std::string_view kProtocolFqn = ::rosa::hardware::kCameraServiceGrpcServiceFqn;
};

} // namespace rosa::context

namespace rosa::context::detail {

template <>
struct GatewayProxyFactory<::rosa::hardware::CameraService> {
    using Service = ::rosa::hardware::CameraService;

    static ::rosa::service::ServiceKey defaultServiceKey() {
        return ::rosa::hardware::cameraServiceServiceKey();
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
struct EntityFactory<::rosa::hardware::Camera> {
    static ::std::shared_ptr<::rosa::hardware::Camera> create(const Context& context, ::std::string id,
                                                              ServiceSelector selector) {
        return ::std::make_shared<::rosa::hardware::detail::CameraEntity>(
            context.getSystemService<::rosa::hardware::CameraService>(::std::move(selector)), ::std::move(id));
    }
};

} // namespace rosa::context::detail
