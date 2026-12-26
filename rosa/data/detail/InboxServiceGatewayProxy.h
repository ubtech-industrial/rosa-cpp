// Registry metadata constants for InboxService (transport powered by rosa::remote).
#pragma once

#include <rosa/service/ServiceTypes.h>

#include <string>
#include <string_view>

namespace rosa::data {

inline constexpr ::std::string_view kInboxServiceServiceNamespace = "data.grpc";
inline constexpr ::std::string_view kInboxServiceServiceName = "InboxService";
inline constexpr ::std::string_view kInboxServiceGrpcServiceFqn = "rosa.data.proto.InboxService";

inline ::rosa::service::ServiceKey inboxServiceServiceKey(::std::string instance = {}) {
    return {::std::string(kInboxServiceServiceNamespace), ::std::string(kInboxServiceServiceName),
            ::std::move(instance)};
}

} // namespace rosa::data
