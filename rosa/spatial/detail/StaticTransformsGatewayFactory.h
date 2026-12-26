// Context binding for rosa::spatial::StaticTransforms powered by rosa::remote.
#pragma once

#include <rosa/context/Context.h>
#include <rosa/context/detail/RemoteGateway.h>
#include <rosa/context/detail/RemoteServiceHost.h>
#include <rosa/context/detail/ServiceHosting.h>
#include <rosa/spatial/StaticTransformsBinding.h>

#include <memory>
#include <string>
#include <string_view>
#include <utility>

namespace rosa::spatial {

inline constexpr ::std::string_view kStaticTransformsServiceNamespace = "spatial.grpc";
inline constexpr ::std::string_view kStaticTransformsServiceName = "StaticTransforms";
inline constexpr ::std::string_view kStaticTransformsGrpcServiceFqn = "rosa.spatial.proto.StaticTransforms";

inline ::rosa::service::ServiceKey staticTransformsServiceKey(::std::string instance = {}) {
    return {::std::string(kStaticTransformsServiceNamespace), ::std::string(kStaticTransformsServiceName),
            ::std::move(instance)};
}

} // namespace rosa::spatial

namespace rosa::detail {

template <>
struct ServiceHostFactory<::rosa::spatial::StaticTransforms> {
    using Service = ::rosa::spatial::StaticTransforms;

    static ::rosa::service::ServiceKey defaultServiceKey() {
        return ::rosa::spatial::staticTransformsServiceKey();
    }

    static ::std::unique_ptr<HostedService> create(::std::shared_ptr<Service> implementation) {
        return ::std::make_unique<RemoteServiceHost<Service>>(
            ::std::move(implementation), ::rosa::service::EndpointScope::kBaseSubnet,
            ::std::string(::rosa::spatial::kStaticTransformsGrpcServiceFqn));
    }
};

} // namespace rosa::detail

namespace rosa::context {

template <>
struct ServiceTraits<::rosa::spatial::StaticTransforms> {
    static constexpr ::std::string_view kNamespace = ::rosa::spatial::kStaticTransformsServiceNamespace;
    static constexpr ::std::string_view kService = ::rosa::spatial::kStaticTransformsServiceName;
    static constexpr ::std::string_view kContract = ::rosa::spatial::kStaticTransformsGrpcServiceFqn;
    static constexpr ::std::string_view kContractVersion = "1";
    static constexpr ::rosa::service::EndpointKind kChannel = ::rosa::service::EndpointKind::kGrpc;
    static constexpr ::std::string_view kProtocolFqn = ::rosa::spatial::kStaticTransformsGrpcServiceFqn;
};

} // namespace rosa::context

namespace rosa::context::detail {

template <>
struct GatewayProxyFactory<::rosa::spatial::StaticTransforms> {
    using Service = ::rosa::spatial::StaticTransforms;

    static ::rosa::service::ServiceKey defaultServiceKey() {
        return ::rosa::spatial::staticTransformsServiceKey();
    }

    static ::std::shared_ptr<Service> create(const ::std::shared_ptr<ContextRuntime>& runtime,
                                             ::rosa::service::ServiceKey key, ServiceSelector selector) {
        selector =
            selector.withBinding(::std::string(ServiceTraits<Service>::kContractVersion),
                                 ServiceTraits<Service>::kChannel, ::std::string(ServiceTraits<Service>::kProtocolFqn));
        return makeRemoteGatewayClient<Service>(runtime, ::std::move(key), ::std::move(selector));
    }
};

} // namespace rosa::context::detail
