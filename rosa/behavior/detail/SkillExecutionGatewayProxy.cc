// Hand-maintained gRPC transport ownership until ts2x matches.
#include "rosa/behavior/detail/SkillExecutionGatewayProxy.h"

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

#include "rosa/behavior/detail/SkillExecutionGatewayGrpcProxy.h"
#include "rosa/detail/GrpcCallTrace.h"

namespace rosa::behavior::detail {
namespace {

using GatewayFailure = ::rosa::context::ServiceGatewayFailure;
using Proxy = ::rosa::behavior::detail::SkillExecutionGatewayGrpcProxy;

// The per-endpoint channel the facade validates and opens; the discovery
// gateway calls it for whichever endpoint it selects.
::tl::expected<::std::shared_ptr<Proxy>, GatewayFailure> createProxy(
    const ::std::shared_ptr<::rosa::detail::GrpcClientTransport>& transport,
    const ::std::shared_ptr<::rosa::behavior::detail::RemoteRuntime>& runtime,
    const ::rosa::service::Endpoint& endpoint) {
    if (endpoint.kind != ::rosa::service::EndpointKind::kGrpc || !endpoint.grpc ||
        endpoint.grpc->serviceFqn != ::rosa::behavior::kSkillExecutionGatewayGrpcServiceFqn ||
        endpoint.grpc->host.empty() || endpoint.grpc->port == 0) {
        return ::tl::make_unexpected(GatewayFailure(::rosa::context::ServiceGatewayError::kInternal, 0,
                                                    "SkillExecutionGateway Registry endpoint is invalid"));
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

struct SkillExecutionGatewayProxy::Impl {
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

    // The endpoint proxy the interface's capabilities share.
    // Resolve each new observation against current discovery. A provider can restart
    // at a new endpoint while this facade remains alive; existing views own their streams.
    ::std::shared_ptr<Proxy> capabilityProxy() const {
        auto resolved = gateway
                            ->resolveOne<Proxy>(
                                serviceKey,
                                [transport = transport, runtime = runtime](const ::rosa::service::Endpoint& endpoint) {
                                    return createProxy(transport, runtime, endpoint);
                                },
                                selector)
                            .get();
        return resolved ? ::std::move(*resolved) : ::std::shared_ptr<Proxy>{};
    }
};

SkillExecutionGatewayProxy::SkillExecutionGatewayProxy(
    ::std::shared_ptr<::rosa::context::detail::ContextRuntime> runtime, ::rosa::service::ServiceKey key,
    ::rosa::context::ServiceSelector selector)
    : impl_(::std::make_unique<Impl>(::std::move(runtime), ::std::move(key), ::std::move(selector))) {
}

SkillExecutionGatewayProxy::~SkillExecutionGatewayProxy() = default;

template <typename Invocation, typename Policy = ::rosa::context::detail::Single>
auto invokeOne(const ::std::unique_ptr<SkillExecutionGatewayProxy::Impl>& impl, Invocation invocation,
               Policy policy = {}) {
    using Result = typename ::std::decay_t<decltype(invocation(::std::declval<Proxy&>()))>::result_type;
    const auto transport = impl->transport;
    const auto proxyFactory = [transport, runtime = impl->runtime](const ::rosa::service::Endpoint& endpoint) {
        return createProxy(transport, runtime, endpoint);
    };
    return impl->gateway->invoke<Proxy>(
        impl->serviceKey, proxyFactory, ::std::move(invocation), ::std::move(policy),
        [](const GatewayFailure& failure) { return mapGatewayFailure<Result>(failure); }, impl->selector);
}

::async::task<::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                   ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>>
SkillExecutionGatewayProxy::reportProgress(::std::string sessionId, ::std::string executionId,
                                           ::rosa::behavior::JsonDocument progress) {
    return invokeOne(impl_, [sessionId = ::std::move(sessionId), executionId = ::std::move(executionId),
                             progress = ::std::move(progress)](Proxy& proxy) mutable {
        return proxy.reportProgress(::std::move(sessionId), ::std::move(executionId), ::std::move(progress));
    });
}

::async::task<::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                   ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>>
SkillExecutionGatewayProxy::reportPaused(::std::string sessionId, ::std::string executionId) {
    return invokeOne(
        impl_, [sessionId = ::std::move(sessionId), executionId = ::std::move(executionId)](Proxy& proxy) mutable {
            return proxy.reportPaused(::std::move(sessionId), ::std::move(executionId));
        });
}

::async::task<::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                   ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>>
SkillExecutionGatewayProxy::reportResumeIntervention(::std::string sessionId, ::std::string executionId) {
    return invokeOne(
        impl_, [sessionId = ::std::move(sessionId), executionId = ::std::move(executionId)](Proxy& proxy) mutable {
            return proxy.reportResumeIntervention(::std::move(sessionId), ::std::move(executionId));
        });
}

::async::task<::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                   ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>>
SkillExecutionGatewayProxy::clearResumeIntervention(::std::string sessionId, ::std::string executionId) {
    return invokeOne(
        impl_, [sessionId = ::std::move(sessionId), executionId = ::std::move(executionId)](Proxy& proxy) mutable {
            return proxy.clearResumeIntervention(::std::move(sessionId), ::std::move(executionId));
        });
}

::async::task<::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                   ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>>
SkillExecutionGatewayProxy::reportSucceeded(::std::string sessionId, ::std::string executionId,
                                            ::tl::optional<::rosa::behavior::JsonDocument> result) {
    return invokeOne(impl_, [sessionId = ::std::move(sessionId), executionId = ::std::move(executionId),
                             result = ::std::move(result)](Proxy& proxy) mutable {
        return proxy.reportSucceeded(::std::move(sessionId), ::std::move(executionId), ::std::move(result));
    });
}

::async::task<::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                   ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>>
SkillExecutionGatewayProxy::reportFailed(::std::string sessionId, ::std::string executionId, ::std::string failure) {
    return invokeOne(impl_, [sessionId = ::std::move(sessionId), executionId = ::std::move(executionId),
                             failure = ::std::move(failure)](Proxy& proxy) mutable {
        return proxy.reportFailed(::std::move(sessionId), ::std::move(executionId), ::std::move(failure));
    });
}

::async::task<::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                   ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>>
SkillExecutionGatewayProxy::reportStopped(::std::string sessionId, ::std::string executionId) {
    return invokeOne(
        impl_, [sessionId = ::std::move(sessionId), executionId = ::std::move(executionId)](Proxy& proxy) mutable {
            return proxy.reportStopped(::std::move(sessionId), ::std::move(executionId));
        });
}

::async::task<::tl::expected<::rosa::behavior::SkillExecution,
                             ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                             ::rosa::behavior::StartChildSkillError, ::rosa::TransportError>>>
SkillExecutionGatewayProxy::startChild(::std::string sessionId, ::std::string parentExecutionId,
                                       ::rosa::behavior::SkillRef skillRef,
                                       ::tl::optional<::rosa::behavior::JsonDocument> instruction) {
    return invokeOne(
        impl_,
        [sessionId = ::std::move(sessionId), parentExecutionId = ::std::move(parentExecutionId),
         skillRef = ::std::move(skillRef), instruction = ::std::move(instruction)](Proxy& proxy) mutable {
            return proxy.startChild(::std::move(sessionId), ::std::move(parentExecutionId), ::std::move(skillRef),
                                    ::std::move(instruction));
        },
        ::rosa::context::detail::Single{});
}

::async::task<
    ::tl::expected<void, ::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError,
                                         ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>>
SkillExecutionGatewayProxy::pauseChild(::std::string sessionId, ::std::string parentExecutionId,
                                       ::std::string childExecutionId) {
    return invokeOne(impl_, [sessionId = ::std::move(sessionId), parentExecutionId = ::std::move(parentExecutionId),
                             childExecutionId = ::std::move(childExecutionId)](Proxy& proxy) mutable {
        return proxy.pauseChild(::std::move(sessionId), ::std::move(parentExecutionId), ::std::move(childExecutionId));
    });
}

::async::task<
    ::tl::expected<void, ::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError,
                                         ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>>
SkillExecutionGatewayProxy::resumeChild(::std::string sessionId, ::std::string parentExecutionId,
                                        ::std::string childExecutionId) {
    return invokeOne(impl_, [sessionId = ::std::move(sessionId), parentExecutionId = ::std::move(parentExecutionId),
                             childExecutionId = ::std::move(childExecutionId)](Proxy& proxy) mutable {
        return proxy.resumeChild(::std::move(sessionId), ::std::move(parentExecutionId), ::std::move(childExecutionId));
    });
}

::async::task<
    ::tl::expected<void, ::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError,
                                         ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>>
SkillExecutionGatewayProxy::stopChild(::std::string sessionId, ::std::string parentExecutionId,
                                      ::std::string childExecutionId) {
    return invokeOne(impl_, [sessionId = ::std::move(sessionId), parentExecutionId = ::std::move(parentExecutionId),
                             childExecutionId = ::std::move(childExecutionId)](Proxy& proxy) mutable {
        return proxy.stopChild(::std::move(sessionId), ::std::move(parentExecutionId), ::std::move(childExecutionId));
    });
}

::async::task<::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                   ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>>
SkillExecutionGatewayProxy::reportCheckpoint(::rosa::behavior::SkillHostSessionId sessionId,
                                             ::rosa::behavior::SkillExecutionId executionId,
                                             ::rosa::behavior::JsonDocument checkpoint) {
    return invokeOne(impl_, [sessionId = ::std::move(sessionId), executionId = ::std::move(executionId),
                             checkpoint = ::std::move(checkpoint)](Proxy& proxy) mutable {
        return proxy.reportCheckpoint(::std::move(sessionId), ::std::move(executionId), ::std::move(checkpoint));
    });
}

::rosa::StateView<::rosa::behavior::SkillStatus,
                  ::rosa::Issue<::rosa::behavior::ChildSkillObservationError,
                                ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>
SkillExecutionGatewayProxy::observeChildStatus(::rosa::behavior::SkillHostSessionId sessionId,
                                               ::rosa::behavior::SkillExecutionId parentExecutionId,
                                               ::rosa::behavior::SkillExecutionId childExecutionId) const {
    const auto proxy = impl_->capabilityProxy();
    if (!proxy)
        return {};
    return proxy->observeChildStatus(::std::move(sessionId), ::std::move(parentExecutionId),
                                     ::std::move(childExecutionId));
}

} // namespace rosa::behavior::detail
