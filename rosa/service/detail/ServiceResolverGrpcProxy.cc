// ts2x-generated: DO NOT EDIT.
#include "rosa/service/detail/ServiceResolverGrpcProxy.h"

#include <async++.h>
#include <rosa/ErrorHandling.h>
#include <rosa/EventEmitter.h>
#include <rosa/EventStream.h>
#include <rosa/StateCell.h>
#include <rosa/StateView.h>
#include <rosa/Subscription.h>
#include <rosa/detail/RemoteDispatch.h>
#include <rosa/detail/RemoteEventSource.h>
#include <rosa/detail/RemoteStateSource.h>

#include <memory>
#include <mutex>
#include <stdexcept>
#include <tl/expected.hpp>
#include <utility>

#include "rosa/service/detail/ServiceCodec.h"
#include "rosa/service/grpc/service.grpc.pb.h"
#include "rosa/service/grpc/service.pb.h"

namespace rosa::service::detail {

namespace {

// One unary call.
//
// The Domain value is fulfilled from the call's own completion event, so
// the event is owned here rather than by the caller's stack.
class ServiceResolverResolveServicesCall final : public CompletionHandler {
   public:
    ServiceResolverResolveServicesCall(const ::std::shared_ptr<::rosa::service::grpc::ServiceResolver::Stub>& stub,
                                       const ::std::shared_ptr<RemoteRuntime>& runtime,
                                       ::rosa::service::grpc::ServiceResolverResolveServicesRequest request,
                                       ::std::shared_ptr<ClientResources> calls)
        : stub_(stub), runtime_(runtime), calls_(::std::move(calls)), request_(::std::move(request)) {
    }

    ::async::task<::tl::expected<::std::vector<::rosa::service::ServiceDescriptor>,
                                 ::rosa::Failure<::rosa::service::ResolveError, ::rosa::TransportError>>>
    start() {
        auto task = event_.get_task();
        ClientResources::Admission admission;
        try {
            admission = calls_->add(shared_from_this());
        } catch (...) {
            runtime_->release_handler(this);
            event_.set_exception(::std::current_exception());
            return task;
        }
        if (admission != ClientResources::Admission::kAccepted || runtime_->stopping()) {
            calls_->remove(this);
            runtime_->release_handler(this);
            const bool exhausted = admission == ClientResources::Admission::kExhausted;
            event_.set(
                ::tl::expected<::std::vector<::rosa::service::ServiceDescriptor>,
                               ::rosa::Failure<::rosa::service::ResolveError, ::rosa::TransportError>>(::tl::unexpected(
                    as_failure<::rosa::Failure<::rosa::service::ResolveError, ::rosa::TransportError>>(TransportFailure(
                        exhausted ? ::rosa::TransportError::kResourceExhausted : ::rosa::TransportError::kCancelled,
                        exhausted ? 8 : 1, exhausted ? "client unary capacity exceeded" : "client closed")))));
            return task;
        }
        runtime_->configure_unary(context_);
        reader_ = stub_->AsyncResolveServices(&context_, request_, runtime_->client_queue());
        reader_->Finish(&response_, &status_, this);
        return task;
    }

    void cancel() noexcept override {
        context_.TryCancel();
    }

    void complete(bool ok) override {
        (void)ok;
        calls_->remove(this);
        runtime_->release_handler(this);
        try {
            if (status_.ok()) {
                auto decoded = decodeServiceResolverResolveServicesResponse(response_);
                if (decoded) {
                    event_.set(::std::move(*decoded));
                } else {
                    event_.set(::tl::expected<::std::vector<::rosa::service::ServiceDescriptor>,
                                              ::rosa::Failure<::rosa::service::ResolveError, ::rosa::TransportError>>(
                        ::tl::unexpected(
                            as_failure<::rosa::Failure<::rosa::service::ResolveError, ::rosa::TransportError>>(
                                decoded.error()))));
                }
            } else {
                event_.set(::tl::expected<::std::vector<::rosa::service::ServiceDescriptor>,
                                          ::rosa::Failure<::rosa::service::ResolveError, ::rosa::TransportError>>(
                    ::tl::unexpected(as_failure<::rosa::Failure<::rosa::service::ResolveError, ::rosa::TransportError>>(
                        map_transport_status(status_.error_code(), status_.error_message())))));
            }
        } catch (...) {
            event_.set_exception(::std::current_exception());
        }
    }

   private:
    ::std::shared_ptr<::rosa::service::grpc::ServiceResolver::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    // The event that completes the task `start` handed out.
    ::async::event_task<::tl::expected<::std::vector<::rosa::service::ServiceDescriptor>,
                                       ::rosa::Failure<::rosa::service::ResolveError, ::rosa::TransportError>>>
        event_;
    ::std::shared_ptr<ClientResources> calls_;
    ::grpc::ClientContext context_;
    ::rosa::service::grpc::ServiceResolverResolveServicesRequest request_;
    ::rosa::service::grpc::ServiceResolverResolveServicesResponse response_;
    ::grpc::Status status_;
    ::std::unique_ptr<::grpc::ClientAsyncResponseReader<::rosa::service::grpc::ServiceResolverResolveServicesResponse>>
        reader_;
};

} // namespace

// Everything one proxy owns: the connection it was given, the stub built
// from it, the runtime its completions arrive on, and one shared state per
// capability.  Capability members are prefixed so that a capability cannot
// be named into a collision with the three fixed ones.
struct ServiceResolverGrpcProxy::Impl final {
    Impl(::std::shared_ptr<::grpc::Channel> channel, ::std::shared_ptr<RemoteRuntime> runtime,
         ::std::shared_ptr<ClientResources> calls)
        : channel_(::std::move(channel)),
          stub_(::rosa::service::grpc::ServiceResolver::NewStub(channel_)),
          runtime_(::std::move(runtime)),
          calls_(::std::move(calls)) {
        (void)stub_;
    }

    ::std::shared_ptr<::grpc::Channel> channel_;
    ::std::shared_ptr<::rosa::service::grpc::ServiceResolver::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    ::std::shared_ptr<ClientResources> calls_;
};

ServiceResolverGrpcProxy::ServiceResolverGrpcProxy(::std::shared_ptr<::grpc::Channel> channel,
                                                   ::std::shared_ptr<RemoteRuntime> runtime)
    : ServiceResolverGrpcProxy(channel, runtime, ::std::make_shared<ClientResources>(runtime->max_client_unary())) {
}

ServiceResolverGrpcProxy::ServiceResolverGrpcProxy(::std::shared_ptr<::grpc::Channel> channel,
                                                   ::std::shared_ptr<RemoteRuntime> runtime,
                                                   ::std::shared_ptr<ClientResources> calls)
    : impl_(::std::make_unique<Impl>(::std::move(channel), ::std::move(runtime), ::std::move(calls))) {
    if (impl_->runtime_->client_queue() == nullptr) {
        throw ::std::invalid_argument("a proxy needs a runtime with a client completion queue");
    }
}

// The capabilities are owned by the shared states this drops, and each of
// those cancels its own connection on the way out.
ServiceResolverGrpcProxy::~ServiceResolverGrpcProxy() {
    impl_->calls_->close_unary();
}

::async::task<::tl::expected<::std::vector<::rosa::service::ServiceDescriptor>,
                             ::rosa::Failure<::rosa::service::ResolveError, ::rosa::TransportError>>>
ServiceResolverGrpcProxy::resolveServices(::rosa::service::ServiceKey key) {
    ServiceResolverResolveServicesRequestArguments arguments;
    arguments.key = key;
    auto call = ::std::make_shared<ServiceResolverResolveServicesCall>(
        impl_->stub_, impl_->runtime_, encodeServiceResolverResolveServicesRequest(arguments), impl_->calls_);
    impl_->runtime_->retain_handler(call);
    return call->start();
}

} // namespace rosa::service::detail
