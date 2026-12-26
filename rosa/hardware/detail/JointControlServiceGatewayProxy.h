// Registry metadata constants for JointControlService (transport powered by rosa::remote).
#pragma once

#include <rosa/service/ServiceTypes.h>

#include <string>
#include <string_view>

namespace rosa::hardware {

inline constexpr ::std::string_view kJointControlServiceServiceNamespace = "hardware.grpc";
inline constexpr ::std::string_view kJointControlServiceServiceName = "JointControlService";
inline constexpr ::std::string_view kJointControlServiceGrpcServiceFqn = "rosa.hardware.proto.JointControlService";

inline ::rosa::service::ServiceKey jointControlServiceServiceKey(::std::string instance = {}) {
    return {::std::string(kJointControlServiceServiceNamespace), ::std::string(kJointControlServiceServiceName),
            ::std::move(instance)};
}

} // namespace rosa::hardware
