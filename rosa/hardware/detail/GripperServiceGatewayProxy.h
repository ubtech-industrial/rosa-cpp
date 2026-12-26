// Registry metadata constants for GripperService (transport powered by rosa::remote).
#pragma once

#include <rosa/service/ServiceTypes.h>

#include <string>
#include <string_view>

namespace rosa::hardware {

inline constexpr ::std::string_view kGripperServiceServiceNamespace = "hardware.grpc";
inline constexpr ::std::string_view kGripperServiceServiceName = "GripperService";
inline constexpr ::std::string_view kGripperServiceGrpcServiceFqn = "rosa.hardware.proto.GripperService";

inline ::rosa::service::ServiceKey gripperServiceServiceKey(::std::string instance = {}) {
    return {::std::string(kGripperServiceServiceNamespace), ::std::string(kGripperServiceServiceName),
            ::std::move(instance)};
}

} // namespace rosa::hardware
