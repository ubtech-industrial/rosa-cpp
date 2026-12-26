#pragma once

#include <rosa/context/Context.h>
#include <rosa/context/detail/RemoteGateway.h>
#include <rosa/context/detail/RemoteServiceHost.h>
#include <rosa/context/detail/ServiceHosting.h>

#include "rosa/robot/RobotStateSourceBinding.h"
#include "rosa/robot/detail/RobotStateSourceGatewayProxy.h"

namespace rosa::detail {

template <>
struct ServiceHostFactory<::rosa::robot::RobotStateSource> {
    using Service = ::rosa::robot::RobotStateSource;

    static ::rosa::service::ServiceKey defaultServiceKey() {
        return ::rosa::robot::robotStateSourceServiceKey();
    }

    static ::std::unique_ptr<HostedService> create(::std::shared_ptr<Service> implementation) {
        return ::std::make_unique<RemoteServiceHost<Service>>(
            ::std::move(implementation), ::rosa::service::EndpointScope::kBaseSubnet,
            ::std::string(::rosa::robot::kRobotStateSourceGrpcServiceFqn));
    }
};

template <>
struct ServiceFactory<::rosa::robot::RobotStateSource> {
    static ::tl::expected<ServiceCreation<::rosa::robot::RobotStateSource>, RegisterFailure> create(
        const ::rosa::ServiceConstructionContext& context, const RegistrationOptions& options,
        ::std::shared_ptr<::rosa::robot::RobotStateSource> implementation) {
        return publishService<::rosa::robot::RobotStateSource>(context, options, ::std::move(implementation));
    }
};

} // namespace rosa::detail

namespace rosa::context {

template <>
struct ServiceTraits<::rosa::robot::RobotStateSource> {
    static constexpr ::std::string_view kNamespace = ::rosa::robot::kRobotStateSourceServiceNamespace;
    static constexpr ::std::string_view kService = ::rosa::robot::kRobotStateSourceServiceName;
    static constexpr ::std::string_view kContract = ::rosa::robot::kRobotStateSourceGrpcServiceFqn;
    static constexpr ::std::string_view kContractVersion = "1";
    static constexpr ::rosa::service::EndpointKind kChannel = ::rosa::service::EndpointKind::kGrpc;
    static constexpr ::std::string_view kProtocolFqn = ::rosa::robot::kRobotStateSourceGrpcServiceFqn;
};

} // namespace rosa::context

namespace rosa::context::detail {

template <>
struct GatewayProxyFactory<::rosa::robot::RobotStateSource> {
    using Service = ::rosa::robot::RobotStateSource;

    static ::rosa::service::ServiceKey defaultServiceKey() {
        return ::rosa::robot::robotStateSourceServiceKey();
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
