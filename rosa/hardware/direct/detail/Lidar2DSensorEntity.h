#pragma once

#include <rosa/hardware/direct/Lidar2d.h>

#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace rosa::hardware::direct::detail {

inline std::shared_ptr<Lidar2DSensor> makeLidar2DSensorEntity(std::shared_ptr<Lidar2DSensorService> service,
                                                              std::string id) {
    return std::make_shared<Lidar2DSensor>(std::move(service), std::move(id));
}

} // namespace rosa::hardware::direct::detail
