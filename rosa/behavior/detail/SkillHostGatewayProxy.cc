// Hand-maintained gRPC transport ownership until ts2x matches.
#include "rosa/behavior/detail/SkillHostGatewayProxy.h"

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

#include "rosa/behavior/detail/SkillHostGrpcProxy.h"
#include "rosa/detail/GrpcCallTrace.h"

namespace rosa::behavior::detail {
namespace {

using GatewayFailure = ::rosa::context::ServiceGatewayFailure;
using Proxy = ::rosa::behavior::detail::SkillHostGrpcProxy;

// The per-endpoint channel the facade validates and opens; the discovery
// gateway calls it for whichever endpoint it selects.
::tl::expected<::std::shared_ptr<Proxy>, GatewayFailure> createProxy(
    const ::std::shared_ptr<::rosa::detail::GrpcClientTransport>& transport,
    const ::std::shared_ptr<::rosa::behavior::detail::RemoteRuntime>& runtime,
    const ::rosa::service::Endpoint& endpoint) {
    if (endpoint.kind != ::rosa::service::EndpointKind::kGrpc || !endpoint.grpc ||
        endpoint.grpc->serviceFqn != ::rosa::behavior::kSkillHostGrpcServiceFqn || endpoint.grpc->host.empty() ||
        endpoint.grpc->port == 0) {
        return ::tl::make_unexpected(GatewayFailure(::rosa::context::ServiceGatewayError::kInternal, 0,
                                                    "SkillHost Registry endpoint is invalid"));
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

struct SkillHostGatewayProxy::Impl {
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

SkillHostGatewayProxy::SkillHostGatewayProxy(::std::shared_ptr<::rosa::context::detail::ContextRuntime> runtime,
                                             ::rosa::service::ServiceKey key, ::rosa::context::ServiceSelector selector)
    : impl_(::std::make_unique<Impl>(::std::move(runtime), ::std::move(key), ::std::move(selector))) {
}

SkillHostGatewayProxy::~SkillHostGatewayProxy() = default;

template <typename Invocation, typename Policy = ::rosa::context::detail::Single>
auto invokeOne(const ::std::unique_ptr<SkillHostGatewayProxy::Impl>& impl, Invocation invocation, Policy policy = {}) {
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
    ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                         ::rosa::behavior::detail::StartSkillExecutionError, ::rosa::TransportError>>>
SkillHostGatewayProxy::startExecution(::std::string sessionId, ::rosa::behavior::SkillExecution execution) {
    return invokeOne(impl_,
                     [sessionId = ::std::move(sessionId), execution = ::std::move(execution)](Proxy& proxy) mutable {
                         return proxy.startExecution(::std::move(sessionId), ::std::move(execution));
                     });
}

::async::task<::tl::expected<::std::chrono::duration<int64_t, ::std::nano>,
                             ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                                             ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>>
SkillHostGatewayProxy::pauseExecution(::std::string sessionId, ::std::string executionId) {
    return invokeOne(
        impl_,
        [sessionId = ::std::move(sessionId), executionId = ::std::move(executionId)](Proxy& proxy) mutable {
            return proxy.pauseExecution(::std::move(sessionId), ::std::move(executionId));
        },
        ::rosa::context::detail::Single{});
}

::async::task<
    ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                                         ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>>
SkillHostGatewayProxy::resumeExecution(::std::string sessionId, ::std::string executionId) {
    return invokeOne(
        impl_, [sessionId = ::std::move(sessionId), executionId = ::std::move(executionId)](Proxy& proxy) mutable {
            return proxy.resumeExecution(::std::move(sessionId), ::std::move(executionId));
        });
}

::async::task<::tl::expected<::std::chrono::duration<int64_t, ::std::nano>,
                             ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                                             ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>>
SkillHostGatewayProxy::stopExecution(::std::string sessionId, ::std::string executionId) {
    return invokeOne(
        impl_,
        [sessionId = ::std::move(sessionId), executionId = ::std::move(executionId)](Proxy& proxy) mutable {
            return proxy.stopExecution(::std::move(sessionId), ::std::move(executionId));
        },
        ::rosa::context::detail::Single{});
}

::async::task<
    ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::RestoreSkillExecutionError,
                                         ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>>
SkillHostGatewayProxy::restoreExecution(::rosa::behavior::SkillHostSessionId sessionId,
                                        ::rosa::behavior::SkillExecution execution) {
    return invokeOne(impl_,
                     [sessionId = ::std::move(sessionId), execution = ::std::move(execution)](Proxy& proxy) mutable {
                         return proxy.restoreExecution(::std::move(sessionId), ::std::move(execution));
                     });
}

::async::task<
    ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                                         ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>>
SkillHostGatewayProxy::notifyEStop(::rosa::behavior::SkillHostSessionId sessionId,
                                   ::rosa::behavior::SkillExecutionId executionId,
                                   ::rosa::behavior::EStopAction action) {
    return invokeOne(impl_, [sessionId = ::std::move(sessionId), executionId = ::std::move(executionId),
                             action](Proxy& proxy) mutable {
        return proxy.notifyEStop(::std::move(sessionId), ::std::move(executionId), action);
    });
}

} // namespace rosa::behavior::detail
