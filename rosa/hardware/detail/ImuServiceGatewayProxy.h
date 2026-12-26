#pragma once

#include <rosa/service/ServiceTypes.h>

#include <string>
#include <string_view>

namespace rosa::hardware {

inline constexpr ::std::string_view kImuServiceServiceNamespace = "hardware.grpc";
inline constexpr ::std::string_view kImuServiceServiceName = "ImuService";
inline constexpr ::std::string_view kImuServiceGrpcServiceFqn = "rosa.hardware.proto.ImuService";

inline ::rosa::service::ServiceKey imuServiceServiceKey(::std::string instance = {}) {
    return {::std::string(kImuServiceServiceNamespace), ::std::string(kImuServiceServiceName), ::std::move(instance)};
}

} // namespace rosa::hardware
