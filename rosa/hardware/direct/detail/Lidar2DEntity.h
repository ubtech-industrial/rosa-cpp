#pragma once

#include <rosa/hardware/direct/Lidar2d.h>

#include <memory>
#include <string>
#include <utility>

namespace rosa::hardware::direct::detail {

inline std::shared_ptr<Lidar2D> makeLidar2DEntity(std::shared_ptr<Lidar2DService> service, std::string id) {
    return std::make_shared<Lidar2D>(std::move(service), std::move(id));
}

} // namespace rosa::hardware::direct::detail
