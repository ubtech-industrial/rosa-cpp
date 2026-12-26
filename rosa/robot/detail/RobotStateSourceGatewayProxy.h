#pragma once

#include <rosa/service/ServiceTypes.h>

#include <string>
#include <string_view>

namespace rosa::robot {

inline constexpr std::string_view kRobotStateSourceServiceNamespace = "robot.grpc";
inline constexpr std::string_view kRobotStateSourceServiceName = "RobotStateSource";
inline constexpr std::string_view kRobotStateSourceGrpcServiceFqn = "rosa.robot.proto.RobotStateSource";

inline ::rosa::service::ServiceKey robotStateSourceServiceKey(::std::string instance = {}) {
    return {::std::string(kRobotStateSourceServiceNamespace), ::std::string(kRobotStateSourceServiceName),
            ::std::move(instance)};
}

} // namespace rosa::robot
