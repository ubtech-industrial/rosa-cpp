#pragma once

#include <rosa/hardware/detail/Lidar2DServiceGatewayFactory.h>
#include <rosa/hardware/direct/Lidar2dServant.h>

#include <memory>
#include <vector>

namespace rosa::detail {

template <>
struct ServicePublicationFactory<::rosa::hardware::Lidar2DService> {
    using Service = ::rosa::hardware::Lidar2DService;

    static ::tl::expected<HostedServices, ::rosa::RegisterFailure> create(
        ::std::shared_ptr<Service> implementation, const ::rosa::ServiceConstructionContext& context);
};

} // namespace rosa::detail
