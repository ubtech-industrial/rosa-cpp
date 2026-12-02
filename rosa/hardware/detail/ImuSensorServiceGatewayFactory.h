// Hand-maintained gRPC transport ownership until ts2x matches.
#pragma once

#include <rosa/context/Context.h>
#include <rosa/context/detail/GrpcServiceHost.h>
#include <rosa/context/detail/ServiceHosting.h>
#include <rosa/hardware/detail/HardwareRemoteRuntime.h>
#include <rosa/hardware/detail/ImuSensorEntity.h>
#include <rosa/hardware/detail/ImuSensorServiceGatewayProxy.h>
#include <rosa/hardware/detail/ImuSensorServiceGrpcServantInvoker.h>

#include <memory>
#include <optional>
#include <string>
#include <utility>

namespace rosa::detail {

template <>
struct ServiceHostFactory<::rosa::hardware::ImuSensorService> {
    using Service = ::rosa::hardware::ImuSensorService;
    using Invoker = ::rosa::hardware::detail::ImuSensorServiceGrpcServantInvoker;

    static ::rosa::service::ServiceKey defaultServiceKey() {
        return ::rosa::hardware::imuSensorServiceServiceKey();
    }

    static ::std::unique_ptr<HostedService> create(::std::shared_ptr<Service> implementation) {
        return ::std::make_unique<GrpcServiceHost<Service, Invoker, ::rosa::hardware::detail::RemoteRuntime>>(
            ::std::move(implementation), "rosa.hardware.grpc.ImuSensorService",
            ::rosa::service::EndpointScope::kBaseSubnet);
    }
};

} // namespace rosa::detail

namespace rosa::context {

template <>
struct ServiceTraits<::rosa::hardware::ImuSensorService> {
    static constexpr ::std::string_view kNamespace = ::rosa::hardware::kImuSensorServiceServiceNamespace;
    static constexpr ::std::string_view kService = ::rosa::hardware::kImuSensorServiceServiceName;
    static constexpr ::std::string_view kContract = ::rosa::hardware::kImuSensorServiceGrpcServiceFqn;
    static constexpr ::std::string_view kContractVersion = "1";
    static constexpr ::rosa::service::EndpointKind kChannel = ::rosa::service::EndpointKind::kGrpc;
    static constexpr ::std::string_view kProtocolFqn = ::rosa::hardware::kImuSensorServiceGrpcServiceFqn;
};

} // namespace rosa::context

namespace rosa::context::detail {

template <>
struct GatewayProxyFactory<::rosa::hardware::ImuSensorService> {
    using Service = ::rosa::hardware::ImuSensorService;
    using Proxy = ::rosa::hardware::detail::ImuSensorServiceGatewayProxy;

    static ::rosa::service::ServiceKey defaultServiceKey() {
        return ::rosa::hardware::imuSensorServiceServiceKey();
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
struct EntityFactory<::rosa::hardware::ImuSensor> {
    static ::std::shared_ptr<::rosa::hardware::ImuSensor> create(const Context& context, ::std::string id,
                                                                 ServiceSelector selector) {
        return ::std::make_shared<::rosa::hardware::detail::ImuSensorEntity>(
            context.getSystemService<::rosa::hardware::ImuSensorService>(::std::move(selector)), ::std::move(id));
    }
};

} // namespace rosa::context::detail
