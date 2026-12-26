#pragma once

#include <rosa/remote/Server.h>
#include <rosa/remote/ServiceMetadata.h>

#include <memory>

#include "rosa/robot/RobotStateSource.h"

namespace rosa::robot {

class RobotStateSourceService final {
   public:
    static void registerTo(::rosa::remote::Server& server, ::std::shared_ptr<RobotStateSource> implementation);
    [[nodiscard]] static const ::rosa::remote::ServiceMetadata& serviceMetadata();
};

} // namespace rosa::robot
