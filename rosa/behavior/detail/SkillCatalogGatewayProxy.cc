// Hand-maintained gRPC transport ownership until ts2x matches.
#include "rosa/behavior/detail/SkillCatalogGatewayProxy.h"

#include <grpcpp/create_channel.h>
#include <grpcpp/security/credentials.h>
#include <grpcpp/support/channel_arguments.h>
#include <rosa/behavior/detail/BehaviorRemoteRuntime.h>
#include <rosa/context/detail/Aggregation.h>
#include <rosa/context/detail/ContextRuntime.h>
#include <rosa/context/detail/EndpointRouting.h>
#include <rosa/context/detail/ServiceGateway.h>
#include <rosa/detail/GrpcClientTransport.h>

#include <functional>
#include <memory>
#include <string>
#include <thread>
#include <type_traits>
#include <utility>
#include <vector>

#include "rosa/behavior/detail/SkillCatalogGrpcProxy.h"
#include "rosa/detail/GrpcCallTrace.h"

namespace rosa::behavior::detail {
namespace {

using GatewayFailure = ::rosa::context::ServiceGatewayFailure;
using Proxy = ::rosa::behavior::detail::SkillCatalogGrpcProxy;

// The per-endpoint channel the facade validates and opens; the discovery
// gateway calls it for whichever endpoint it selects.
::tl::expected<::std::shared_ptr<Proxy>, GatewayFailure> createProxy(
    const ::std::shared_ptr<::rosa::detail::GrpcClientTransport>& transport,
    const ::std::shared_ptr<::rosa::behavior::detail::RemoteRuntime>& runtime,
    const ::rosa::service::Endpoint& endpoint) {
    if (endpoint.kind != ::rosa::service::EndpointKind::kGrpc || !endpoint.grpc ||
        endpoint.grpc->serviceFqn != ::rosa::behavior::kSkillCatalogGrpcServiceFqn || endpoint.grpc->host.empty() ||
        endpoint.grpc->port == 0) {
        return ::tl::make_unexpected(GatewayFailure(::rosa::context::ServiceGatewayError::kInternal, 0,
                                                    "SkillCatalog Registry endpoint is invalid"));
    }
    const auto& locator = *endpoint.grpc;
    const auto target = locator.host.find(':') == ::std::string::npos
                            ? locator.host + ":" + ::std::to_string(locator.port)
                            : "[" + locator.host + "]:" + ::std::to_string(locator.port);
    ::grpc::ChannelArguments channelArguments;
    channelArguments.SetInt(GRPC_ARG_ENABLE_HTTP_PROXY, 0);
    auto channel =
        ::rosa::detail::createTracedGrpcChannel(target, ::grpc::InsecureChannelCredentials(), channelArguments);
    return ::std::make_shared<Proxy>(::std::move(channel), runtime);
}

// The failure the gateway raises a task with, spelled on the envelope the
// invocation it failed declares: a discovery failure is a transport
// failure, because the model guarantees every envelope carries
// TransportError.
template <typename Result>
typename Result::error_type mapGatewayFailure(const GatewayFailure& failure) {
    const auto transportReason = failure.visit([](const auto reason) -> ::rosa::TransportError {
        using Reason = ::std::decay_t<decltype(reason)>;
        if constexpr (::std::is_same_v<Reason, ::rosa::context::ServiceGatewayError>) {
            switch (reason) {
            case ::rosa::context::ServiceGatewayError::kNotFound:
                return ::rosa::TransportError::kNotFound;
            case ::rosa::context::ServiceGatewayError::kUnavailable:
                return ::rosa::TransportError::kUnavailable;
            case ::rosa::context::ServiceGatewayError::kInternal:
                return ::rosa::TransportError::kInternal;
            }
        }
        return ::rosa::TransportError::kInternal;
    });
    return typename Result::error_type(transportReason, failure.code(), failure.message());
}

} // namespace

struct SkillCatalogGatewayProxy::Impl {
    explicit Impl(::std::shared_ptr<::rosa::context::detail::ContextRuntime> runtime, ::rosa::service::ServiceKey key,
                  ::rosa::context::ServiceSelector selector)
        : contextRuntime(::std::move(runtime)),
          gateway(contextRuntime->gateway()),
          serviceKey(::std::move(key)),
          selector(::std::move(selector)),
          transport(::std::make_shared<::rosa::detail::GrpcClientTransport>()),
          runtime(transport->makeRuntime<::rosa::behavior::detail::RemoteRuntime>()) {
    }

    ::std::shared_ptr<::rosa::context::detail::ContextRuntime> contextRuntime;
    ::std::shared_ptr<::rosa::context::ServiceGateway> gateway;
    ::rosa::service::ServiceKey serviceKey;
    ::rosa::context::ServiceSelector selector;
    ::std::shared_ptr<::rosa::detail::GrpcClientTransport> transport;
    ::std::shared_ptr<::rosa::behavior::detail::RemoteRuntime> runtime;
};

SkillCatalogGatewayProxy::SkillCatalogGatewayProxy(::std::shared_ptr<::rosa::context::detail::ContextRuntime> runtime,
                                                   ::rosa::service::ServiceKey key,
                                                   ::rosa::context::ServiceSelector selector)
    : impl_(::std::make_unique<Impl>(::std::move(runtime), ::std::move(key), ::std::move(selector))) {
}

SkillCatalogGatewayProxy::~SkillCatalogGatewayProxy() = default;

template <typename Invocation, typename Policy = ::rosa::context::detail::Single>
auto invokeOne(const ::std::unique_ptr<SkillCatalogGatewayProxy::Impl>& impl, Invocation invocation,
               Policy policy = {}) {
    using Result = typename ::std::decay_t<decltype(invocation(::std::declval<Proxy&>()))>::result_type;
    const auto transport = impl->transport;
    const auto runtime = impl->runtime;
    const auto proxyFactory = [transport, runtime = impl->runtime](const ::rosa::service::Endpoint& endpoint) {
        return createProxy(transport, runtime, endpoint);
    };
    return impl->gateway->invoke<Proxy>(
        impl->serviceKey, proxyFactory, ::std::move(invocation), ::std::move(policy),
        [](const GatewayFailure& failure) { return mapGatewayFailure<Result>(failure); }, impl->selector);
}

::async::task<
    ::tl::expected<::std::vector<::rosa::behavior::QualifiedSkillMetadata>, ::rosa::Failure<::rosa::TransportError>>>
SkillCatalogGatewayProxy::listSkills(::tl::optional<::std::unordered_set<::std::string>> tags) const {
    return invokeOne(
        impl_, [tags = ::std::move(tags)](Proxy& proxy) mutable { return proxy.listSkills(::std::move(tags)); },
        ::rosa::context::detail::Single{});
}

::async::task<
    ::tl::expected<::tl::optional<::rosa::behavior::QualifiedSkillMetadata>, ::rosa::Failure<::rosa::TransportError>>>
SkillCatalogGatewayProxy::getSkill(::rosa::behavior::SkillRef skillRef) const {
    return invokeOne(
        impl_,
        [skillRef = ::std::move(skillRef)](Proxy& proxy) mutable { return proxy.getSkill(::std::move(skillRef)); },
        ::rosa::context::detail::Single{});
}

::async::task<
    ::tl::expected<::std::vector<::rosa::behavior::QualifiedSkillMetadata>, ::rosa::Failure<::rosa::TransportError>>>
SkillCatalogGatewayProxy::listSkillVersions(::rosa::behavior::SkillKey skillKey) const {
    return invokeOne(
        impl_,
        [skillKey = ::std::move(skillKey)](Proxy& proxy) mutable {
            return proxy.listSkillVersions(::std::move(skillKey));
        },
        ::rosa::context::detail::Single{});
}

} // namespace rosa::behavior::detail
