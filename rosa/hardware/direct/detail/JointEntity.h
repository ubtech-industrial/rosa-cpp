#pragma once

#include <rosa/hardware/direct/Joint.h>

#include <memory>
#include <string>
#include <utility>

namespace rosa::hardware::direct::detail {

inline ::std::shared_ptr<Joint> makeJointEntity(::std::shared_ptr<JointControlService> service, ::std::string id) {
    return ::std::make_shared<Joint>(::std::move(service), ::std::move(id));
}

} // namespace rosa::hardware::direct::detail
