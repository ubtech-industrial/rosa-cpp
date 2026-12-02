// Hand-maintained gRPC transport ownership until ts2x matches.
#pragma once

#include <rosa/behavior/detail/BehaviorRemoteRuntime.h>
#include <rosa/behavior/detail/WorkflowSchedulerGatewayProxy.h>
#include <rosa/behavior/detail/WorkflowSchedulerGrpcServantInvoker.h>
#include <rosa/context/Context.h>
#include <rosa/context/detail/GrpcServiceHost.h>
#include <rosa/context/detail/ServiceHosting.h>

#include <memory>
#include <optional>
#include <string>
#include <utility>

namespace rosa::detail {

template <>
struct ServiceHostFactory<::rosa::behavior::WorkflowScheduler> {
    using Service = ::rosa::behavior::WorkflowScheduler;
    using Invoker = ::rosa::behavior::detail::WorkflowSchedulerGrpcServantInvoker;

    static ::rosa::service::ServiceKey defaultServiceKey() {
        return ::rosa::behavior::workflowSchedulerServiceKey();
    }

    static ::std::unique_ptr<HostedService> create(::std::shared_ptr<Service> implementation) {
        return ::std::make_unique<GrpcServiceHost<Service, Invoker, ::rosa::behavior::detail::RemoteRuntime>>(
            ::std::move(implementation), "rosa.behavior.grpc.WorkflowScheduler",
            ::rosa::service::EndpointScope::kBaseSubnet);
    }
};

// The Workflow runtime owns the implementation; the provider binding
// publishes that runtime-owned object.
template <>
struct ServiceFactory<::rosa::behavior::WorkflowScheduler> {
    static ::tl::expected<ServiceCreation<::rosa::behavior::WorkflowScheduler>, RegisterFailure> create(
        const ::rosa::ServiceConstructionContext& context, const RegistrationOptions& options,
        ::std::shared_ptr<::rosa::behavior::WorkflowScheduler> implementation) {
        return publishService<::rosa::behavior::WorkflowScheduler>(context, options, ::std::move(implementation));
    }
};

} // namespace rosa::detail

namespace rosa::context {

template <>
struct ServiceTraits<::rosa::behavior::WorkflowScheduler> {
    static constexpr ::std::string_view kNamespace = ::rosa::behavior::kWorkflowSchedulerServiceNamespace;
    static constexpr ::std::string_view kService = ::rosa::behavior::kWorkflowSchedulerServiceName;
    static constexpr ::std::string_view kContract = ::rosa::behavior::kWorkflowSchedulerGrpcServiceFqn;
    static constexpr ::std::string_view kContractVersion = "1";
    static constexpr ::rosa::service::EndpointKind kChannel = ::rosa::service::EndpointKind::kGrpc;
    static constexpr ::std::string_view kProtocolFqn = ::rosa::behavior::kWorkflowSchedulerGrpcServiceFqn;
};

} // namespace rosa::context

namespace rosa::context::detail {

template <>
struct GatewayProxyFactory<::rosa::behavior::WorkflowScheduler> {
    using Service = ::rosa::behavior::WorkflowScheduler;
    using Proxy = ::rosa::behavior::detail::WorkflowSchedulerGatewayProxy;

    static ::rosa::service::ServiceKey defaultServiceKey() {
        return ::rosa::behavior::workflowSchedulerServiceKey();
    }

    static ::std::shared_ptr<Service> create(const ::std::shared_ptr<ContextRuntime>& runtime,
                                             ::rosa::service::ServiceKey key, ServiceSelector selector) {
        selector =
            selector.withBinding(::std::string(ServiceTraits<Service>::kContractVersion),
                                 ServiceTraits<Service>::kChannel, ::std::string(ServiceTraits<Service>::kProtocolFqn));
        return ::std::make_shared<Proxy>(runtime, ::std::move(key), ::std::move(selector));
    }
};

} // namespace rosa::context::detail
