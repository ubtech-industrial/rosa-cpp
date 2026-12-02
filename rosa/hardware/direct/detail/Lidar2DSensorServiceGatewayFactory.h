// Hand-written SHM channel binding for Lidar2DSensorService until ts2x
// generates per-channel Traits/Factory output.
#pragma once

#include <rosa/context/Context.h>
#include <rosa/context/detail/ContextRuntime.h>
#include <rosa/context/detail/ServiceHosting.h>
#include <rosa/hardware/detail/HardwarePublicationHosts.h>
#include <rosa/hardware/direct/Lidar2dServant.h>
#include <rosa/hardware/direct/detail/Lidar2DSensorEntity.h>
#include <rosa/hardware/direct/detail/Lidar2DSensorServiceGatewayProxy.h>
#include <rosa/hardware/direct/detail/Lidar2DSensorServiceIceoryx2Host.h>

#include <algorithm>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace rosa::detail {

// The shared-memory channel registers the servant type as its concrete
// implementation and maps it to the direct business interface. Declaring the
// binding makes registerService<direct::Lidar2DSensorService>() return the
// owned instance (the Context keeps the registration) instead of a caller-held
// RAII handle.
template <>
struct ServiceRegistrationTraits<::rosa::hardware::direct::Lidar2DSensorService> {
    using Service = ::rosa::hardware::direct::Lidar2DSensorService;
};

// The direct channel has no gRPC Host. The two channels share the binding
// contract but register independently through Context::registerService.
template <>
struct ServiceHostFactory<::rosa::hardware::direct::Lidar2DSensorService> {
    using Service = ::rosa::hardware::direct::Lidar2DSensorService;

    static ::rosa::service::ServiceKey defaultServiceKey() {
        return ::rosa::hardware::direct::detail::directLidar2DServiceKey();
    }

    // Never used: ServicePublicationFactory<Service> below builds the
    // iceoryx2 publication, and there is no gRPC contract for this type.
    static ::std::unique_ptr<HostedService> create(::std::shared_ptr<Service>) {
        return {};
    }
};

template <>
struct ServicePublicationFactory<::rosa::hardware::direct::Lidar2DSensorService> {
    using Service = ::rosa::hardware::direct::Lidar2DSensorService;
    using Implementation = ::rosa::hardware::direct::Lidar2DSensorServant;

    static ::tl::expected<HostedServices, RegisterFailure> create(::std::shared_ptr<Implementation> servant,
                                                                  const ::rosa::ServiceConstructionContext&) {
        using DataHost = ::rosa::hardware::detail::HardwareDataHost<
            ::rosa::hardware::direct::detail::Lidar2DSensorServiceIceoryx2Host, Implementation>;

        if (!servant) {
            return ::tl::make_unexpected(
                ::rosa::RegisterFailure(::rosa::RegisterError::kInvalidArgument, 0,
                                        "the shared-memory lidar channel only publishes iceoryx2 endpoints"));
        }

        auto dataHost =
            ::std::make_shared<DataHost>(servant, [](const ::std::shared_ptr<Implementation>& implementation) {
                return ::std::make_unique<::rosa::hardware::direct::detail::Lidar2DSensorServiceIceoryx2Host>(
                    implementation);
            });
        HostedServices hosts;
        hosts.push_back(::std::make_unique<::rosa::hardware::detail::Iceoryx2PublicationHost<DataHost>>(
            dataHost, ::std::string(::rosa::hardware::direct::detail::kDirectLidarServiceName)));
        return hosts;
    }

    // A base-interface instance has no way to identify the servant that owns
    // the iceoryx2 host, so this channel refuses it instead of guessing.
    static ::tl::expected<HostedServices, RegisterFailure> create(::std::shared_ptr<Service>,
                                                                  const ::rosa::ServiceConstructionContext&) {
        return ::tl::make_unexpected(
            ::rosa::RegisterFailure(::rosa::RegisterError::kInvalidArgument, 0,
                                    "the shared-memory lidar channel needs a Lidar2DSensorServant implementation"));
    }
};

} // namespace rosa::detail

namespace rosa::context {

template <>
struct ServiceTraits<::rosa::hardware::direct::Lidar2DSensorService> {
    static constexpr ::std::string_view kNamespace = ::rosa::hardware::direct::detail::kDirectLidarServiceNamespace;
    static constexpr ::std::string_view kService = ::rosa::hardware::direct::detail::kDirectLidarServiceName;
    static constexpr ::std::string_view kContract = "rosa.hardware.Lidar2DSensorService";
    static constexpr ::std::string_view kContractVersion = "1";
    static constexpr ::rosa::service::EndpointKind kChannel = ::rosa::service::EndpointKind::kIceoryx2;
    static constexpr ::std::string_view kProtocolFqn = "";
};

} // namespace rosa::context

namespace rosa::context::detail {

template <>
struct GatewayProxyFactory<::rosa::hardware::direct::Lidar2DSensorService> {
    using Service = ::rosa::hardware::direct::Lidar2DSensorService;
    using Proxy = ::rosa::hardware::direct::detail::Lidar2DSensorServiceGatewayProxy;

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

// The on-board single-scanner entity over the shared-memory channel. The id is
// the product sensor id handed to Lidar2DSensorService; it is not a Registry
// instance. Fetching the entity performs no discovery or business request.
template <>
struct EntityFactory<::rosa::hardware::direct::Lidar2DSensor> {
    static ::std::shared_ptr<::rosa::hardware::direct::Lidar2DSensor> create(const Context& context, ::std::string id,
                                                                             ServiceSelector selector) {
        return ::rosa::hardware::direct::detail::makeLidar2DSensorEntity(
            context.getSystemService<::rosa::hardware::direct::Lidar2DSensorService>(::std::move(selector)),
            ::std::move(id));
    }
};

} // namespace rosa::context::detail
