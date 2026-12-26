// Registry metadata constants for CameraService (transport powered by rosa::remote).
#pragma once

#include <rosa/service/ServiceTypes.h>

#include <string>
#include <string_view>

namespace rosa::hardware {

inline constexpr ::std::string_view kCameraServiceServiceNamespace = "hardware.grpc";
inline constexpr ::std::string_view kCameraServiceServiceName = "CameraService";
inline constexpr ::std::string_view kCameraServiceGrpcServiceFqn = "rosa.hardware.proto.CameraService";

inline ::rosa::service::ServiceKey cameraServiceServiceKey(::std::string instance = {}) {
    return {::std::string(kCameraServiceServiceNamespace), ::std::string(kCameraServiceServiceName),
            ::std::move(instance)};
}

} // namespace rosa::hardware
