#pragma once

#include <rosa/remote/TransportError.h>

#include <tl/expected.hpp>

#include "rosa/robot/RobotState.h"
#include "rosa/robot/proto/robot_state.pb.h"

namespace rosa::robot::detail {

[[nodiscard]] ::rosa::robot::proto::RobotState encodeRobotState(RobotState state);
[[nodiscard]] ::tl::expected<RobotState, ::rosa::ErrorInfo<::rosa::remote::TransportError>> decodeRobotState(
    ::rosa::robot::proto::RobotState state);

} // namespace rosa::robot::detail
