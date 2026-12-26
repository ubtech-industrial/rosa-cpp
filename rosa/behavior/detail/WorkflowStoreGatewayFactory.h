// Context binding powered by rosa::remote (ServiceBinding + Server + SessionPool + RegistryTargetResolver).
#pragma once

#include <rosa/behavior/WorkflowStoreBinding.h>
#include <rosa/behavior/detail/WorkflowStoreGatewayProxy.h>
#include <rosa/context/Context.h>
#include <rosa/context/detail/RemoteGateway.h>
#include <rosa/context/detail/RemoteServiceHost.h>
#include <rosa/context/detail/ServiceHosting.h>

#include <memory>
#include <string>
#include <utility>

namespace rosa::detail {

template <>
struct ServiceHostFactory<::rosa::behavior::WorkflowStore> {
    using Service = ::rosa::behavior::WorkflowStore;

    static ::rosa::service::ServiceKey defaultServiceKey() {
        return ::rosa::behavior::workflowStoreServiceKey();
    }

    static ::std::unique_ptr<HostedService> create(::std::shared_ptr<Service> implementation) {
        return ::std::make_unique<RemoteServiceHost<Service>>(
            ::std::move(implementation), ::rosa::service::EndpointScope::kBaseSubnet,
            ::std::string(::rosa::behavior::kWorkflowStoreGrpcServiceFqn));
    }
};

template <>
struct ServiceFactory<::rosa::behavior::WorkflowStore> {
    static ::tl::expected<ServiceCreation<::rosa::behavior::WorkflowStore>, RegisterFailure> create(
        const ::rosa::ServiceConstructionContext& context, const RegistrationOptions& options,
        ::std::shared_ptr<::rosa::behavior::WorkflowStore> implementation) {
        return publishService<::rosa::behavior::WorkflowStore>(context, options, ::std::move(implementation));
    }
};

} // namespace rosa::detail

namespace rosa::context {

template <>
struct ServiceTraits<::rosa::behavior::WorkflowStore> {
    static constexpr ::std::string_view kNamespace = ::rosa::behavior::kWorkflowStoreServiceNamespace;
    static constexpr ::std::string_view kService = ::rosa::behavior::kWorkflowStoreServiceName;
    static constexpr ::std::string_view kContract = ::rosa::behavior::kWorkflowStoreGrpcServiceFqn;
    static constexpr ::std::string_view kContractVersion = "1";
    static constexpr ::rosa::service::EndpointKind kChannel = ::rosa::service::EndpointKind::kGrpc;
    static constexpr ::std::string_view kProtocolFqn = ::rosa::behavior::kWorkflowStoreGrpcServiceFqn;
};

} // namespace rosa::context

namespace rosa::context::detail {

template <>
struct GatewayProxyFactory<::rosa::behavior::WorkflowStore> {
    using Service = ::rosa::behavior::WorkflowStore;

    static ::rosa::service::ServiceKey defaultServiceKey() {
        return ::rosa::behavior::workflowStoreServiceKey();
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
