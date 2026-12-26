// Context binding powered by rosa::remote (ServiceBinding + Server + SessionPool + RegistryTargetResolver).
#pragma once

#include <rosa/context/Context.h>
#include <rosa/context/detail/RemoteGateway.h>
#include <rosa/context/detail/RemoteServiceHost.h>
#include <rosa/context/detail/ServiceHosting.h>
#include <rosa/data/InboxServiceBinding.h>
#include <rosa/data/detail/InboxServiceGatewayProxy.h>

#include <memory>
#include <string>
#include <utility>

namespace rosa::detail {

template <>
struct ServiceHostFactory<::rosa::data::InboxService> {
    using Service = ::rosa::data::InboxService;

    static ::rosa::service::ServiceKey defaultServiceKey() {
        return ::rosa::data::inboxServiceServiceKey();
    }

    static ::std::unique_ptr<HostedService> create(::std::shared_ptr<Service> implementation) {
        return ::std::make_unique<RemoteServiceHost<Service>>(::std::move(implementation),
                                                              ::rosa::service::EndpointScope::kBaseSubnet,
                                                              ::std::string(::rosa::data::kInboxServiceGrpcServiceFqn));
    }
};

} // namespace rosa::detail

namespace rosa::context {

template <>
struct ServiceTraits<::rosa::data::InboxService> {
    static constexpr ::std::string_view kNamespace = ::rosa::data::kInboxServiceServiceNamespace;
    static constexpr ::std::string_view kService = ::rosa::data::kInboxServiceServiceName;
    static constexpr ::std::string_view kContract = ::rosa::data::kInboxServiceGrpcServiceFqn;
    static constexpr ::std::string_view kContractVersion = "1";
    static constexpr ::rosa::service::EndpointKind kChannel = ::rosa::service::EndpointKind::kGrpc;
    static constexpr ::std::string_view kProtocolFqn = ::rosa::data::kInboxServiceGrpcServiceFqn;
};

} // namespace rosa::context

namespace rosa::context::detail {

template <>
struct GatewayProxyFactory<::rosa::data::InboxService> {
    using Service = ::rosa::data::InboxService;

    static ::rosa::service::ServiceKey defaultServiceKey() {
        return ::rosa::data::inboxServiceServiceKey();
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
