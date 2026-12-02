#include "rosa/hardware/detail/Lidar2DSensorServicePublication.h"

#include <utility>

#include "rosa/hardware/detail/HardwarePublicationHosts.h"
#include "rosa/hardware/detail/Lidar2DDirectAdapter.h"
#include "rosa/hardware/direct/detail/Lidar2DSensorServiceIceoryx2Host.h"

namespace rosa::detail {

::tl::expected<HostedServices, ::rosa::RegisterFailure>
ServicePublicationFactory<::rosa::hardware::Lidar2DSensorService>::create(::std::shared_ptr<Service> implementation,
                                                                          const ::rosa::ServiceConstructionContext&) {
    if (!implementation)
        return ::tl::make_unexpected(::rosa::RegisterFailure(::rosa::RegisterError::kInvalidArgument, 0,
                                                             "a service implementation is required"));
    HostedServices hosts;
    hosts.push_back(ServiceHostFactory<Service>::create(::std::move(implementation)));
    return hosts;
}

} // namespace rosa::detail
