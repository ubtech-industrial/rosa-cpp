#pragma once

#include <rosa/hardware/detail/Lidar2DSensorServiceGatewayFactory.h>
#include <rosa/hardware/direct/Lidar2dServant.h>

#include <memory>
#include <vector>

namespace rosa::detail {

template <>
struct ServicePublicationFactory<::rosa::hardware::Lidar2DSensorService> {
    using Service = ::rosa::hardware::Lidar2DSensorService;

    static ::tl::expected<HostedServices, ::rosa::RegisterFailure> create(
        ::std::shared_ptr<Service> implementation, const ::rosa::ServiceConstructionContext& context);
};

} // namespace rosa::detail
