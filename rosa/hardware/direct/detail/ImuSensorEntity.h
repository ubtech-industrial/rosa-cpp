#pragma once

#include <rosa/hardware/direct/Imu.h>

#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace rosa::hardware::direct::detail {

inline std::shared_ptr<ImuSensor> makeImuSensorEntity(std::shared_ptr<ImuSensorService> service, std::string id) {
    return std::make_shared<ImuSensor>(std::move(service), std::move(id));
}

} // namespace rosa::hardware::direct::detail
