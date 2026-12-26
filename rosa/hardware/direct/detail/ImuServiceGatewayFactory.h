#pragma once

#include <rosa/context/Context.h>
#include <rosa/context/detail/ServiceHosting.h>
#include <rosa/hardware/direct/Imu.h>
#include <rosa/hardware/direct/detail/Iceoryx2Protocol.h>
#include <rosa/hardware/direct/detail/ImuEntity.h>
#include <rosa/hardware/direct/detail/ImuServiceGatewayProxy.h>

#include <memory>
#include <string>
#include <string_view>
#include <tl/expected.hpp>

namespace rosa::hardware::direct::detail {

inline constexpr ::std::string_view kDirectImuServiceNamespace = "hardware.direct";
inline constexpr ::std::string_view kDirectImuServiceName = "ImuService";
inline constexpr ::std::string_view kDirectImuServiceLocator = kImuPrefix;

inline ::rosa::service::ServiceKey directImuServiceKey() {
    return {::std::string(kDirectImuServiceNamespace), ::std::string(kDirectImuServiceName), {}};
}

} // namespace rosa::hardware::direct::detail

namespace rosa::detail {

template <>
struct ServiceRegistrationTraits<::rosa::hardware::direct::ImuService> {
    using Service = ::rosa::hardware::direct::ImuService;
};

template <>
struct ServiceHostFactory<::rosa::hardware::direct::ImuService> {
    using Service = ::rosa::hardware::direct::ImuService;

    static ::rosa::service::ServiceKey defaultServiceKey() {
        return ::rosa::hardware::direct::detail::directImuServiceKey();
    }

    static ::std::unique_ptr<HostedService> create(::std::shared_ptr<Service>) {
        return {};
    }
};

template <>
struct ServicePublicationFactory<::rosa::hardware::direct::ImuService> {
    static ::tl::expected<HostedServices, RegisterFailure> create(
        ::std::shared_ptr<::rosa::hardware::direct::ImuService>, const ::rosa::ServiceConstructionContext&) {
        return ::tl::make_unexpected(RegisterFailure(RegisterError::kInvalidArgument, 0,
                                                     "the shared-memory IMU channel requires a borrowed publication"));
    }
};

} // namespace rosa::detail

namespace rosa::context {

template <>
struct ServiceTraits<::rosa::hardware::direct::ImuService> {
    static constexpr ::std::string_view kNamespace = ::rosa::hardware::direct::detail::kDirectImuServiceNamespace;
    static constexpr ::std::string_view kService = ::rosa::hardware::direct::detail::kDirectImuServiceName;
    static constexpr ::std::string_view kContract = "rosa.hardware.ImuService";
    static constexpr ::std::string_view kContractVersion = "1";
    static constexpr ::rosa::service::EndpointKind kChannel = ::rosa::service::EndpointKind::kIceoryx2;
    static constexpr ::std::string_view kProtocolFqn = "";
};

} // namespace rosa::context

namespace rosa::context::detail {
template <>
struct GatewayProxyFactory<::rosa::hardware::direct::ImuService> {
    using Service = ::rosa::hardware::direct::ImuService;
    static ::std::shared_ptr<Service> create(const ::std::shared_ptr<ContextRuntime>& runtime,
                                             ::rosa::service::ServiceKey key, ServiceSelector selector) {
        selector =
            selector.withBinding(::std::string(ServiceTraits<Service>::kContractVersion),
                                 ServiceTraits<Service>::kChannel, ::std::string(ServiceTraits<Service>::kProtocolFqn));
        return ::std::make_shared<::rosa::hardware::direct::detail::ImuServiceGatewayProxy>(runtime, ::std::move(key),
                                                                                            ::std::move(selector));
    }
};
template <>
struct EntityFactory<::rosa::hardware::direct::Imu> {
    static ::std::shared_ptr<::rosa::hardware::direct::Imu> create(const Context& context, ::std::string id,
                                                                   ServiceSelector selector) {
        return ::rosa::hardware::direct::detail::makeImuEntity(
            context.getSystemService<::rosa::hardware::direct::ImuService>(::std::move(selector)), ::std::move(id));
    }
};
} // namespace rosa::context::detail
