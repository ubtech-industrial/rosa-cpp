#pragma once

#include <rosa/context/Context.h>
#include <rosa/hardware/detail/JointControlServiceGatewayFactory.h>
#include <rosa/hardware/detail/JointGroupEntity.h>
#include <rosa/hardware/direct/detail/JointControlServiceGatewayFactory.h>
#include <rosa/hardware/direct/detail/JointGroupEntity.h>

namespace rosa::hardware::detail {

inline ::std::shared_ptr<::rosa::hardware::JointGroupController> makeJointGroupGateway(
    const ::rosa::context::Context& context, ::std::string id, ::std::vector<::std::string> ids,
    ::rosa::context::ServiceSelector selector) {
    return ::std::make_shared<JointGroupEntity>(
        context.getSystemService<::rosa::hardware::JointControlService>(::std::move(selector)), ::std::move(id),
        ::std::move(ids));
}

inline ::std::shared_ptr<::rosa::hardware::direct::JointGroupController> makeDirectJointGroupGateway(
    const ::rosa::context::Context& context, ::std::string id, ::std::vector<::std::string> ids,
    ::rosa::context::ServiceSelector selector) {
    return ::rosa::hardware::direct::detail::makeJointGroupEntity(
        context.getSystemService<::rosa::hardware::direct::JointControlService>(::std::move(selector)), ::std::move(id),
        ::std::move(ids));
}

} // namespace rosa::hardware::detail
