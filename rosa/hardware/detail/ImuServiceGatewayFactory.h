#pragma once

#include <rosa/context/Context.h>
#include <rosa/context/detail/RemoteGateway.h>
#include <rosa/context/detail/RemoteServiceHost.h>
#include <rosa/context/detail/ServiceHosting.h>
#include <rosa/hardware/ImuServiceBinding.h>
#include <rosa/hardware/detail/ImuEntity.h>
#include <rosa/hardware/detail/ImuServiceGatewayProxy.h>

#include <memory>
#include <string>
#include <utility>

namespace rosa::detail {

template <>
struct ServiceHostFactory<::rosa::hardware::ImuService> {
    using Service = ::rosa::hardware::ImuService;

    static ::rosa::service::ServiceKey defaultServiceKey() {
        return ::rosa::hardware::imuServiceServiceKey();
    }

    static ::std::unique_ptr<HostedService> create(::std::shared_ptr<Service> implementation) {
        return ::std::make_unique<RemoteServiceHost<Service>>(
            ::std::move(implementation), ::rosa::service::EndpointScope::kBaseSubnet,
            ::std::string(::rosa::hardware::kImuServiceGrpcServiceFqn));
    }
};

} // namespace rosa::detail

namespace rosa::context {

template <>
struct ServiceTraits<::rosa::hardware::ImuService> {
    static constexpr ::std::string_view kNamespace = ::rosa::hardware::kImuServiceServiceNamespace;
    static constexpr ::std::string_view kService = ::rosa::hardware::kImuServiceServiceName;
    static constexpr ::std::string_view kContract = ::rosa::hardware::kImuServiceGrpcServiceFqn;
    static constexpr ::std::string_view kContractVersion = "1";
    static constexpr ::rosa::service::EndpointKind kChannel = ::rosa::service::EndpointKind::kGrpc;
    static constexpr ::std::string_view kProtocolFqn = ::rosa::hardware::kImuServiceGrpcServiceFqn;
};

} // namespace rosa::context

namespace rosa::context::detail {

template <>
struct GatewayProxyFactory<::rosa::hardware::ImuService> {
    using Service = ::rosa::hardware::ImuService;

    static ::rosa::service::ServiceKey defaultServiceKey() {
        return ::rosa::hardware::imuServiceServiceKey();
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
struct EntityFactory<::rosa::hardware::Imu> {
    static ::std::shared_ptr<::rosa::hardware::Imu> create(const Context& context, ::std::string id,
                                                           ServiceSelector selector) {
        return ::std::make_shared<::rosa::hardware::detail::ImuEntity>(
            context.getSystemService<::rosa::hardware::ImuService>(::std::move(selector)), ::std::move(id));
    }
};

} // namespace rosa::context::detail
