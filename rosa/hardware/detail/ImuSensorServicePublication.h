#pragma once

#include <rosa/hardware/detail/ImuSensorServiceGatewayFactory.h>
#include <rosa/hardware/direct/ImuServant.h>

#include <memory>
#include <vector>

namespace rosa::detail {

template <>
struct ServicePublicationFactory<::rosa::hardware::ImuSensorService> {
    using Service = ::rosa::hardware::ImuSensorService;

    static ::tl::expected<HostedServices, ::rosa::RegisterFailure> create(
        ::std::shared_ptr<Service> implementation, const ::rosa::ServiceConstructionContext& context);
};

} // namespace rosa::detail
