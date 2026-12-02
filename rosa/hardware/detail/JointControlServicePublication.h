#pragma once

#include <rosa/hardware/detail/JointControlServiceGatewayFactory.h>
#include <rosa/hardware/direct/JointServant.h>

#include <memory>
#include <vector>

namespace rosa::detail {

template <>
struct ServicePublicationFactory<::rosa::hardware::JointControlService> {
    using Service = ::rosa::hardware::JointControlService;

    static ::tl::expected<HostedServices, ::rosa::RegisterFailure> create(
        ::std::shared_ptr<Service> implementation, const ::rosa::ServiceConstructionContext& context);
};

} // namespace rosa::detail
