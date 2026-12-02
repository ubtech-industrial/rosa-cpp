#pragma once

#include <rosa/hardware/direct/Joint.h>

#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace rosa::hardware::direct::detail {

inline std::shared_ptr<JointGroupController> makeJointGroupEntity(std::shared_ptr<JointControlService> service,
                                                                  std::string id, std::vector<std::string> jointIds) {
    return std::make_shared<JointGroupController>(std::move(service), std::move(id), std::move(jointIds));
}

} // namespace rosa::hardware::direct::detail
