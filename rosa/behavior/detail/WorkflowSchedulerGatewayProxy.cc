// Hand-maintained gRPC transport ownership until ts2x matches.
#include "rosa/behavior/detail/WorkflowSchedulerGatewayProxy.h"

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
#include <mutex>
#include <string>
#include <thread>
#include <type_traits>
#include <utility>
#include <vector>

#include "rosa/behavior/detail/WorkflowSchedulerGrpcProxy.h"
#include "rosa/detail/GrpcCallTrace.h"

namespace rosa::behavior::detail {
namespace {

using GatewayFailure = ::rosa::context::ServiceGatewayFailure;
using Proxy = ::rosa::behavior::detail::WorkflowSchedulerGrpcProxy;

// The per-endpoint channel the facade validates and opens; the discovery
// gateway calls it for whichever endpoint it selects.
::tl::expected<::std::shared_ptr<Proxy>, GatewayFailure> createProxy(
    const ::std::shared_ptr<::rosa::detail::GrpcClientTransport>& transport,
    const ::std::shared_ptr<::rosa::behavior::detail::RemoteRuntime>& runtime,
    const ::rosa::service::Endpoint& endpoint) {
    if (endpoint.kind != ::rosa::service::EndpointKind::kGrpc || !endpoint.grpc ||
        endpoint.grpc->serviceFqn != ::rosa::behavior::kWorkflowSchedulerGrpcServiceFqn ||
        endpoint.grpc->host.empty() || endpoint.grpc->port == 0) {
        return ::tl::make_unexpected(GatewayFailure(::rosa::context::ServiceGatewayError::kInternal, 0,
                                                    "WorkflowScheduler Registry endpoint is invalid"));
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

struct WorkflowSchedulerGatewayProxy::Impl {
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

WorkflowSchedulerGatewayProxy::WorkflowSchedulerGatewayProxy(
    ::std::shared_ptr<::rosa::context::detail::ContextRuntime> runtime, ::rosa::service::ServiceKey key,
    ::rosa::context::ServiceSelector selector)
    : impl_(::std::make_unique<Impl>(::std::move(runtime), ::std::move(key), ::std::move(selector))) {
}

WorkflowSchedulerGatewayProxy::~WorkflowSchedulerGatewayProxy() = default;

template <typename Invocation, typename Policy = ::rosa::context::detail::Single>
auto invokeOne(const ::std::unique_ptr<WorkflowSchedulerGatewayProxy::Impl>& impl, Invocation invocation,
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

::async::task<::tl::expected<void, ::rosa::Failure<::rosa::behavior::StartWorkflowError, ::rosa::TransportError>>>
WorkflowSchedulerGatewayProxy::startWorkflow(::std::string workflowId) {
    return invokeOne(impl_, [workflowId = ::std::move(workflowId)](Proxy& proxy) mutable {
        return proxy.startWorkflow(::std::move(workflowId));
    });
}

::async::task<::tl::expected<void, ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>>
WorkflowSchedulerGatewayProxy::pauseWorkflow(::std::string workflowId) {
    return invokeOne(impl_, [workflowId = ::std::move(workflowId)](Proxy& proxy) mutable {
        return proxy.pauseWorkflow(::std::move(workflowId));
    });
}

::async::task<::tl::expected<void, ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>>
WorkflowSchedulerGatewayProxy::resumeWorkflow(::std::string workflowId) {
    return invokeOne(impl_, [workflowId = ::std::move(workflowId)](Proxy& proxy) mutable {
        return proxy.resumeWorkflow(::std::move(workflowId));
    });
}

::async::task<::tl::expected<void, ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>>
WorkflowSchedulerGatewayProxy::clearWorkflowResumeIntervention(::std::string workflowId) {
    return invokeOne(impl_, [workflowId = ::std::move(workflowId)](Proxy& proxy) mutable {
        return proxy.clearWorkflowResumeIntervention(::std::move(workflowId));
    });
}

::async::task<::tl::expected<void, ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>>
WorkflowSchedulerGatewayProxy::stopWorkflow(::std::string workflowId) {
    return invokeOne(impl_, [workflowId = ::std::move(workflowId)](Proxy& proxy) mutable {
        return proxy.stopWorkflow(::std::move(workflowId));
    });
}

::rosa::StateView<::tl::optional<::rosa::behavior::WorkflowStatus>, ::rosa::Issue<::rosa::TransportError>>
WorkflowSchedulerGatewayProxy::inFlightWorkflowStatus() const {
    const auto proxy = impl_->capabilityProxy();
    if (!proxy) {
        return {};
    }
    return proxy->inFlightWorkflowStatus();
}

::rosa::StateView<::rosa::behavior::WorkflowStatus,
                  ::rosa::Issue<::rosa::behavior::WorkflowObservationError, ::rosa::TransportError>>
WorkflowSchedulerGatewayProxy::observeWorkflowStatus(::std::string workflowId) const {
    const auto proxy = impl_->capabilityProxy();
    if (!proxy) {
        return {};
    }
    return proxy->observeWorkflowStatus(::std::move(workflowId));
}

::async::task<::tl::expected<void, ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>>
WorkflowSchedulerGatewayProxy::restoreWorkflow(::std::string workflowId) {
    return invokeOne(impl_, [workflowId = ::std::move(workflowId)](Proxy& proxy) mutable {
        return proxy.restoreWorkflow(::std::move(workflowId));
    });
}

} // namespace rosa::behavior::detail
