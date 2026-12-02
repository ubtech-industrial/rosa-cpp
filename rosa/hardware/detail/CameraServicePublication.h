#pragma once

#include <rosa/hardware/detail/CameraServiceGatewayFactory.h>
#include <rosa/hardware/direct/CameraServant.h>

#include <memory>
#include <vector>

namespace rosa::detail {

template <>
struct ServicePublicationFactory<::rosa::hardware::CameraService> {
    using Service = ::rosa::hardware::CameraService;

    static ::tl::expected<HostedServices, ::rosa::RegisterFailure> create(
        ::std::shared_ptr<Service> implementation, const ::rosa::ServiceConstructionContext& context);
};

} // namespace rosa::detail
