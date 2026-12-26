#pragma once

#include <rosa/hardware/detail/ImuServiceGatewayFactory.h>
#include <rosa/hardware/direct/ImuServant.h>

#include <memory>
#include <vector>

namespace rosa::detail {

template <>
struct ServicePublicationFactory<::rosa::hardware::ImuService> {
    using Service = ::rosa::hardware::ImuService;

    static ::tl::expected<HostedServices, ::rosa::RegisterFailure> create(
        ::std::shared_ptr<Service> implementation, const ::rosa::ServiceConstructionContext& context);
};

} // namespace rosa::detail
