#include "rosa/hardware/detail/JointControlServicePublication.h"

#include <utility>

namespace rosa::detail {

::tl::expected<HostedServices, ::rosa::RegisterFailure>
ServicePublicationFactory<::rosa::hardware::JointControlService>::create(::std::shared_ptr<Service> implementation,
                                                                         const ::rosa::ServiceConstructionContext&) {
    if (!implementation)
        return ::tl::make_unexpected(::rosa::RegisterFailure(::rosa::RegisterError::kInvalidArgument, 0,
                                                             "a service implementation is required"));
    HostedServices hosts;
    hosts.push_back(ServiceHostFactory<Service>::create(::std::move(implementation)));
    return hosts;
}

} // namespace rosa::detail
