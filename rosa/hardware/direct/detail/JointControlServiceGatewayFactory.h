// Hand-written SHM channel binding for the JointControlService direct service
// until ts2x generates per-channel Traits/Factory output.
#pragma once

#include <rosa/context/Context.h>
#include <rosa/context/detail/ServiceHosting.h>
#include <rosa/hardware/direct/Joint.h>
#include <rosa/hardware/direct/detail/Iceoryx2Protocol.h>
#include <rosa/hardware/direct/detail/JointControlServiceGatewayProxy.h>
#include <rosa/hardware/direct/detail/JointEntity.h>

#include <memory>
#include <string>
#include <string_view>
#include <tl/expected.hpp>

namespace rosa::hardware::direct::detail {

inline constexpr ::std::string_view kDirectJointServiceNamespace = "hardware.direct";
inline constexpr ::std::string_view kDirectJointServiceName = "JointControlService";
// The iceoryx2 name prefix the device-owned joint host serves under. Each
// device appends its deviceId to this prefix.
inline constexpr ::std::string_view kDirectJointServiceLocator = kJointPrefix;

inline ::rosa::service::ServiceKey directJointServiceKey() {
    return {::std::string(kDirectJointServiceNamespace), ::std::string(kDirectJointServiceName), {}};
}

} // namespace rosa::hardware::direct::detail

namespace rosa::detail {

template <>
struct ServiceRegistrationTraits<::rosa::hardware::direct::JointControlService> {
    using Service = ::rosa::hardware::direct::JointControlService;
};

// The direct channel has no gRPC host. The iceoryx2 plane belongs to the
// device owner and is published through a borrowed publication.
template <>
struct ServiceHostFactory<::rosa::hardware::direct::JointControlService> {
    using Service = ::rosa::hardware::direct::JointControlService;

    static ::rosa::service::ServiceKey defaultServiceKey() {
        return ::rosa::hardware::direct::detail::directJointServiceKey();
    }

    static ::std::unique_ptr<HostedService> create(::std::shared_ptr<Service>) {
        return {};
    }
};

// Refuse to create a second host: the device owner already serves this plane,
// so registration must be given a borrowed publication instead.
template <>
struct ServicePublicationFactory<::rosa::hardware::direct::JointControlService> {
    static ::tl::expected<HostedServices, RegisterFailure> create(
        ::std::shared_ptr<::rosa::hardware::direct::JointControlService>, const ::rosa::ServiceConstructionContext&) {
        return ::tl::make_unexpected(RegisterFailure(
            RegisterError::kInvalidArgument, 0, "the shared-memory joint channel requires a borrowed publication"));
    }
};

} // namespace rosa::detail

namespace rosa::context {

template <>
struct ServiceTraits<::rosa::hardware::direct::JointControlService> {
    static constexpr ::std::string_view kNamespace = ::rosa::hardware::direct::detail::kDirectJointServiceNamespace;
    static constexpr ::std::string_view kService = ::rosa::hardware::direct::detail::kDirectJointServiceName;
    static constexpr ::std::string_view kContract = "rosa.hardware.JointControlService";
    static constexpr ::std::string_view kContractVersion = "1";
    static constexpr ::rosa::service::EndpointKind kChannel = ::rosa::service::EndpointKind::kIceoryx2;
    static constexpr ::std::string_view kProtocolFqn = "";
};

} // namespace rosa::context

namespace rosa::context::detail {
template <>
struct GatewayProxyFactory<::rosa::hardware::direct::JointControlService> {
    using Service = ::rosa::hardware::direct::JointControlService;
    static ::std::shared_ptr<Service> create(const ::std::shared_ptr<ContextRuntime>& runtime,
                                             ::rosa::service::ServiceKey key, ServiceSelector selector) {
        selector =
            selector.withBinding(::std::string(ServiceTraits<Service>::kContractVersion),
                                 ServiceTraits<Service>::kChannel, ::std::string(ServiceTraits<Service>::kProtocolFqn));
        return ::std::make_shared<::rosa::hardware::direct::detail::JointControlServiceGatewayProxy>(
            runtime, ::std::move(key), ::std::move(selector));
    }
};

template <>
struct EntityFactory<::rosa::hardware::direct::Joint> {
    static ::std::shared_ptr<::rosa::hardware::direct::Joint> create(const Context& context, ::std::string id,
                                                                     ServiceSelector selector) {
        return ::rosa::hardware::direct::detail::makeJointEntity(
            context.getSystemService<::rosa::hardware::direct::JointControlService>(::std::move(selector)),
            ::std::move(id));
    }
};

} // namespace rosa::context::detail
