#include "rosa/robot/RobotStateSourceService.h"

#include <rosa/remote/detail/HostAccess.h>

#include "rosa/robot/detail/RobotStateSourceGrpcInvoker.h"

namespace rosa::robot {

void RobotStateSourceService::registerTo(::rosa::remote::Server& server,
                                         ::std::shared_ptr<RobotStateSource> implementation) {
    ::rosa::remote::detail::ServerAccess::registerService<::rosa::robot::detail::RobotStateSourceGrpcInvoker>(
        server, "rosa.robot.proto.RobotStateSource", ::std::move(implementation));
}

const ::rosa::remote::ServiceMetadata& RobotStateSourceService::serviceMetadata() {
    static const ::rosa::remote::ServiceMetadata metadata{
        "rosa/robot",
        "RobotStateSource",
        "rosa.robot.proto.RobotStateSource",
        {},
        {{"getCurrentState", ::rosa::remote::CallKind::kUnary, {}},
         {"observeState", ::rosa::remote::CallKind::kStateView, {}}},
        "sha256:d403d1c1f5deb1f7a903ef33d488dce173922dd2aab78f067dd5d6c7dbe3715a"};
    return metadata;
}

} // namespace rosa::robot
