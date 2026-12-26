#pragma once

#include <rosa/context/Context.h>
#include <rosa/context/detail/ContextRuntime.h>
#include <rosa/context/detail/ServiceHosting.h>
#include <rosa/hardware/detail/HardwarePublicationHosts.h>
#include <rosa/hardware/direct/Lidar2dServant.h>
#include <rosa/hardware/direct/detail/Lidar2DEntity.h>
#include <rosa/hardware/direct/detail/Lidar2DServiceGatewayProxy.h>
#include <rosa/hardware/direct/detail/Lidar2DServiceIceoryx2Host.h>

#include <memory>
#include <string>
#include <utility>

namespace rosa::detail {

template <>
struct ServiceRegistrationTraits<::rosa::hardware::direct::Lidar2DService> {
    using Service = ::rosa::hardware::direct::Lidar2DService;
};

template <>
struct ServiceHostFactory<::rosa::hardware::direct::Lidar2DService> {
    using Service = ::rosa::hardware::direct::Lidar2DService;

    static ::rosa::service::ServiceKey defaultServiceKey() {
        return ::rosa::hardware::direct::detail::directLidar2DServiceKey();
    }

    static ::std::unique_ptr<HostedService> create(::std::shared_ptr<Service>) {
        return {};
    }
};

template <>
struct ServicePublicationFactory<::rosa::hardware::direct::Lidar2DService> {
    using Service = ::rosa::hardware::direct::Lidar2DService;
    using Implementation = ::rosa::hardware::direct::Lidar2DServant;

    static ::tl::expected<HostedServices, RegisterFailure> create(::std::shared_ptr<Implementation> servant,
                                                                  const ::rosa::ServiceConstructionContext&) {
        using DataHost =
            ::rosa::hardware::detail::HardwareDataHost<::rosa::hardware::direct::detail::Lidar2DServiceIceoryx2Host,
                                                       Implementation>;

        if (!servant) {
            return ::tl::make_unexpected(
                ::rosa::RegisterFailure(::rosa::RegisterError::kInvalidArgument, 0,
                                        "the shared-memory lidar channel only publishes iceoryx2 endpoints"));
        }

        auto dataHost =
            ::std::make_shared<DataHost>(servant, [](const ::std::shared_ptr<Implementation>& implementation) {
                return ::std::make_unique<::rosa::hardware::direct::detail::Lidar2DServiceIceoryx2Host>(implementation);
            });
        HostedServices hosts;
        hosts.push_back(::std::make_unique<::rosa::hardware::detail::Iceoryx2PublicationHost<DataHost>>(
            dataHost, ::std::string(::rosa::hardware::direct::detail::kDirectLidarServiceName)));
        return hosts;
    }

    static ::tl::expected<HostedServices, RegisterFailure> create(::std::shared_ptr<Service>,
                                                                  const ::rosa::ServiceConstructionContext&) {
        return ::tl::make_unexpected(
            ::rosa::RegisterFailure(::rosa::RegisterError::kInvalidArgument, 0,
                                    "the shared-memory lidar channel needs a Lidar2DServant implementation"));
    }
};

} // namespace rosa::detail

namespace rosa::context {

template <>
struct ServiceTraits<::rosa::hardware::direct::Lidar2DService> {
    static constexpr ::std::string_view kNamespace = ::rosa::hardware::direct::detail::kDirectLidarServiceNamespace;
    static constexpr ::std::string_view kService = ::rosa::hardware::direct::detail::kDirectLidarServiceName;
    static constexpr ::std::string_view kContract = "rosa.hardware.Lidar2DService";
    static constexpr ::std::string_view kContractVersion = "1";
    static constexpr ::rosa::service::EndpointKind kChannel = ::rosa::service::EndpointKind::kIceoryx2;
    static constexpr ::std::string_view kProtocolFqn = "";
};

} // namespace rosa::context

namespace rosa::context::detail {

template <>
struct GatewayProxyFactory<::rosa::hardware::direct::Lidar2DService> {
    using Service = ::rosa::hardware::direct::Lidar2DService;
    using Proxy = ::rosa::hardware::direct::detail::Lidar2DServiceGatewayProxy;

    static ::rosa::service::ServiceKey defaultServiceKey() {
        return ::rosa::hardware::direct::detail::directLidar2DServiceKey();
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
struct EntityFactory<::rosa::hardware::direct::Lidar2D> {
    static ::std::shared_ptr<::rosa::hardware::direct::Lidar2D> create(const Context& context, ::std::string id,
                                                                       ServiceSelector selector) {
        return ::rosa::hardware::direct::detail::makeLidar2DEntity(
            context.getSystemService<::rosa::hardware::direct::Lidar2DService>(::std::move(selector)), ::std::move(id));
    }
};

} // namespace rosa::context::detail
