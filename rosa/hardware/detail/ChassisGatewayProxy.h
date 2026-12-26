// Registry metadata constants for Chassis (transport powered by rosa::remote).
#pragma once

#include <rosa/service/ServiceTypes.h>

#include <string>
#include <string_view>

namespace rosa::hardware {

inline constexpr ::std::string_view kChassisServiceNamespace = "hardware.grpc";
inline constexpr ::std::string_view kChassisServiceName = "Chassis";
inline constexpr ::std::string_view kChassisGrpcServiceFqn = "rosa.hardware.proto.Chassis";

inline ::rosa::service::ServiceKey chassisServiceKey(::std::string instance = {}) {
    return {::std::string(kChassisServiceNamespace), ::std::string(kChassisServiceName), ::std::move(instance)};
}

} // namespace rosa::hardware
