// Hand-maintained gRPC transport ownership until ts2x matches.
#pragma once

#include <rosa/behavior/system/detail/SkillSchedulerGatewayProxy.h>
#include <rosa/behavior/system/detail/SkillSchedulerGrpcServantInvoker.h>
#include <rosa/behavior/system/detail/SystemRemoteRuntime.h>
#include <rosa/context/Context.h>
#include <rosa/context/detail/GrpcServiceHost.h>
#include <rosa/context/detail/ServiceHosting.h>

#include <memory>
#include <optional>
#include <string>
#include <utility>

namespace rosa::detail {

template <>
struct ServiceHostFactory<::rosa::behavior::system::SkillScheduler> {
    using Service = ::rosa::behavior::system::SkillScheduler;
    using Invoker = ::rosa::behavior::system::detail::SkillSchedulerGrpcServantInvoker;

    static ::rosa::service::ServiceKey defaultServiceKey() {
        return ::rosa::behavior::system::skillSchedulerServiceKey();
    }

    static ::std::unique_ptr<HostedService> create(::std::shared_ptr<Service> implementation) {
        return ::std::make_unique<GrpcServiceHost<Service, Invoker, ::rosa::behavior::system::detail::RemoteRuntime>>(
            ::std::move(implementation), "rosa.behavior.system.grpc.SkillScheduler",
            ::rosa::service::EndpointScope::kBaseSubnet);
    }
};

// The Behavior runtime owns the scheduler adapter; the provider binding
// publishes that runtime-owned object.
template <>
struct ServiceFactory<::rosa::behavior::system::SkillScheduler> {
    static ::tl::expected<ServiceCreation<::rosa::behavior::system::SkillScheduler>, RegisterFailure> create(
        const ::rosa::ServiceConstructionContext& context, const RegistrationOptions& options,
        ::std::shared_ptr<::rosa::behavior::system::SkillScheduler> implementation) {
        return publishService<::rosa::behavior::system::SkillScheduler>(context, options, ::std::move(implementation));
    }
};

} // namespace rosa::detail

namespace rosa::context {

template <>
struct ServiceTraits<::rosa::behavior::system::SkillScheduler> {
    static constexpr ::std::string_view kNamespace = ::rosa::behavior::system::kSkillSchedulerServiceNamespace;
    static constexpr ::std::string_view kService = ::rosa::behavior::system::kSkillSchedulerServiceName;
    static constexpr ::std::string_view kContract = ::rosa::behavior::system::kSkillSchedulerGrpcServiceFqn;
    static constexpr ::std::string_view kContractVersion = "1";
    static constexpr ::rosa::service::EndpointKind kChannel = ::rosa::service::EndpointKind::kGrpc;
    static constexpr ::std::string_view kProtocolFqn = ::rosa::behavior::system::kSkillSchedulerGrpcServiceFqn;
};

} // namespace rosa::context

namespace rosa::context::detail {

template <>
struct GatewayProxyFactory<::rosa::behavior::system::SkillScheduler> {
    using Service = ::rosa::behavior::system::SkillScheduler;
    using Proxy = ::rosa::behavior::system::detail::SkillSchedulerGatewayProxy;

    static ::rosa::service::ServiceKey defaultServiceKey() {
        return ::rosa::behavior::system::skillSchedulerServiceKey();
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
