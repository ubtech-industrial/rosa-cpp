// Hand-written SHM channel binding for the Chassis direct service until ts2x
// generates per-channel Traits/Factory output.
#pragma once

#include <rosa/context/Context.h>
#include <rosa/context/detail/ServiceHosting.h>
#include <rosa/hardware/direct/Chassis.h>
#include <rosa/hardware/direct/detail/ChassisServiceGatewayProxy.h>
#include <rosa/hardware/direct/detail/Iceoryx2Protocol.h>

#include <memory>
#include <string>
#include <string_view>
#include <tl/expected.hpp>

namespace rosa::hardware::direct::detail {

inline constexpr ::std::string_view kDirectChassisServiceNamespace = "hardware.direct";
inline constexpr ::std::string_view kDirectChassisServiceName = "Chassis";
// The iceoryx2 name prefix the device-owned chassis host serves under.
inline constexpr ::std::string_view kDirectChassisLocator = kChassisPrefix;

inline ::rosa::service::ServiceKey directChassisServiceKey() {
    return {::std::string(kDirectChassisServiceNamespace), ::std::string(kDirectChassisServiceName), {}};
}

} // namespace rosa::hardware::direct::detail

namespace rosa::detail {

template <>
struct ServiceRegistrationTraits<::rosa::hardware::direct::Chassis> {
    using Service = ::rosa::hardware::direct::Chassis;
};

// The direct channel has no gRPC host. The iceoryx2 plane belongs to the
// device owner and is published through a borrowed publication.
template <>
struct ServiceHostFactory<::rosa::hardware::direct::Chassis> {
    using Service = ::rosa::hardware::direct::Chassis;

    static ::rosa::service::ServiceKey defaultServiceKey() {
        return ::rosa::hardware::direct::detail::directChassisServiceKey();
    }

    static ::std::unique_ptr<HostedService> create(::std::shared_ptr<Service>) {
        return {};
    }
};

// Refuse to create a second host: the device owner already serves this plane,
// so registration must be given a borrowed publication instead.
template <>
struct ServicePublicationFactory<::rosa::hardware::direct::Chassis> {
    static ::tl::expected<HostedServices, RegisterFailure> create(::std::shared_ptr<::rosa::hardware::direct::Chassis>,
                                                                  const ::rosa::ServiceConstructionContext&) {
        return ::tl::make_unexpected(RegisterFailure(
            RegisterError::kInvalidArgument, 0, "the shared-memory chassis channel requires a borrowed publication"));
    }
};

} // namespace rosa::detail

namespace rosa::context {

template <>
struct ServiceTraits<::rosa::hardware::direct::Chassis> {
    static constexpr ::std::string_view kNamespace = ::rosa::hardware::direct::detail::kDirectChassisServiceNamespace;
    static constexpr ::std::string_view kService = ::rosa::hardware::direct::detail::kDirectChassisServiceName;
    static constexpr ::std::string_view kContract = "rosa.hardware.Chassis";
    static constexpr ::std::string_view kContractVersion = "1";
    static constexpr ::rosa::service::EndpointKind kChannel = ::rosa::service::EndpointKind::kIceoryx2;
    static constexpr ::std::string_view kProtocolFqn = "";
};

} // namespace rosa::context

namespace rosa::context::detail {

template <>
struct GatewayProxyFactory<::rosa::hardware::direct::Chassis> {
    using Service = ::rosa::hardware::direct::Chassis;
    using Proxy = ::rosa::hardware::direct::detail::ChassisServiceGatewayProxy;

    static ::std::shared_ptr<Service> create(const ::std::shared_ptr<ContextRuntime>& runtime,
                                             ::rosa::service::ServiceKey key, ServiceSelector selector) {
        selector =
            selector.withBinding(::std::string(ServiceTraits<Service>::kContractVersion),
                                 ServiceTraits<Service>::kChannel, ::std::string(ServiceTraits<Service>::kProtocolFqn));
        return ::std::make_shared<Proxy>(runtime, ::std::move(key), ::std::move(selector));
    }
};

} // namespace rosa::context::detail
