#pragma once

#include <rosa/remote/CallContext.h>
#include <rosa/remote/Cancellation.h>
#include <rosa/remote/ServiceMetadata.h>
#include <rosa/remote/Session.h>
#include <rosa/remote/TargetResolver.h>

#include <memory>

#include "rosa/robot/RobotStateSource.h"

namespace rosa::robot::detail {
class RobotStateSourceGrpcProxy;
}

namespace rosa::robot {

class RobotStateSourceClient final : public RobotStateSource {
   public:
    explicit RobotStateSourceClient(const ::rosa::remote::Session& session);
    explicit RobotStateSourceClient(::std::shared_ptr<::rosa::remote::TargetResolver> resolver);
    [[nodiscard]] RobotStateSourceClient withRouteScope(::rosa::remote::RouteScope scope) const;
    [[nodiscard]] static const ::rosa::remote::ServiceMetadata& serviceMetadata();

    ::async::task<::tl::expected<RobotState, ::rosa::ErrorInfo<::rosa::remote::TransportError>>> getCurrentState()
        const override;
    ::rosa::StateView<RobotState, ::rosa::remote::TransportError> observeState() override;

   private:
    struct RouteView;
    explicit RobotStateSourceClient(::std::shared_ptr<::rosa::robot::detail::RobotStateSourceGrpcProxy> proxy);
    explicit RobotStateSourceClient(::std::shared_ptr<RouteView> routed);
    ::std::shared_ptr<::rosa::robot::detail::RobotStateSourceGrpcProxy> proxy_;
    ::std::shared_ptr<RouteView> routed_;
};

} // namespace rosa::robot
