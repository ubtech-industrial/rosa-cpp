#pragma once

#include <rosa/context/detail/ServiceHosting.h>
#include <rosa/hardware/detail/CameraServiceDirectAdapter.h>
#include <rosa/hardware/detail/CameraServiceGatewayFactory.h>
#include <rosa/hardware/detail/ChassisDirectAdapter.h>
#include <rosa/hardware/detail/ChassisGatewayFactory.h>
#include <rosa/hardware/detail/GripperServiceAdapter.h>
#include <rosa/hardware/detail/GripperServiceGatewayFactory.h>
#include <rosa/hardware/detail/ImuServiceDirectAdapter.h>
#include <rosa/hardware/detail/ImuServiceGatewayFactory.h>
#include <rosa/hardware/detail/JointControlServiceDirectAdapter.h>
#include <rosa/hardware/detail/JointControlServiceGatewayFactory.h>
#include <rosa/hardware/detail/Lidar2DDirectAdapter.h>
#include <rosa/hardware/detail/Lidar2DServiceGatewayFactory.h>

namespace rosa::detail {

#define ROSA_HARDWARE_ADAPTER_BINDING(Adapter, ServiceType) \
    template <>                                             \
    struct ServiceRegistrationTraits<Adapter> {             \
        using Service = ServiceType;                        \
    };                                                      \
    template <>                                             \
    struct ServiceFactory<Adapter> : ConcreteServiceFactory<Adapter, ServiceType> {}

ROSA_HARDWARE_ADAPTER_BINDING(::rosa::hardware::detail::JointControlServiceDirectAdapter,
                              ::rosa::hardware::JointControlService);
ROSA_HARDWARE_ADAPTER_BINDING(::rosa::hardware::detail::ChassisDirectAdapter, ::rosa::hardware::Chassis);
ROSA_HARDWARE_ADAPTER_BINDING(::rosa::hardware::detail::Lidar2DDirectAdapter, ::rosa::hardware::Lidar2DService);
ROSA_HARDWARE_ADAPTER_BINDING(::rosa::hardware::detail::ImuServiceDirectAdapter, ::rosa::hardware::ImuService);
ROSA_HARDWARE_ADAPTER_BINDING(::rosa::hardware::detail::CameraServiceDirectAdapter, ::rosa::hardware::CameraService);
ROSA_HARDWARE_ADAPTER_BINDING(::rosa::hardware::detail::GripperServiceAdapter, ::rosa::hardware::GripperService);

#undef ROSA_HARDWARE_ADAPTER_BINDING

} // namespace rosa::detail
