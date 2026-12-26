#include "rosa/hardware/direct/detail/JointControlServiceGatewayProxy.h"

#include <rosa/hardware/direct/detail/JointControlServiceIceoryx2EndpointFactory.h>

namespace rosa::hardware::direct::detail {
::tl::expected<::std::shared_ptr<JointControlService>, ::rosa::context::ServiceGatewayFailure>
JointControlServiceGatewayProxy::target() const {
    {
        ::std::lock_guard<::std::mutex> lock(mutex_);
        if (target_)
            return target_;
    }
    auto resolved = runtime_->gateway()->resolveOneBlocking<JointControlService>(
        key_, makeJointControlServiceIceoryx2Proxy, selector_);
    if (!resolved)
        return ::tl::make_unexpected(::std::move(resolved.error()));
    ::std::lock_guard<::std::mutex> lock(mutex_);
    if (!target_)
        target_ = *resolved;
    return target_;
}
} // namespace rosa::hardware::direct::detail
