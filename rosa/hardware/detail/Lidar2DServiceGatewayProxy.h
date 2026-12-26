#pragma once

#include <rosa/service/ServiceTypes.h>

#include <string>
#include <string_view>

namespace rosa::hardware {

inline constexpr ::std::string_view kLidar2DServiceServiceNamespace = "hardware.grpc";
inline constexpr ::std::string_view kLidar2DServiceServiceName = "Lidar2DService";
inline constexpr ::std::string_view kLidar2DServiceGrpcServiceFqn = "rosa.hardware.proto.Lidar2DService";

inline ::rosa::service::ServiceKey lidar2DServiceServiceKey(::std::string instance = {}) {
    return {::std::string(kLidar2DServiceServiceNamespace), ::std::string(kLidar2DServiceServiceName),
            ::std::move(instance)};
}

} // namespace rosa::hardware
