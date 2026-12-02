// ts2x-generated: DO NOT EDIT.
#pragma once

#include <stdint.h>

#include <string>
#include <string_view>
#include <tl/optional.hpp>
#include <unordered_map>
#include <vector>

namespace rosa::service {

struct Endpoint;
struct ServiceKey {
    ::std::string ns{};
    ::std::string name{};
    ::std::string instance{};
};

enum class EndpointScope {
    kIntraProcess = 0,
    kIntraHost = 1,
    kBaseSubnet = 2,
};

inline constexpr ::std::string_view toString(EndpointScope value) noexcept {
    switch (value) {
    case EndpointScope::kIntraProcess:
        return "IntraProcess";
    case EndpointScope::kIntraHost:
        return "IntraHost";
    case EndpointScope::kBaseSubnet:
        return "BaseSubnet";
    }
    return {};
}

enum class EndpointKind {
    kGrpc = 0,
    kIceoryx2 = 1,
};

inline constexpr ::std::string_view toString(EndpointKind value) noexcept {
    switch (value) {
    case EndpointKind::kGrpc:
        return "Grpc";
    case EndpointKind::kIceoryx2:
        return "Iceoryx2";
    }
    return {};
}

struct GrpcLocator {
    ::std::string host{};
    uint32_t port{};
    ::std::string serviceFqn{};
};

struct Iceoryx2Locator {
    ::std::string domain{};
    ::std::string serviceName{};
};

struct Endpoint {
    ::std::string id{};
    EndpointScope scope{};
    EndpointKind kind{};
    ::tl::optional<GrpcLocator> grpc{};
    ::tl::optional<Iceoryx2Locator> iceoryx2{};
};

struct ServiceDescriptor {
    ::std::vector<Endpoint> endpoints{};
    ::std::unordered_map<::std::string, ::std::string> attributes{};
};

enum class ServiceState {
    kStopped = 0,
    kStarting = 1,
    kStarted = 2,
    kStopping = 3,
};

inline constexpr ::std::string_view toString(ServiceState value) noexcept {
    switch (value) {
    case ServiceState::kStopped:
        return "Stopped";
    case ServiceState::kStarting:
        return "Starting";
    case ServiceState::kStarted:
        return "Started";
    case ServiceState::kStopping:
        return "Stopping";
    }
    return {};
}

using JsonSchemaDocument = ::std::string;

using JsonDocument = ::std::string;

struct ServiceMetadata {
    ::std::string name{};
    ::tl::optional<uint32_t> version{};
    ::tl::optional<JsonSchemaDocument> configSchema{};
};

} // namespace rosa::service
