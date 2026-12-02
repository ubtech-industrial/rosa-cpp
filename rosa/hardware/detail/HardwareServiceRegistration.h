// Hand-maintained provider-side registration bindings for the servant-backed
// hardware adapters. Each adapter is a concrete implementation of the gRPC
// channel service; this header maps the implementation type to that service so
// Context::registerService<Adapter>() resolves the correct ServiceKey and
// publishes through the gRPC host binding.
//
// The adapter bridges the on-board direct servant to the cross-board gRPC
// contract. It is a provider-only type: clients never include this header and
// rely on the public service interface, Traits and Gateway instead.
#pragma once

#include <rosa/context/detail/ServiceHosting.h>
#include <rosa/hardware/detail/CameraServiceDirectAdapter.h>
#include <rosa/hardware/detail/CameraServiceGatewayFactory.h>
#include <rosa/hardware/detail/ChassisDirectAdapter.h>
#include <rosa/hardware/detail/ChassisGatewayFactory.h>
#include <rosa/hardware/detail/ImuSensorServiceDirectAdapter.h>
#include <rosa/hardware/detail/ImuSensorServiceGatewayFactory.h>
#include <rosa/hardware/detail/JointControlServiceDirectAdapter.h>
#include <rosa/hardware/detail/JointControlServiceGatewayFactory.h>
#include <rosa/hardware/detail/Lidar2DDirectAdapter.h>
#include <rosa/hardware/detail/Lidar2DSensorServiceGatewayFactory.h>

namespace rosa::detail {

// Binds a concrete adapter implementation to the gRPC service contract it
// implements. Construction and publication go through the shared
// ConcreteServiceFactory: `create(ctx, options, args...)` builds the adapter
// from its constructor arguments, while `create(ctx, options, shared_ptr)`
// publishes an adapter the product already constructed.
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
ROSA_HARDWARE_ADAPTER_BINDING(::rosa::hardware::detail::Lidar2DDirectAdapter, ::rosa::hardware::Lidar2DSensorService);
ROSA_HARDWARE_ADAPTER_BINDING(::rosa::hardware::detail::ImuSensorServiceDirectAdapter,
                              ::rosa::hardware::ImuSensorService);
ROSA_HARDWARE_ADAPTER_BINDING(::rosa::hardware::detail::CameraServiceDirectAdapter, ::rosa::hardware::CameraService);

#undef ROSA_HARDWARE_ADAPTER_BINDING

} // namespace rosa::detail
