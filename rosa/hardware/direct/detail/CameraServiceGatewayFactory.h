// Hand-written SHM channel binding for the camera until ts2x generates
// per-channel Traits/Factory output.
#pragma once

#include <rosa/context/Context.h>
#include <rosa/context/detail/ContextRuntime.h>
#include <rosa/context/detail/ServiceHosting.h>
#include <rosa/hardware/detail/HardwarePublicationHosts.h>
#include <rosa/hardware/direct/CameraServant.h>
#include <rosa/hardware/direct/detail/CameraEntity.h>
#include <rosa/hardware/direct/detail/CameraServiceGatewayProxy.h>
#include <rosa/hardware/direct/detail/CameraServiceIceoryx2Host.h>

#include <memory>
#include <string>
#include <string_view>
#include <utility>

namespace rosa::detail {

// The shared-memory channel registers the servant type as its concrete
// implementation and maps it to the direct business interface.
template <>
struct ServiceRegistrationTraits<::rosa::hardware::direct::CameraService> {
    using Service = ::rosa::hardware::direct::CameraService;
};

// The direct channel has no gRPC Host. The two channels register
// independently through Context::registerService.
template <>
struct ServiceHostFactory<::rosa::hardware::direct::CameraService> {
    using Service = ::rosa::hardware::direct::CameraService;

    static ::rosa::service::ServiceKey defaultServiceKey() {
        return ::rosa::hardware::direct::detail::directCameraServiceKey();
    }

    static ::std::unique_ptr<HostedService> create(::std::shared_ptr<Service>) {
        return {};
    }
};

template <>
struct ServicePublicationFactory<::rosa::hardware::direct::CameraService> {
    using Service = ::rosa::hardware::direct::CameraService;
    using Implementation = ::rosa::hardware::direct::CameraServant;

    // The registration owns the iceoryx2 Host when the caller does not supply
    // an existing publication.
    static ::tl::expected<HostedServices, RegisterFailure> create(::std::shared_ptr<Implementation> servant,
                                                                  const ::rosa::ServiceConstructionContext&) {
        using DataHost =
            ::rosa::hardware::detail::HardwareDataHost<::rosa::hardware::direct::detail::CameraServiceIceoryx2Host,
                                                       Implementation>;

        if (!servant) {
            return ::tl::make_unexpected(
                ::rosa::RegisterFailure(::rosa::RegisterError::kInvalidArgument, 0,
                                        "the shared-memory camera channel needs a CameraServant implementation"));
        }

        auto dataHost =
            ::std::make_shared<DataHost>(servant, [](const ::std::shared_ptr<Implementation>& implementation) {
                return ::std::make_unique<::rosa::hardware::direct::detail::CameraServiceIceoryx2Host>(implementation);
            });
        HostedServices hosts;
        hosts.push_back(::std::make_unique<::rosa::hardware::detail::Iceoryx2PublicationHost<DataHost>>(
            dataHost, ::std::string(::rosa::hardware::direct::detail::CameraServiceIceoryx2Host::servicePrefix())));
        return hosts;
    }

    // A base-interface instance has no way to identify the servant that owns
    // the iceoryx2 host, so this channel refuses it instead of guessing.
    static ::tl::expected<HostedServices, RegisterFailure> create(::std::shared_ptr<Service>,
                                                                  const ::rosa::ServiceConstructionContext&) {
        return ::tl::make_unexpected(
            ::rosa::RegisterFailure(::rosa::RegisterError::kInvalidArgument, 0,
                                    "the shared-memory camera channel needs a CameraServant implementation"));
    }
};

} // namespace rosa::detail

namespace rosa::context {

template <>
struct ServiceTraits<::rosa::hardware::direct::CameraService> {
    static constexpr ::std::string_view kNamespace = ::rosa::hardware::direct::detail::kDirectCameraServiceNamespace;
    static constexpr ::std::string_view kService = ::rosa::hardware::direct::detail::kDirectCameraServiceName;
    static constexpr ::std::string_view kContract = "rosa.hardware.CameraService";
    static constexpr ::std::string_view kContractVersion = "1";
    static constexpr ::rosa::service::EndpointKind kChannel = ::rosa::service::EndpointKind::kIceoryx2;
    static constexpr ::std::string_view kProtocolFqn = "";
};

} // namespace rosa::context

namespace rosa::context::detail {

template <>
struct GatewayProxyFactory<::rosa::hardware::direct::CameraService> {
    using Service = ::rosa::hardware::direct::CameraService;
    using Proxy = ::rosa::hardware::direct::detail::CameraServiceGatewayProxy;

    static ::rosa::service::ServiceKey defaultServiceKey() {
        return ::rosa::hardware::direct::detail::directCameraServiceKey();
    }

    static ::std::shared_ptr<Service> create(const ::std::shared_ptr<ContextRuntime>& runtime,
                                             ::rosa::service::ServiceKey key, ServiceSelector selector) {
        selector =
            selector.withBinding(::std::string(ServiceTraits<Service>::kContractVersion),
                                 ServiceTraits<Service>::kChannel, ::std::string(ServiceTraits<Service>::kProtocolFqn));
        return ::std::make_shared<Proxy>(runtime, ::std::move(key), ::std::move(selector));
    }
};

// The on-board single-camera entity over the shared-memory channel. The id is
// the product camera id handed to CameraService; it is not a Registry
// instance. Fetching the entity performs no discovery or business request.
template <>
struct EntityFactory<::rosa::hardware::direct::Camera> {
    static ::std::shared_ptr<::rosa::hardware::direct::Camera> create(const Context& context, ::std::string id,
                                                                      ServiceSelector selector) {
        return ::rosa::hardware::direct::detail::makeCameraEntity(
            context.getSystemService<::rosa::hardware::direct::CameraService>(::std::move(selector)), ::std::move(id));
    }
};

} // namespace rosa::context::detail
