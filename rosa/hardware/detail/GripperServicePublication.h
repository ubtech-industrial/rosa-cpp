#pragma once

#include <rosa/hardware/detail/GripperServiceGatewayFactory.h>

#include <memory>
#include <vector>

namespace rosa::detail {

template <>
struct ServicePublicationFactory<::rosa::hardware::GripperService> {
    using Service = ::rosa::hardware::GripperService;

    static ::tl::expected<HostedServices, ::rosa::RegisterFailure> create(
        ::std::shared_ptr<Service> implementation, const ::rosa::ServiceConstructionContext& context);
};

} // namespace rosa::detail
