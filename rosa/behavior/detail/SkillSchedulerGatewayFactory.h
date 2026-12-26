// Context binding powered by rosa::remote (ServiceBinding + Server + SessionPool + RegistryTargetResolver).
#pragma once

#include <rosa/behavior/SkillSchedulerBinding.h>
#include <rosa/behavior/detail/SkillSchedulerGatewayProxy.h>
#include <rosa/context/Context.h>
#include <rosa/context/detail/RemoteGateway.h>
#include <rosa/context/detail/RemoteServiceHost.h>
#include <rosa/context/detail/ServiceHosting.h>

#include <memory>
#include <string>
#include <utility>

namespace rosa::detail {

template <>
struct ServiceHostFactory<::rosa::behavior::SkillScheduler> {
    using Service = ::rosa::behavior::SkillScheduler;

    static ::rosa::service::ServiceKey defaultServiceKey() {
        return ::rosa::behavior::skillSchedulerServiceKey();
    }

    static ::std::unique_ptr<HostedService> create(::std::shared_ptr<Service> implementation) {
        return ::std::make_unique<RemoteServiceHost<Service>>(
            ::std::move(implementation), ::rosa::service::EndpointScope::kBaseSubnet,
            ::std::string(::rosa::behavior::kSkillSchedulerGrpcServiceFqn));
    }
};

template <>
struct ServiceFactory<::rosa::behavior::SkillScheduler> {
    static ::tl::expected<ServiceCreation<::rosa::behavior::SkillScheduler>, RegisterFailure> create(
        const ::rosa::ServiceConstructionContext& context, const RegistrationOptions& options,
        ::std::shared_ptr<::rosa::behavior::SkillScheduler> implementation) {
        return publishService<::rosa::behavior::SkillScheduler>(context, options, ::std::move(implementation));
    }
};

} // namespace rosa::detail

namespace rosa::context {

template <>
struct ServiceTraits<::rosa::behavior::SkillScheduler> {
    static constexpr ::std::string_view kNamespace = ::rosa::behavior::kSkillSchedulerServiceNamespace;
    static constexpr ::std::string_view kService = ::rosa::behavior::kSkillSchedulerServiceName;
    static constexpr ::std::string_view kContract = ::rosa::behavior::kSkillSchedulerGrpcServiceFqn;
    static constexpr ::std::string_view kContractVersion = "1";
    static constexpr ::rosa::service::EndpointKind kChannel = ::rosa::service::EndpointKind::kGrpc;
    static constexpr ::std::string_view kProtocolFqn = ::rosa::behavior::kSkillSchedulerGrpcServiceFqn;
};

} // namespace rosa::context

namespace rosa::context::detail {

template <>
struct GatewayProxyFactory<::rosa::behavior::SkillScheduler> {
    using Service = ::rosa::behavior::SkillScheduler;

    static ::rosa::service::ServiceKey defaultServiceKey() {
        return ::rosa::behavior::skillSchedulerServiceKey();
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
