// ts2x-generated: DO NOT EDIT.
#include "rosa/service/detail/RegistrationServiceGrpcProxy.h"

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
class RegistrationServiceOpenSessionCall final : public CompletionHandler {
   public:
    RegistrationServiceOpenSessionCall(const ::std::shared_ptr<::rosa::service::grpc::RegistrationService::Stub>& stub,
                                       const ::std::shared_ptr<RemoteRuntime>& runtime,
                                       ::rosa::service::grpc::RegistrationServiceOpenSessionRequest request,
                                       ::std::shared_ptr<ClientResources> calls)
        : stub_(stub), runtime_(runtime), calls_(::std::move(calls)), request_(::std::move(request)) {
    }

    ::async::task<::tl::expected<::rosa::service::detail::SessionInfo, ::rosa::Failure<::rosa::TransportError>>>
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
            event_.set(::tl::expected<::rosa::service::detail::SessionInfo, ::rosa::Failure<::rosa::TransportError>>(
                ::tl::unexpected(as_failure<::rosa::Failure<::rosa::TransportError>>(TransportFailure(
                    exhausted ? ::rosa::TransportError::kResourceExhausted : ::rosa::TransportError::kCancelled,
                    exhausted ? 8 : 1, exhausted ? "client unary capacity exceeded" : "client closed")))));
            return task;
        }
        runtime_->configure_unary(context_);
        reader_ = stub_->AsyncOpenSession(&context_, request_, runtime_->client_queue());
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
                auto decoded = decodeRegistrationServiceOpenSessionResponse(response_);
                if (decoded) {
                    event_.set(::std::move(*decoded));
                } else {
                    event_.set(
                        ::tl::expected<::rosa::service::detail::SessionInfo, ::rosa::Failure<::rosa::TransportError>>(
                            ::tl::unexpected(as_failure<::rosa::Failure<::rosa::TransportError>>(decoded.error()))));
                }
            } else {
                event_.set(
                    ::tl::expected<::rosa::service::detail::SessionInfo, ::rosa::Failure<::rosa::TransportError>>(
                        ::tl::unexpected(as_failure<::rosa::Failure<::rosa::TransportError>>(
                            map_transport_status(status_.error_code(), status_.error_message())))));
            }
        } catch (...) {
            event_.set_exception(::std::current_exception());
        }
    }

   private:
    ::std::shared_ptr<::rosa::service::grpc::RegistrationService::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    // The event that completes the task `start` handed out.
    ::async::event_task<::tl::expected<::rosa::service::detail::SessionInfo, ::rosa::Failure<::rosa::TransportError>>>
        event_;
    ::std::shared_ptr<ClientResources> calls_;
    ::grpc::ClientContext context_;
    ::rosa::service::grpc::RegistrationServiceOpenSessionRequest request_;
    ::rosa::service::grpc::RegistrationServiceOpenSessionResponse response_;
    ::grpc::Status status_;
    ::std::unique_ptr<::grpc::ClientAsyncResponseReader<::rosa::service::grpc::RegistrationServiceOpenSessionResponse>>
        reader_;
};

// One unary call.
//
// The Domain value is fulfilled from the call's own completion event, so
// the event is owned here rather than by the caller's stack.
class RegistrationServiceRegisterServiceCall final : public CompletionHandler {
   public:
    RegistrationServiceRegisterServiceCall(
        const ::std::shared_ptr<::rosa::service::grpc::RegistrationService::Stub>& stub,
        const ::std::shared_ptr<RemoteRuntime>& runtime,
        ::rosa::service::grpc::RegistrationServiceRegisterServiceRequest request,
        ::std::shared_ptr<ClientResources> calls)
        : stub_(stub), runtime_(runtime), calls_(::std::move(calls)), request_(::std::move(request)) {
    }

    ::async::task<
        ::tl::expected<::std::string, ::rosa::Failure<::rosa::service::RegisterServiceError, ::rosa::TransportError>>>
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
            event_.set(::tl::expected<::std::string,
                                      ::rosa::Failure<::rosa::service::RegisterServiceError, ::rosa::TransportError>>(
                ::tl::unexpected(
                    as_failure<::rosa::Failure<::rosa::service::RegisterServiceError, ::rosa::TransportError>>(
                        TransportFailure(
                            exhausted ? ::rosa::TransportError::kResourceExhausted : ::rosa::TransportError::kCancelled,
                            exhausted ? 8 : 1, exhausted ? "client unary capacity exceeded" : "client closed")))));
            return task;
        }
        runtime_->configure_unary(context_);
        reader_ = stub_->AsyncRegisterService(&context_, request_, runtime_->client_queue());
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
                auto decoded = decodeRegistrationServiceRegisterServiceResponse(response_);
                if (decoded) {
                    event_.set(::std::move(*decoded));
                } else {
                    event_.set(::tl::expected<::std::string, ::rosa::Failure<::rosa::service::RegisterServiceError,
                                                                             ::rosa::TransportError>>(
                        ::tl::unexpected(
                            as_failure<::rosa::Failure<::rosa::service::RegisterServiceError, ::rosa::TransportError>>(
                                decoded.error()))));
                }
            } else {
                event_.set(
                    ::tl::expected<::std::string,
                                   ::rosa::Failure<::rosa::service::RegisterServiceError, ::rosa::TransportError>>(
                        ::tl::unexpected(
                            as_failure<::rosa::Failure<::rosa::service::RegisterServiceError, ::rosa::TransportError>>(
                                map_transport_status(status_.error_code(), status_.error_message())))));
            }
        } catch (...) {
            event_.set_exception(::std::current_exception());
        }
    }

   private:
    ::std::shared_ptr<::rosa::service::grpc::RegistrationService::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    // The event that completes the task `start` handed out.
    ::async::event_task<
        ::tl::expected<::std::string, ::rosa::Failure<::rosa::service::RegisterServiceError, ::rosa::TransportError>>>
        event_;
    ::std::shared_ptr<ClientResources> calls_;
    ::grpc::ClientContext context_;
    ::rosa::service::grpc::RegistrationServiceRegisterServiceRequest request_;
    ::rosa::service::grpc::RegistrationServiceRegisterServiceResponse response_;
    ::grpc::Status status_;
    ::std::unique_ptr<
        ::grpc::ClientAsyncResponseReader<::rosa::service::grpc::RegistrationServiceRegisterServiceResponse>>
        reader_;
};

// One unary call.
//
// The Domain value is fulfilled from the call's own completion event, so
// the event is owned here rather than by the caller's stack.
class RegistrationServiceReportServiceStateCall final : public CompletionHandler {
   public:
    RegistrationServiceReportServiceStateCall(
        const ::std::shared_ptr<::rosa::service::grpc::RegistrationService::Stub>& stub,
        const ::std::shared_ptr<RemoteRuntime>& runtime,
        ::rosa::service::grpc::RegistrationServiceReportServiceStateRequest request,
        ::std::shared_ptr<ClientResources> calls)
        : stub_(stub), runtime_(runtime), calls_(::std::move(calls)), request_(::std::move(request)) {
    }

    ::async::task<
        ::tl::expected<void, ::rosa::Failure<::rosa::service::ServiceStateReportingError, ::rosa::TransportError>>>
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
            event_.set(::tl::expected<
                       void, ::rosa::Failure<::rosa::service::ServiceStateReportingError, ::rosa::TransportError>>(
                ::tl::unexpected(
                    as_failure<::rosa::Failure<::rosa::service::ServiceStateReportingError, ::rosa::TransportError>>(
                        TransportFailure(
                            exhausted ? ::rosa::TransportError::kResourceExhausted : ::rosa::TransportError::kCancelled,
                            exhausted ? 8 : 1, exhausted ? "client unary capacity exceeded" : "client closed")))));
            return task;
        }
        runtime_->configure_unary(context_);
        reader_ = stub_->AsyncReportServiceState(&context_, request_, runtime_->client_queue());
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
                auto decoded = decodeRegistrationServiceReportServiceStateResponse(response_);
                if (decoded) {
                    event_.set(::std::move(*decoded));
                } else {
                    event_.set(
                        ::tl::expected<
                            void, ::rosa::Failure<::rosa::service::ServiceStateReportingError, ::rosa::TransportError>>(
                            ::tl::unexpected(as_failure<::rosa::Failure<::rosa::service::ServiceStateReportingError,
                                                                        ::rosa::TransportError>>(decoded.error()))));
                }
            } else {
                event_.set(::tl::expected<
                           void, ::rosa::Failure<::rosa::service::ServiceStateReportingError, ::rosa::TransportError>>(
                    ::tl::unexpected(
                        as_failure<
                            ::rosa::Failure<::rosa::service::ServiceStateReportingError, ::rosa::TransportError>>(
                            map_transport_status(status_.error_code(), status_.error_message())))));
            }
        } catch (...) {
            event_.set_exception(::std::current_exception());
        }
    }

   private:
    ::std::shared_ptr<::rosa::service::grpc::RegistrationService::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    // The event that completes the task `start` handed out.
    ::async::event_task<
        ::tl::expected<void, ::rosa::Failure<::rosa::service::ServiceStateReportingError, ::rosa::TransportError>>>
        event_;
    ::std::shared_ptr<ClientResources> calls_;
    ::grpc::ClientContext context_;
    ::rosa::service::grpc::RegistrationServiceReportServiceStateRequest request_;
    ::rosa::service::grpc::RegistrationServiceReportServiceStateResponse response_;
    ::grpc::Status status_;
    ::std::unique_ptr<
        ::grpc::ClientAsyncResponseReader<::rosa::service::grpc::RegistrationServiceReportServiceStateResponse>>
        reader_;
};

// One unary call.
//
// The Domain value is fulfilled from the call's own completion event, so
// the event is owned here rather than by the caller's stack.
class RegistrationServiceUnregisterServiceCall final : public CompletionHandler {
   public:
    RegistrationServiceUnregisterServiceCall(
        const ::std::shared_ptr<::rosa::service::grpc::RegistrationService::Stub>& stub,
        const ::std::shared_ptr<RemoteRuntime>& runtime,
        ::rosa::service::grpc::RegistrationServiceUnregisterServiceRequest request,
        ::std::shared_ptr<ClientResources> calls)
        : stub_(stub), runtime_(runtime), calls_(::std::move(calls)), request_(::std::move(request)) {
    }

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>> start() {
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
            event_.set(::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>(
                ::tl::unexpected(as_failure<::rosa::Failure<::rosa::TransportError>>(TransportFailure(
                    exhausted ? ::rosa::TransportError::kResourceExhausted : ::rosa::TransportError::kCancelled,
                    exhausted ? 8 : 1, exhausted ? "client unary capacity exceeded" : "client closed")))));
            return task;
        }
        runtime_->configure_unary(context_);
        reader_ = stub_->AsyncUnregisterService(&context_, request_, runtime_->client_queue());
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
                auto decoded = decodeRegistrationServiceUnregisterServiceResponse(response_);
                if (decoded) {
                    event_.set(::std::move(*decoded));
                } else {
                    event_.set(::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>(
                        ::tl::unexpected(as_failure<::rosa::Failure<::rosa::TransportError>>(decoded.error()))));
                }
            } else {
                event_.set(::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>(
                    ::tl::unexpected(as_failure<::rosa::Failure<::rosa::TransportError>>(
                        map_transport_status(status_.error_code(), status_.error_message())))));
            }
        } catch (...) {
            event_.set_exception(::std::current_exception());
        }
    }

   private:
    ::std::shared_ptr<::rosa::service::grpc::RegistrationService::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    // The event that completes the task `start` handed out.
    ::async::event_task<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>> event_;
    ::std::shared_ptr<ClientResources> calls_;
    ::grpc::ClientContext context_;
    ::rosa::service::grpc::RegistrationServiceUnregisterServiceRequest request_;
    ::rosa::service::grpc::RegistrationServiceUnregisterServiceResponse response_;
    ::grpc::Status status_;
    ::std::unique_ptr<
        ::grpc::ClientAsyncResponseReader<::rosa::service::grpc::RegistrationServiceUnregisterServiceResponse>>
        reader_;
};

// One unary call.
//
// The Domain value is fulfilled from the call's own completion event, so
// the event is owned here rather than by the caller's stack.
class RegistrationServiceKeepAliveCall final : public CompletionHandler {
   public:
    RegistrationServiceKeepAliveCall(const ::std::shared_ptr<::rosa::service::grpc::RegistrationService::Stub>& stub,
                                     const ::std::shared_ptr<RemoteRuntime>& runtime,
                                     ::rosa::service::grpc::RegistrationServiceKeepAliveRequest request,
                                     ::std::shared_ptr<ClientResources> calls)
        : stub_(stub), runtime_(runtime), calls_(::std::move(calls)), request_(::std::move(request)) {
    }

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>> start() {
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
            event_.set(::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>(
                ::tl::unexpected(as_failure<::rosa::Failure<::rosa::TransportError>>(TransportFailure(
                    exhausted ? ::rosa::TransportError::kResourceExhausted : ::rosa::TransportError::kCancelled,
                    exhausted ? 8 : 1, exhausted ? "client unary capacity exceeded" : "client closed")))));
            return task;
        }
        runtime_->configure_unary(context_);
        reader_ = stub_->AsyncKeepAlive(&context_, request_, runtime_->client_queue());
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
                auto decoded = decodeRegistrationServiceKeepAliveResponse(response_);
                if (decoded) {
                    event_.set(::std::move(*decoded));
                } else {
                    event_.set(::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>(
                        ::tl::unexpected(as_failure<::rosa::Failure<::rosa::TransportError>>(decoded.error()))));
                }
            } else {
                event_.set(::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>(
                    ::tl::unexpected(as_failure<::rosa::Failure<::rosa::TransportError>>(
                        map_transport_status(status_.error_code(), status_.error_message())))));
            }
        } catch (...) {
            event_.set_exception(::std::current_exception());
        }
    }

   private:
    ::std::shared_ptr<::rosa::service::grpc::RegistrationService::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    // The event that completes the task `start` handed out.
    ::async::event_task<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>> event_;
    ::std::shared_ptr<ClientResources> calls_;
    ::grpc::ClientContext context_;
    ::rosa::service::grpc::RegistrationServiceKeepAliveRequest request_;
    ::rosa::service::grpc::RegistrationServiceKeepAliveResponse response_;
    ::grpc::Status status_;
    ::std::unique_ptr<::grpc::ClientAsyncResponseReader<::rosa::service::grpc::RegistrationServiceKeepAliveResponse>>
        reader_;
};

// One unary call.
//
// The Domain value is fulfilled from the call's own completion event, so
// the event is owned here rather than by the caller's stack.
class RegistrationServiceCloseSessionCall final : public CompletionHandler {
   public:
    RegistrationServiceCloseSessionCall(const ::std::shared_ptr<::rosa::service::grpc::RegistrationService::Stub>& stub,
                                        const ::std::shared_ptr<RemoteRuntime>& runtime,
                                        ::rosa::service::grpc::RegistrationServiceCloseSessionRequest request,
                                        ::std::shared_ptr<ClientResources> calls)
        : stub_(stub), runtime_(runtime), calls_(::std::move(calls)), request_(::std::move(request)) {
    }

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>> start() {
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
            event_.set(::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>(
                ::tl::unexpected(as_failure<::rosa::Failure<::rosa::TransportError>>(TransportFailure(
                    exhausted ? ::rosa::TransportError::kResourceExhausted : ::rosa::TransportError::kCancelled,
                    exhausted ? 8 : 1, exhausted ? "client unary capacity exceeded" : "client closed")))));
            return task;
        }
        runtime_->configure_unary(context_);
        reader_ = stub_->AsyncCloseSession(&context_, request_, runtime_->client_queue());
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
                auto decoded = decodeRegistrationServiceCloseSessionResponse(response_);
                if (decoded) {
                    event_.set(::std::move(*decoded));
                } else {
                    event_.set(::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>(
                        ::tl::unexpected(as_failure<::rosa::Failure<::rosa::TransportError>>(decoded.error()))));
                }
            } else {
                event_.set(::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>(
                    ::tl::unexpected(as_failure<::rosa::Failure<::rosa::TransportError>>(
                        map_transport_status(status_.error_code(), status_.error_message())))));
            }
        } catch (...) {
            event_.set_exception(::std::current_exception());
        }
    }

   private:
    ::std::shared_ptr<::rosa::service::grpc::RegistrationService::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    // The event that completes the task `start` handed out.
    ::async::event_task<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>> event_;
    ::std::shared_ptr<ClientResources> calls_;
    ::grpc::ClientContext context_;
    ::rosa::service::grpc::RegistrationServiceCloseSessionRequest request_;
    ::rosa::service::grpc::RegistrationServiceCloseSessionResponse response_;
    ::grpc::Status status_;
    ::std::unique_ptr<::grpc::ClientAsyncResponseReader<::rosa::service::grpc::RegistrationServiceCloseSessionResponse>>
        reader_;
};

} // namespace

// Everything one proxy owns: the connection it was given, the stub built
// from it, the runtime its completions arrive on, and one shared state per
// capability.  Capability members are prefixed so that a capability cannot
// be named into a collision with the three fixed ones.
struct RegistrationServiceGrpcProxy::Impl final {
    Impl(::std::shared_ptr<::grpc::Channel> channel, ::std::shared_ptr<RemoteRuntime> runtime,
         ::std::shared_ptr<ClientResources> calls)
        : channel_(::std::move(channel)),
          stub_(::rosa::service::grpc::RegistrationService::NewStub(channel_)),
          runtime_(::std::move(runtime)),
          calls_(::std::move(calls)) {
        (void)stub_;
    }

    ::std::shared_ptr<::grpc::Channel> channel_;
    ::std::shared_ptr<::rosa::service::grpc::RegistrationService::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    ::std::shared_ptr<ClientResources> calls_;
};

RegistrationServiceGrpcProxy::RegistrationServiceGrpcProxy(::std::shared_ptr<::grpc::Channel> channel,
                                                           ::std::shared_ptr<RemoteRuntime> runtime)
    : RegistrationServiceGrpcProxy(channel, runtime, ::std::make_shared<ClientResources>(runtime->max_client_unary())) {
}

RegistrationServiceGrpcProxy::RegistrationServiceGrpcProxy(::std::shared_ptr<::grpc::Channel> channel,
                                                           ::std::shared_ptr<RemoteRuntime> runtime,
                                                           ::std::shared_ptr<ClientResources> calls)
    : impl_(::std::make_unique<Impl>(::std::move(channel), ::std::move(runtime), ::std::move(calls))) {
    if (impl_->runtime_->client_queue() == nullptr) {
        throw ::std::invalid_argument("a proxy needs a runtime with a client completion queue");
    }
}

// The capabilities are owned by the shared states this drops, and each of
// those cancels its own connection on the way out.
RegistrationServiceGrpcProxy::~RegistrationServiceGrpcProxy() {
    impl_->calls_->close_unary();
}

::async::task<::tl::expected<::rosa::service::detail::SessionInfo, ::rosa::Failure<::rosa::TransportError>>>
RegistrationServiceGrpcProxy::openSession() {
    const RegistrationServiceOpenSessionRequestArguments arguments;
    auto call = ::std::make_shared<RegistrationServiceOpenSessionCall>(
        impl_->stub_, impl_->runtime_, encodeRegistrationServiceOpenSessionRequest(arguments), impl_->calls_);
    impl_->runtime_->retain_handler(call);
    return call->start();
}

::async::task<
    ::tl::expected<::std::string, ::rosa::Failure<::rosa::service::RegisterServiceError, ::rosa::TransportError>>>
RegistrationServiceGrpcProxy::registerService(::std::string sessionId, ::rosa::service::ServiceKey key,
                                              ::rosa::service::ServiceDescriptor serviceDescriptor) {
    RegistrationServiceRegisterServiceRequestArguments arguments;
    arguments.sessionId = sessionId;
    arguments.key = key;
    arguments.serviceDescriptor = serviceDescriptor;
    auto call = ::std::make_shared<RegistrationServiceRegisterServiceCall>(
        impl_->stub_, impl_->runtime_, encodeRegistrationServiceRegisterServiceRequest(arguments), impl_->calls_);
    impl_->runtime_->retain_handler(call);
    return call->start();
}

::async::task<
    ::tl::expected<void, ::rosa::Failure<::rosa::service::ServiceStateReportingError, ::rosa::TransportError>>>
RegistrationServiceGrpcProxy::reportServiceState(::std::string sessionId, ::rosa::service::ServiceKey key,
                                                 ::rosa::service::ServiceState state) {
    RegistrationServiceReportServiceStateRequestArguments arguments;
    arguments.sessionId = sessionId;
    arguments.key = key;
    arguments.state = state;
    auto call = ::std::make_shared<RegistrationServiceReportServiceStateCall>(
        impl_->stub_, impl_->runtime_, encodeRegistrationServiceReportServiceStateRequest(arguments), impl_->calls_);
    impl_->runtime_->retain_handler(call);
    return call->start();
}

::async::task<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>>
RegistrationServiceGrpcProxy::unregisterService(::std::string sessionId, ::rosa::service::ServiceKey key) {
    RegistrationServiceUnregisterServiceRequestArguments arguments;
    arguments.sessionId = sessionId;
    arguments.key = key;
    auto call = ::std::make_shared<RegistrationServiceUnregisterServiceCall>(
        impl_->stub_, impl_->runtime_, encodeRegistrationServiceUnregisterServiceRequest(arguments), impl_->calls_);
    impl_->runtime_->retain_handler(call);
    return call->start();
}

::async::task<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>> RegistrationServiceGrpcProxy::keepAlive(
    ::std::string sessionId) {
    RegistrationServiceKeepAliveRequestArguments arguments;
    arguments.sessionId = sessionId;
    auto call = ::std::make_shared<RegistrationServiceKeepAliveCall>(
        impl_->stub_, impl_->runtime_, encodeRegistrationServiceKeepAliveRequest(arguments), impl_->calls_);
    impl_->runtime_->retain_handler(call);
    return call->start();
}

::async::task<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>> RegistrationServiceGrpcProxy::closeSession(
    ::std::string sessionId) {
    RegistrationServiceCloseSessionRequestArguments arguments;
    arguments.sessionId = sessionId;
    auto call = ::std::make_shared<RegistrationServiceCloseSessionCall>(
        impl_->stub_, impl_->runtime_, encodeRegistrationServiceCloseSessionRequest(arguments), impl_->calls_);
    impl_->runtime_->retain_handler(call);
    return call->start();
}

} // namespace rosa::service::detail
