#pragma once

#include <rosa/hardware/detail/ChassisGatewayFactory.h>
#include <rosa/hardware/direct/ChassisServant.h>

#include <memory>
#include <vector>

namespace rosa::detail {

template <>
struct ServicePublicationFactory<::rosa::hardware::Chassis> {
    using Service = ::rosa::hardware::Chassis;

    static ::tl::expected<HostedServices, ::rosa::RegisterFailure> create(
        ::std::shared_ptr<Service> implementation, const ::rosa::ServiceConstructionContext& context);
};

} // namespace rosa::detail
