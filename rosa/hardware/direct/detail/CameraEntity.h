#pragma once

#include <rosa/hardware/direct/Camera.h>

#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace rosa::hardware::direct::detail {

inline std::shared_ptr<Camera> makeCameraEntity(std::shared_ptr<CameraService> service, std::string id) {
    return std::make_shared<Camera>(std::move(service), std::move(id));
}

} // namespace rosa::hardware::direct::detail
