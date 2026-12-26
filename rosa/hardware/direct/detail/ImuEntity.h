#pragma once

#include <rosa/hardware/direct/Imu.h>

#include <memory>
#include <string>
#include <utility>

namespace rosa::hardware::direct::detail {

inline std::shared_ptr<Imu> makeImuEntity(std::shared_ptr<ImuService> service, std::string id) {
    return std::make_shared<Imu>(std::move(service), std::move(id));
}

} // namespace rosa::hardware::direct::detail
