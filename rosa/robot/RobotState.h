#pragma once

#include <stdint.h>

#include <string_view>

namespace rosa::robot {

// Wire values are stable and mirror Behavior's process-wide RobotState.
enum class RobotState : int32_t {
    kStarting = 0,
    kIdle = 1,
    kRunning = 2,
    kManualControl = 3,
    kRemoteTeleoperation = 4,
    kPaused = 5,
    kRecovering = 6,
    kEmergencyStopped = 7,
    kReturningToCharge = 8,
    kCharging = 9,
    kUpgrading = 10,
    kShuttingDown = 11,
    kShutdown = 12,
};

[[nodiscard]] constexpr std::string_view toString(RobotState state) noexcept {
    switch (state) {
    case RobotState::kStarting:
        return "Starting";
    case RobotState::kIdle:
        return "Idle";
    case RobotState::kRunning:
        return "Running";
    case RobotState::kManualControl:
        return "ManualControl";
    case RobotState::kRemoteTeleoperation:
        return "RemoteTeleoperation";
    case RobotState::kPaused:
        return "Paused";
    case RobotState::kRecovering:
        return "Recovering";
    case RobotState::kEmergencyStopped:
        return "EmergencyStopped";
    case RobotState::kReturningToCharge:
        return "ReturningToCharge";
    case RobotState::kCharging:
        return "Charging";
    case RobotState::kUpgrading:
        return "Upgrading";
    case RobotState::kShuttingDown:
        return "ShuttingDown";
    case RobotState::kShutdown:
        return "Shutdown";
    }
    return "Unknown";
}

} // namespace rosa::robot
