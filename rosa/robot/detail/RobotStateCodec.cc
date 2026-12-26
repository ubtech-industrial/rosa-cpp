#include "rosa/robot/detail/RobotStateCodec.h"

namespace rosa::robot::detail {

::rosa::robot::proto::RobotState encodeRobotState(RobotState state) {
    return static_cast<::rosa::robot::proto::RobotState>(state);
}

::tl::expected<RobotState, ::rosa::ErrorInfo<::rosa::remote::TransportError>> decodeRobotState(
    ::rosa::robot::proto::RobotState state) {
    const auto value = static_cast<int32_t>(state);
    if (value < static_cast<int32_t>(RobotState::kStarting) || value > static_cast<int32_t>(RobotState::kShutdown)) {
        return ::tl::make_unexpected(::rosa::ErrorInfo<::rosa::remote::TransportError>(
            ::rosa::remote::TransportError::kProtocol, 0, "unknown RobotState enum value"));
    }
    return static_cast<RobotState>(value);
}

} // namespace rosa::robot::detail
