// ts2x-generated: DO NOT EDIT.
#include "rosa/behavior/detail/SkillExecutionGatewayGrpcProxy.h"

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

#include "rosa/behavior/detail/BehaviorCodec.h"
#include "rosa/behavior/grpc/behavior.grpc.pb.h"
#include "rosa/behavior/grpc/behavior.pb.h"

namespace rosa::behavior::detail {

namespace {

// One unary call.
//
// The Domain value is fulfilled from the call's own completion event, so
// the event is owned here rather than by the caller's stack.
class SkillExecutionGatewayReportProgressCall final : public CompletionHandler {
   public:
    SkillExecutionGatewayReportProgressCall(
        const ::std::shared_ptr<::rosa::behavior::grpc::SkillExecutionGateway::Stub>& stub,
        const ::std::shared_ptr<RemoteRuntime>& runtime,
        ::rosa::behavior::grpc::SkillExecutionGatewayReportProgressRequest request,
        ::std::shared_ptr<ClientResources> calls)
        : stub_(stub), runtime_(runtime), calls_(::std::move(calls)), request_(::std::move(request)) {
    }

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                       ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>>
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
                ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                     ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>(
                    ::tl::unexpected(
                        as_failure<::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                   ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>(
                            TransportFailure(exhausted ? ::rosa::TransportError::kResourceExhausted
                                                       : ::rosa::TransportError::kCancelled,
                                             exhausted ? 8 : 1,
                                             exhausted ? "client unary capacity exceeded" : "client closed")))));
            return task;
        }
        runtime_->configure_unary(context_);
        reader_ = stub_->AsyncReportProgress(&context_, request_, runtime_->client_queue());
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
                auto decoded = decodeSkillExecutionGatewayReportProgressResponse(response_);
                if (decoded) {
                    event_.set(::std::move(*decoded));
                } else {
                    event_.set(::tl::expected<
                               void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                     ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>(
                        ::tl::unexpected(
                            as_failure<::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                       ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>(
                                decoded.error()))));
                }
            } else {
                event_.set(
                    ::tl::expected<void,
                                   ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                   ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>(
                        ::tl::unexpected(
                            as_failure<::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                       ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>(
                                map_transport_status(status_.error_code(), status_.error_message())))));
            }
        } catch (...) {
            event_.set_exception(::std::current_exception());
        }
    }

   private:
    ::std::shared_ptr<::rosa::behavior::grpc::SkillExecutionGateway::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    // The event that completes the task `start` handed out.
    ::async::event_task<
        ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                             ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>>
        event_;
    ::std::shared_ptr<ClientResources> calls_;
    ::grpc::ClientContext context_;
    ::rosa::behavior::grpc::SkillExecutionGatewayReportProgressRequest request_;
    ::rosa::behavior::grpc::SkillExecutionGatewayReportProgressResponse response_;
    ::grpc::Status status_;
    ::std::unique_ptr<
        ::grpc::ClientAsyncResponseReader<::rosa::behavior::grpc::SkillExecutionGatewayReportProgressResponse>>
        reader_;
};

// One unary call.
//
// The Domain value is fulfilled from the call's own completion event, so
// the event is owned here rather than by the caller's stack.
class SkillExecutionGatewayReportCheckpointCall final : public CompletionHandler {
   public:
    SkillExecutionGatewayReportCheckpointCall(
        const ::std::shared_ptr<::rosa::behavior::grpc::SkillExecutionGateway::Stub>& stub,
        const ::std::shared_ptr<RemoteRuntime>& runtime,
        ::rosa::behavior::grpc::SkillExecutionGatewayReportCheckpointRequest request,
        ::std::shared_ptr<ClientResources> calls)
        : stub_(stub), runtime_(runtime), calls_(::std::move(calls)), request_(::std::move(request)) {
    }

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                       ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>>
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
                ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                     ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>(
                    ::tl::unexpected(
                        as_failure<::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                   ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>(
                            TransportFailure(exhausted ? ::rosa::TransportError::kResourceExhausted
                                                       : ::rosa::TransportError::kCancelled,
                                             exhausted ? 8 : 1,
                                             exhausted ? "client unary capacity exceeded" : "client closed")))));
            return task;
        }
        runtime_->configure_unary(context_);
        reader_ = stub_->AsyncReportCheckpoint(&context_, request_, runtime_->client_queue());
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
                auto decoded = decodeSkillExecutionGatewayReportCheckpointResponse(response_);
                if (decoded) {
                    event_.set(::std::move(*decoded));
                } else {
                    event_.set(::tl::expected<
                               void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                     ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>(
                        ::tl::unexpected(
                            as_failure<::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                       ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>(
                                decoded.error()))));
                }
            } else {
                event_.set(
                    ::tl::expected<void,
                                   ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                   ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>(
                        ::tl::unexpected(
                            as_failure<::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                       ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>(
                                map_transport_status(status_.error_code(), status_.error_message())))));
            }
        } catch (...) {
            event_.set_exception(::std::current_exception());
        }
    }

   private:
    ::std::shared_ptr<::rosa::behavior::grpc::SkillExecutionGateway::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    // The event that completes the task `start` handed out.
    ::async::event_task<
        ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                             ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>>
        event_;
    ::std::shared_ptr<ClientResources> calls_;
    ::grpc::ClientContext context_;
    ::rosa::behavior::grpc::SkillExecutionGatewayReportCheckpointRequest request_;
    ::rosa::behavior::grpc::SkillExecutionGatewayReportCheckpointResponse response_;
    ::grpc::Status status_;
    ::std::unique_ptr<
        ::grpc::ClientAsyncResponseReader<::rosa::behavior::grpc::SkillExecutionGatewayReportCheckpointResponse>>
        reader_;
};

// One unary call.
//
// The Domain value is fulfilled from the call's own completion event, so
// the event is owned here rather than by the caller's stack.
class SkillExecutionGatewayReportPausedCall final : public CompletionHandler {
   public:
    SkillExecutionGatewayReportPausedCall(
        const ::std::shared_ptr<::rosa::behavior::grpc::SkillExecutionGateway::Stub>& stub,
        const ::std::shared_ptr<RemoteRuntime>& runtime,
        ::rosa::behavior::grpc::SkillExecutionGatewayReportPausedRequest request,
        ::std::shared_ptr<ClientResources> calls)
        : stub_(stub), runtime_(runtime), calls_(::std::move(calls)), request_(::std::move(request)) {
    }

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                       ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>>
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
                ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                     ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>(
                    ::tl::unexpected(
                        as_failure<::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                   ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>(
                            TransportFailure(exhausted ? ::rosa::TransportError::kResourceExhausted
                                                       : ::rosa::TransportError::kCancelled,
                                             exhausted ? 8 : 1,
                                             exhausted ? "client unary capacity exceeded" : "client closed")))));
            return task;
        }
        runtime_->configure_unary(context_);
        reader_ = stub_->AsyncReportPaused(&context_, request_, runtime_->client_queue());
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
                auto decoded = decodeSkillExecutionGatewayReportPausedResponse(response_);
                if (decoded) {
                    event_.set(::std::move(*decoded));
                } else {
                    event_.set(::tl::expected<
                               void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                     ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>(
                        ::tl::unexpected(
                            as_failure<::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                       ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>(
                                decoded.error()))));
                }
            } else {
                event_.set(
                    ::tl::expected<void,
                                   ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                   ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>(
                        ::tl::unexpected(
                            as_failure<::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                       ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>(
                                map_transport_status(status_.error_code(), status_.error_message())))));
            }
        } catch (...) {
            event_.set_exception(::std::current_exception());
        }
    }

   private:
    ::std::shared_ptr<::rosa::behavior::grpc::SkillExecutionGateway::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    // The event that completes the task `start` handed out.
    ::async::event_task<
        ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                             ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>>
        event_;
    ::std::shared_ptr<ClientResources> calls_;
    ::grpc::ClientContext context_;
    ::rosa::behavior::grpc::SkillExecutionGatewayReportPausedRequest request_;
    ::rosa::behavior::grpc::SkillExecutionGatewayReportPausedResponse response_;
    ::grpc::Status status_;
    ::std::unique_ptr<
        ::grpc::ClientAsyncResponseReader<::rosa::behavior::grpc::SkillExecutionGatewayReportPausedResponse>>
        reader_;
};

// One unary call.
//
// The Domain value is fulfilled from the call's own completion event, so
// the event is owned here rather than by the caller's stack.
class SkillExecutionGatewayReportResumeInterventionCall final : public CompletionHandler {
   public:
    SkillExecutionGatewayReportResumeInterventionCall(
        const ::std::shared_ptr<::rosa::behavior::grpc::SkillExecutionGateway::Stub>& stub,
        const ::std::shared_ptr<RemoteRuntime>& runtime,
        ::rosa::behavior::grpc::SkillExecutionGatewayReportResumeInterventionRequest request,
        ::std::shared_ptr<ClientResources> calls)
        : stub_(stub), runtime_(runtime), calls_(::std::move(calls)), request_(::std::move(request)) {
    }

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                       ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>>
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
                ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                     ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>(
                    ::tl::unexpected(
                        as_failure<::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                   ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>(
                            TransportFailure(exhausted ? ::rosa::TransportError::kResourceExhausted
                                                       : ::rosa::TransportError::kCancelled,
                                             exhausted ? 8 : 1,
                                             exhausted ? "client unary capacity exceeded" : "client closed")))));
            return task;
        }
        runtime_->configure_unary(context_);
        reader_ = stub_->AsyncReportResumeIntervention(&context_, request_, runtime_->client_queue());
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
                auto decoded = decodeSkillExecutionGatewayReportResumeInterventionResponse(response_);
                if (decoded) {
                    event_.set(::std::move(*decoded));
                } else {
                    event_.set(::tl::expected<
                               void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                     ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>(
                        ::tl::unexpected(
                            as_failure<::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                       ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>(
                                decoded.error()))));
                }
            } else {
                event_.set(
                    ::tl::expected<void,
                                   ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                   ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>(
                        ::tl::unexpected(
                            as_failure<::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                       ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>(
                                map_transport_status(status_.error_code(), status_.error_message())))));
            }
        } catch (...) {
            event_.set_exception(::std::current_exception());
        }
    }

   private:
    ::std::shared_ptr<::rosa::behavior::grpc::SkillExecutionGateway::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    // The event that completes the task `start` handed out.
    ::async::event_task<
        ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                             ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>>
        event_;
    ::std::shared_ptr<ClientResources> calls_;
    ::grpc::ClientContext context_;
    ::rosa::behavior::grpc::SkillExecutionGatewayReportResumeInterventionRequest request_;
    ::rosa::behavior::grpc::SkillExecutionGatewayReportResumeInterventionResponse response_;
    ::grpc::Status status_;
    ::std::unique_ptr<::grpc::ClientAsyncResponseReader<
        ::rosa::behavior::grpc::SkillExecutionGatewayReportResumeInterventionResponse>>
        reader_;
};

// One unary call.
//
// The Domain value is fulfilled from the call's own completion event, so
// the event is owned here rather than by the caller's stack.
class SkillExecutionGatewayClearResumeInterventionCall final : public CompletionHandler {
   public:
    SkillExecutionGatewayClearResumeInterventionCall(
        const ::std::shared_ptr<::rosa::behavior::grpc::SkillExecutionGateway::Stub>& stub,
        const ::std::shared_ptr<RemoteRuntime>& runtime,
        ::rosa::behavior::grpc::SkillExecutionGatewayClearResumeInterventionRequest request,
        ::std::shared_ptr<ClientResources> calls)
        : stub_(stub), runtime_(runtime), calls_(::std::move(calls)), request_(::std::move(request)) {
    }

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                       ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>>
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
                ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                     ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>(
                    ::tl::unexpected(
                        as_failure<::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                   ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>(
                            TransportFailure(exhausted ? ::rosa::TransportError::kResourceExhausted
                                                       : ::rosa::TransportError::kCancelled,
                                             exhausted ? 8 : 1,
                                             exhausted ? "client unary capacity exceeded" : "client closed")))));
            return task;
        }
        runtime_->configure_unary(context_);
        reader_ = stub_->AsyncClearResumeIntervention(&context_, request_, runtime_->client_queue());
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
                auto decoded = decodeSkillExecutionGatewayClearResumeInterventionResponse(response_);
                if (decoded) {
                    event_.set(::std::move(*decoded));
                } else {
                    event_.set(::tl::expected<
                               void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                     ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>(
                        ::tl::unexpected(
                            as_failure<::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                       ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>(
                                decoded.error()))));
                }
            } else {
                event_.set(
                    ::tl::expected<void,
                                   ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                   ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>(
                        ::tl::unexpected(
                            as_failure<::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                       ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>(
                                map_transport_status(status_.error_code(), status_.error_message())))));
            }
        } catch (...) {
            event_.set_exception(::std::current_exception());
        }
    }

   private:
    ::std::shared_ptr<::rosa::behavior::grpc::SkillExecutionGateway::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    // The event that completes the task `start` handed out.
    ::async::event_task<
        ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                             ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>>
        event_;
    ::std::shared_ptr<ClientResources> calls_;
    ::grpc::ClientContext context_;
    ::rosa::behavior::grpc::SkillExecutionGatewayClearResumeInterventionRequest request_;
    ::rosa::behavior::grpc::SkillExecutionGatewayClearResumeInterventionResponse response_;
    ::grpc::Status status_;
    ::std::unique_ptr<
        ::grpc::ClientAsyncResponseReader<::rosa::behavior::grpc::SkillExecutionGatewayClearResumeInterventionResponse>>
        reader_;
};

// One unary call.
//
// The Domain value is fulfilled from the call's own completion event, so
// the event is owned here rather than by the caller's stack.
class SkillExecutionGatewayReportSucceededCall final : public CompletionHandler {
   public:
    SkillExecutionGatewayReportSucceededCall(
        const ::std::shared_ptr<::rosa::behavior::grpc::SkillExecutionGateway::Stub>& stub,
        const ::std::shared_ptr<RemoteRuntime>& runtime,
        ::rosa::behavior::grpc::SkillExecutionGatewayReportSucceededRequest request,
        ::std::shared_ptr<ClientResources> calls)
        : stub_(stub), runtime_(runtime), calls_(::std::move(calls)), request_(::std::move(request)) {
    }

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                       ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>>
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
                ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                     ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>(
                    ::tl::unexpected(
                        as_failure<::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                   ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>(
                            TransportFailure(exhausted ? ::rosa::TransportError::kResourceExhausted
                                                       : ::rosa::TransportError::kCancelled,
                                             exhausted ? 8 : 1,
                                             exhausted ? "client unary capacity exceeded" : "client closed")))));
            return task;
        }
        runtime_->configure_unary(context_);
        reader_ = stub_->AsyncReportSucceeded(&context_, request_, runtime_->client_queue());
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
                auto decoded = decodeSkillExecutionGatewayReportSucceededResponse(response_);
                if (decoded) {
                    event_.set(::std::move(*decoded));
                } else {
                    event_.set(::tl::expected<
                               void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                     ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>(
                        ::tl::unexpected(
                            as_failure<::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                       ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>(
                                decoded.error()))));
                }
            } else {
                event_.set(
                    ::tl::expected<void,
                                   ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                   ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>(
                        ::tl::unexpected(
                            as_failure<::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                       ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>(
                                map_transport_status(status_.error_code(), status_.error_message())))));
            }
        } catch (...) {
            event_.set_exception(::std::current_exception());
        }
    }

   private:
    ::std::shared_ptr<::rosa::behavior::grpc::SkillExecutionGateway::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    // The event that completes the task `start` handed out.
    ::async::event_task<
        ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                             ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>>
        event_;
    ::std::shared_ptr<ClientResources> calls_;
    ::grpc::ClientContext context_;
    ::rosa::behavior::grpc::SkillExecutionGatewayReportSucceededRequest request_;
    ::rosa::behavior::grpc::SkillExecutionGatewayReportSucceededResponse response_;
    ::grpc::Status status_;
    ::std::unique_ptr<
        ::grpc::ClientAsyncResponseReader<::rosa::behavior::grpc::SkillExecutionGatewayReportSucceededResponse>>
        reader_;
};

// One unary call.
//
// The Domain value is fulfilled from the call's own completion event, so
// the event is owned here rather than by the caller's stack.
class SkillExecutionGatewayReportFailedCall final : public CompletionHandler {
   public:
    SkillExecutionGatewayReportFailedCall(
        const ::std::shared_ptr<::rosa::behavior::grpc::SkillExecutionGateway::Stub>& stub,
        const ::std::shared_ptr<RemoteRuntime>& runtime,
        ::rosa::behavior::grpc::SkillExecutionGatewayReportFailedRequest request,
        ::std::shared_ptr<ClientResources> calls)
        : stub_(stub), runtime_(runtime), calls_(::std::move(calls)), request_(::std::move(request)) {
    }

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                       ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>>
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
                ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                     ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>(
                    ::tl::unexpected(
                        as_failure<::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                   ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>(
                            TransportFailure(exhausted ? ::rosa::TransportError::kResourceExhausted
                                                       : ::rosa::TransportError::kCancelled,
                                             exhausted ? 8 : 1,
                                             exhausted ? "client unary capacity exceeded" : "client closed")))));
            return task;
        }
        runtime_->configure_unary(context_);
        reader_ = stub_->AsyncReportFailed(&context_, request_, runtime_->client_queue());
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
                auto decoded = decodeSkillExecutionGatewayReportFailedResponse(response_);
                if (decoded) {
                    event_.set(::std::move(*decoded));
                } else {
                    event_.set(::tl::expected<
                               void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                     ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>(
                        ::tl::unexpected(
                            as_failure<::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                       ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>(
                                decoded.error()))));
                }
            } else {
                event_.set(
                    ::tl::expected<void,
                                   ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                   ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>(
                        ::tl::unexpected(
                            as_failure<::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                       ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>(
                                map_transport_status(status_.error_code(), status_.error_message())))));
            }
        } catch (...) {
            event_.set_exception(::std::current_exception());
        }
    }

   private:
    ::std::shared_ptr<::rosa::behavior::grpc::SkillExecutionGateway::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    // The event that completes the task `start` handed out.
    ::async::event_task<
        ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                             ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>>
        event_;
    ::std::shared_ptr<ClientResources> calls_;
    ::grpc::ClientContext context_;
    ::rosa::behavior::grpc::SkillExecutionGatewayReportFailedRequest request_;
    ::rosa::behavior::grpc::SkillExecutionGatewayReportFailedResponse response_;
    ::grpc::Status status_;
    ::std::unique_ptr<
        ::grpc::ClientAsyncResponseReader<::rosa::behavior::grpc::SkillExecutionGatewayReportFailedResponse>>
        reader_;
};

// One unary call.
//
// The Domain value is fulfilled from the call's own completion event, so
// the event is owned here rather than by the caller's stack.
class SkillExecutionGatewayReportStoppedCall final : public CompletionHandler {
   public:
    SkillExecutionGatewayReportStoppedCall(
        const ::std::shared_ptr<::rosa::behavior::grpc::SkillExecutionGateway::Stub>& stub,
        const ::std::shared_ptr<RemoteRuntime>& runtime,
        ::rosa::behavior::grpc::SkillExecutionGatewayReportStoppedRequest request,
        ::std::shared_ptr<ClientResources> calls)
        : stub_(stub), runtime_(runtime), calls_(::std::move(calls)), request_(::std::move(request)) {
    }

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                       ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>>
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
                ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                     ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>(
                    ::tl::unexpected(
                        as_failure<::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                   ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>(
                            TransportFailure(exhausted ? ::rosa::TransportError::kResourceExhausted
                                                       : ::rosa::TransportError::kCancelled,
                                             exhausted ? 8 : 1,
                                             exhausted ? "client unary capacity exceeded" : "client closed")))));
            return task;
        }
        runtime_->configure_unary(context_);
        reader_ = stub_->AsyncReportStopped(&context_, request_, runtime_->client_queue());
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
                auto decoded = decodeSkillExecutionGatewayReportStoppedResponse(response_);
                if (decoded) {
                    event_.set(::std::move(*decoded));
                } else {
                    event_.set(::tl::expected<
                               void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                     ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>(
                        ::tl::unexpected(
                            as_failure<::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                       ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>(
                                decoded.error()))));
                }
            } else {
                event_.set(
                    ::tl::expected<void,
                                   ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                   ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>(
                        ::tl::unexpected(
                            as_failure<::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                       ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>(
                                map_transport_status(status_.error_code(), status_.error_message())))));
            }
        } catch (...) {
            event_.set_exception(::std::current_exception());
        }
    }

   private:
    ::std::shared_ptr<::rosa::behavior::grpc::SkillExecutionGateway::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    // The event that completes the task `start` handed out.
    ::async::event_task<
        ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                             ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>>
        event_;
    ::std::shared_ptr<ClientResources> calls_;
    ::grpc::ClientContext context_;
    ::rosa::behavior::grpc::SkillExecutionGatewayReportStoppedRequest request_;
    ::rosa::behavior::grpc::SkillExecutionGatewayReportStoppedResponse response_;
    ::grpc::Status status_;
    ::std::unique_ptr<
        ::grpc::ClientAsyncResponseReader<::rosa::behavior::grpc::SkillExecutionGatewayReportStoppedResponse>>
        reader_;
};

// One unary call.
//
// The Domain value is fulfilled from the call's own completion event, so
// the event is owned here rather than by the caller's stack.
class SkillExecutionGatewayStartChildCall final : public CompletionHandler {
   public:
    SkillExecutionGatewayStartChildCall(
        const ::std::shared_ptr<::rosa::behavior::grpc::SkillExecutionGateway::Stub>& stub,
        const ::std::shared_ptr<RemoteRuntime>& runtime,
        ::rosa::behavior::grpc::SkillExecutionGatewayStartChildRequest request,
        ::std::shared_ptr<ClientResources> calls)
        : stub_(stub), runtime_(runtime), calls_(::std::move(calls)), request_(::std::move(request)) {
    }

    ::async::task<::tl::expected<::rosa::behavior::SkillExecution,
                                 ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                 ::rosa::behavior::StartChildSkillError, ::rosa::TransportError>>>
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
            event_.set(::tl::expected<::rosa::behavior::SkillExecution,
                                      ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                      ::rosa::behavior::StartChildSkillError, ::rosa::TransportError>>(
                ::tl::unexpected(
                    as_failure<::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                               ::rosa::behavior::StartChildSkillError, ::rosa::TransportError>>(
                        TransportFailure(
                            exhausted ? ::rosa::TransportError::kResourceExhausted : ::rosa::TransportError::kCancelled,
                            exhausted ? 8 : 1, exhausted ? "client unary capacity exceeded" : "client closed")))));
            return task;
        }
        runtime_->configure_unary(context_);
        reader_ = stub_->AsyncStartChild(&context_, request_, runtime_->client_queue());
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
                auto decoded = decodeSkillExecutionGatewayStartChildResponse(response_);
                if (decoded) {
                    event_.set(::std::move(*decoded));
                } else {
                    event_.set(
                        ::tl::expected<::rosa::behavior::SkillExecution,
                                       ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                       ::rosa::behavior::StartChildSkillError, ::rosa::TransportError>>(
                            ::tl::unexpected(as_failure<::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                                        ::rosa::behavior::StartChildSkillError,
                                                                        ::rosa::TransportError>>(decoded.error()))));
                }
            } else {
                event_.set(
                    ::tl::expected<::rosa::behavior::SkillExecution,
                                   ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                   ::rosa::behavior::StartChildSkillError, ::rosa::TransportError>>(
                        ::tl::unexpected(
                            as_failure<::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                       ::rosa::behavior::StartChildSkillError, ::rosa::TransportError>>(
                                map_transport_status(status_.error_code(), status_.error_message())))));
            }
        } catch (...) {
            event_.set_exception(::std::current_exception());
        }
    }

   private:
    ::std::shared_ptr<::rosa::behavior::grpc::SkillExecutionGateway::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    // The event that completes the task `start` handed out.
    ::async::event_task<::tl::expected<::rosa::behavior::SkillExecution,
                                       ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                       ::rosa::behavior::StartChildSkillError, ::rosa::TransportError>>>
        event_;
    ::std::shared_ptr<ClientResources> calls_;
    ::grpc::ClientContext context_;
    ::rosa::behavior::grpc::SkillExecutionGatewayStartChildRequest request_;
    ::rosa::behavior::grpc::SkillExecutionGatewayStartChildResponse response_;
    ::grpc::Status status_;
    ::std::unique_ptr<
        ::grpc::ClientAsyncResponseReader<::rosa::behavior::grpc::SkillExecutionGatewayStartChildResponse>>
        reader_;
};

// One unary call.
//
// The Domain value is fulfilled from the call's own completion event, so
// the event is owned here rather than by the caller's stack.
class SkillExecutionGatewayPauseChildCall final : public CompletionHandler {
   public:
    SkillExecutionGatewayPauseChildCall(
        const ::std::shared_ptr<::rosa::behavior::grpc::SkillExecutionGateway::Stub>& stub,
        const ::std::shared_ptr<RemoteRuntime>& runtime,
        ::rosa::behavior::grpc::SkillExecutionGatewayPauseChildRequest request,
        ::std::shared_ptr<ClientResources> calls)
        : stub_(stub), runtime_(runtime), calls_(::std::move(calls)), request_(::std::move(request)) {
    }

    ::async::task<
        ::tl::expected<void, ::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError,
                                             ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>>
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
                       void, ::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError,
                                             ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>(
                ::tl::unexpected(
                    as_failure<
                        ::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError,
                                        ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>(
                        TransportFailure(
                            exhausted ? ::rosa::TransportError::kResourceExhausted : ::rosa::TransportError::kCancelled,
                            exhausted ? 8 : 1, exhausted ? "client unary capacity exceeded" : "client closed")))));
            return task;
        }
        runtime_->configure_unary(context_);
        reader_ = stub_->AsyncPauseChild(&context_, request_, runtime_->client_queue());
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
                auto decoded = decodeSkillExecutionGatewayPauseChildResponse(response_);
                if (decoded) {
                    event_.set(::std::move(*decoded));
                } else {
                    event_.set(::tl::expected<void, ::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError,
                                                                    ::rosa::behavior::detail::SkillHostSessionError,
                                                                    ::rosa::TransportError>>(
                        ::tl::unexpected(as_failure<::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError,
                                                                    ::rosa::behavior::detail::SkillHostSessionError,
                                                                    ::rosa::TransportError>>(decoded.error()))));
                }
            } else {
                event_.set(
                    ::tl::expected<
                        void, ::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError,
                                              ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>(
                        ::tl::unexpected(as_failure<::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError,
                                                                    ::rosa::behavior::detail::SkillHostSessionError,
                                                                    ::rosa::TransportError>>(
                            map_transport_status(status_.error_code(), status_.error_message())))));
            }
        } catch (...) {
            event_.set_exception(::std::current_exception());
        }
    }

   private:
    ::std::shared_ptr<::rosa::behavior::grpc::SkillExecutionGateway::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    // The event that completes the task `start` handed out.
    ::async::event_task<
        ::tl::expected<void, ::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError,
                                             ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>>
        event_;
    ::std::shared_ptr<ClientResources> calls_;
    ::grpc::ClientContext context_;
    ::rosa::behavior::grpc::SkillExecutionGatewayPauseChildRequest request_;
    ::rosa::behavior::grpc::SkillExecutionGatewayPauseChildResponse response_;
    ::grpc::Status status_;
    ::std::unique_ptr<
        ::grpc::ClientAsyncResponseReader<::rosa::behavior::grpc::SkillExecutionGatewayPauseChildResponse>>
        reader_;
};

// One unary call.
//
// The Domain value is fulfilled from the call's own completion event, so
// the event is owned here rather than by the caller's stack.
class SkillExecutionGatewayResumeChildCall final : public CompletionHandler {
   public:
    SkillExecutionGatewayResumeChildCall(
        const ::std::shared_ptr<::rosa::behavior::grpc::SkillExecutionGateway::Stub>& stub,
        const ::std::shared_ptr<RemoteRuntime>& runtime,
        ::rosa::behavior::grpc::SkillExecutionGatewayResumeChildRequest request,
        ::std::shared_ptr<ClientResources> calls)
        : stub_(stub), runtime_(runtime), calls_(::std::move(calls)), request_(::std::move(request)) {
    }

    ::async::task<
        ::tl::expected<void, ::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError,
                                             ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>>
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
                       void, ::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError,
                                             ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>(
                ::tl::unexpected(
                    as_failure<
                        ::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError,
                                        ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>(
                        TransportFailure(
                            exhausted ? ::rosa::TransportError::kResourceExhausted : ::rosa::TransportError::kCancelled,
                            exhausted ? 8 : 1, exhausted ? "client unary capacity exceeded" : "client closed")))));
            return task;
        }
        runtime_->configure_unary(context_);
        reader_ = stub_->AsyncResumeChild(&context_, request_, runtime_->client_queue());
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
                auto decoded = decodeSkillExecutionGatewayResumeChildResponse(response_);
                if (decoded) {
                    event_.set(::std::move(*decoded));
                } else {
                    event_.set(::tl::expected<void, ::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError,
                                                                    ::rosa::behavior::detail::SkillHostSessionError,
                                                                    ::rosa::TransportError>>(
                        ::tl::unexpected(as_failure<::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError,
                                                                    ::rosa::behavior::detail::SkillHostSessionError,
                                                                    ::rosa::TransportError>>(decoded.error()))));
                }
            } else {
                event_.set(
                    ::tl::expected<
                        void, ::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError,
                                              ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>(
                        ::tl::unexpected(as_failure<::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError,
                                                                    ::rosa::behavior::detail::SkillHostSessionError,
                                                                    ::rosa::TransportError>>(
                            map_transport_status(status_.error_code(), status_.error_message())))));
            }
        } catch (...) {
            event_.set_exception(::std::current_exception());
        }
    }

   private:
    ::std::shared_ptr<::rosa::behavior::grpc::SkillExecutionGateway::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    // The event that completes the task `start` handed out.
    ::async::event_task<
        ::tl::expected<void, ::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError,
                                             ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>>
        event_;
    ::std::shared_ptr<ClientResources> calls_;
    ::grpc::ClientContext context_;
    ::rosa::behavior::grpc::SkillExecutionGatewayResumeChildRequest request_;
    ::rosa::behavior::grpc::SkillExecutionGatewayResumeChildResponse response_;
    ::grpc::Status status_;
    ::std::unique_ptr<
        ::grpc::ClientAsyncResponseReader<::rosa::behavior::grpc::SkillExecutionGatewayResumeChildResponse>>
        reader_;
};

// One unary call.
//
// The Domain value is fulfilled from the call's own completion event, so
// the event is owned here rather than by the caller's stack.
class SkillExecutionGatewayStopChildCall final : public CompletionHandler {
   public:
    SkillExecutionGatewayStopChildCall(
        const ::std::shared_ptr<::rosa::behavior::grpc::SkillExecutionGateway::Stub>& stub,
        const ::std::shared_ptr<RemoteRuntime>& runtime,
        ::rosa::behavior::grpc::SkillExecutionGatewayStopChildRequest request, ::std::shared_ptr<ClientResources> calls)
        : stub_(stub), runtime_(runtime), calls_(::std::move(calls)), request_(::std::move(request)) {
    }

    ::async::task<
        ::tl::expected<void, ::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError,
                                             ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>>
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
                       void, ::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError,
                                             ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>(
                ::tl::unexpected(
                    as_failure<
                        ::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError,
                                        ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>(
                        TransportFailure(
                            exhausted ? ::rosa::TransportError::kResourceExhausted : ::rosa::TransportError::kCancelled,
                            exhausted ? 8 : 1, exhausted ? "client unary capacity exceeded" : "client closed")))));
            return task;
        }
        runtime_->configure_unary(context_);
        reader_ = stub_->AsyncStopChild(&context_, request_, runtime_->client_queue());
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
                auto decoded = decodeSkillExecutionGatewayStopChildResponse(response_);
                if (decoded) {
                    event_.set(::std::move(*decoded));
                } else {
                    event_.set(::tl::expected<void, ::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError,
                                                                    ::rosa::behavior::detail::SkillHostSessionError,
                                                                    ::rosa::TransportError>>(
                        ::tl::unexpected(as_failure<::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError,
                                                                    ::rosa::behavior::detail::SkillHostSessionError,
                                                                    ::rosa::TransportError>>(decoded.error()))));
                }
            } else {
                event_.set(
                    ::tl::expected<
                        void, ::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError,
                                              ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>(
                        ::tl::unexpected(as_failure<::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError,
                                                                    ::rosa::behavior::detail::SkillHostSessionError,
                                                                    ::rosa::TransportError>>(
                            map_transport_status(status_.error_code(), status_.error_message())))));
            }
        } catch (...) {
            event_.set_exception(::std::current_exception());
        }
    }

   private:
    ::std::shared_ptr<::rosa::behavior::grpc::SkillExecutionGateway::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    // The event that completes the task `start` handed out.
    ::async::event_task<
        ::tl::expected<void, ::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError,
                                             ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>>
        event_;
    ::std::shared_ptr<ClientResources> calls_;
    ::grpc::ClientContext context_;
    ::rosa::behavior::grpc::SkillExecutionGatewayStopChildRequest request_;
    ::rosa::behavior::grpc::SkillExecutionGatewayStopChildResponse response_;
    ::grpc::Status status_;
    ::std::unique_ptr<::grpc::ClientAsyncResponseReader<::rosa::behavior::grpc::SkillExecutionGatewayStopChildResponse>>
        reader_;
};

class SkillExecutionGatewayObserveChildStatusStreamConnection;

// One capability of one proxy.
//
// The Domain handle is created once and outlives every connection made
// through it, so a subscriber that arrives after the previous stream
// ended is served by a new one.  The connection itself is opened by the
// first subscriber and cancelled by the last, which is what makes an
// unwatched capability cost nothing.
class SkillExecutionGatewayObserveChildStatusStream final
    : public ::std::enable_shared_from_this<SkillExecutionGatewayObserveChildStatusStream>,
      public ClientResource {
   public:
    using decltype_issue = ::rosa::Issue<::rosa::behavior::ChildSkillObservationError,
                                         ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>;
    SkillExecutionGatewayObserveChildStatusStream(
        const ::std::shared_ptr<::rosa::behavior::grpc::SkillExecutionGateway::Stub>& stub,
        const ::std::shared_ptr<RemoteRuntime>& runtime, const ::std::shared_ptr<ClientResources>& calls,
        ::rosa::behavior::SkillHostSessionId sessionId, ::rosa::behavior::SkillExecutionId parentExecutionId,
        ::rosa::behavior::SkillExecutionId childExecutionId)
        : stub_(stub),
          runtime_(runtime),
          calls_(calls),
          request_(encodeSkillExecutionGatewayObserveChildStatusRequest(
              SkillExecutionGatewayObserveChildStatusRequestArguments{sessionId, parentExecutionId,
                                                                      childExecutionId})) {
    }

    // A handle that goes away takes its stream with it: a connection left
    // open would outlive the Domain handle it was feeding, and the
    // operation that reads it would still be holding a subscriber that is
    // gone.
    ~SkillExecutionGatewayObserveChildStatusStream() {
        stop();
    }

    // Installs the observer that opens and closes the connection.  It is a
    // separate step because it needs a shared pointer to this state, which
    // a constructor does not have.
    void attach() {
        sink_.onSessionSubscribers([weak = ::std::weak_ptr<SkillExecutionGatewayObserveChildStatusStream>(
                                        shared_from_this())](size_t count, uint64_t token) {
            if (auto self = weak.lock())
                self->onSubscribers(count, token);
        });
        calls_->add_resource(shared_from_this());
    }

    // The handle keeps this state alive: a capability a method
    // returned has no other owner once the call that built it returned,
    // and a handle whose state died under it would be a handle that
    // silently stopped delivering.
    ::rosa::StateView<::rosa::behavior::SkillStatus,
                      ::rosa::Issue<::rosa::behavior::ChildSkillObservationError,
                                    ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>
    handle() {
        return sink_.view(shared_from_this());
    }

    // Ends the logical stream.  A subscriber that arrives afterwards is
    // served by a new connection, which is what makes a cancelled capability
    // recoverable.
    void close(uint64_t token) {
        if (isClosing())
            sink_.close();
        else
            sink_.finishSession(token);
    }

    bool isClosing() {
        return closed_.load() || calls_->closed() || runtime_->stopping();
    }
    void close() noexcept override;
    void transportFailure(const TransportFailure& failure, uint64_t token) {
        if (!isClosing())
            sink_.issue(
                as_failure<::rosa::Issue<::rosa::behavior::ChildSkillObservationError,
                                         ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>(
                    failure),
                token);
    }
    // Reports that the view can no longer vouch for what it last
    // observed.  A view has no gap to report, so an observation the
    // transport lost is an issue: the snapshot that follows carries the
    // last value the view did confirm, or nothing when it confirmed none.
    void issue(const ::rosa::Issue<::rosa::behavior::ChildSkillObservationError,
                                   ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>& issue,
               uint64_t token) {
        sink_.issue(issue, token);
    }

    void publish(
        ::rosa::StateSnapshot<::rosa::behavior::SkillStatus,
                              ::rosa::Issue<::rosa::behavior::ChildSkillObservationError,
                                            ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>
            snapshot,
        uint64_t token) {
        sink_.publish(::std::move(snapshot), token);
    }

    // Whether `connection` is still the one this handle is fed from.  A
    // frame that arrives for a replaced connection is dropped rather than
    // delivered to the subscribers of its successor.
    bool isCurrent(const SkillExecutionGatewayObserveChildStatusStreamConnection* connection) {
        ::std::lock_guard<::std::mutex> lock(mutex_);
        return connection_.get() == connection;
    }

    // Drops the connection a completed or cancelled stream leaves behind.
    void finish(const SkillExecutionGatewayObserveChildStatusStreamConnection* connection) {
        ::std::shared_ptr<void> retired;
        {
            ::std::lock_guard<::std::mutex> lock(mutex_);
            if (connection_.get() == connection)
                retired = ::std::move(connection_);
        }
        if (isClosing())
            sink_.close();
    }

    // Opens the connection on the first subscriber and cancels it on the
    // last.  The source reports the count outside its own lock, so a
    // connection opened here can publish without deadlocking against it.
    void onSubscribers(size_t count, uint64_t token) {
        if (isClosing()) {
            close();
            return;
        }
        if (count == 0)
            stop(token);
        else
            start(token);
    }

    // Declared here and defined after the connection: starting one requires
    // the complete type, and a connection cannot be complete before the
    // state it names.
    void start(uint64_t token);
    void stop(uint64_t token = 0);

   private:
    ::std::shared_ptr<::rosa::behavior::grpc::SkillExecutionGateway::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    ::std::shared_ptr<ClientResources> calls_;
    ::std::atomic<bool> closed_{false};
    ::rosa::behavior::grpc::SkillExecutionGatewayObserveChildStatusRequest request_;
    ::rosa::detail::RemoteStateSource<
        ::rosa::behavior::SkillStatus,
        ::rosa::Issue<::rosa::behavior::ChildSkillObservationError, ::rosa::behavior::detail::SkillHostSessionError,
                      ::rosa::TransportError>>
        sink_;
    ::std::mutex mutex_;
    ::std::shared_ptr<SkillExecutionGatewayObserveChildStatusStreamConnection> connection_;
};

// One connection of one capability.
//
// It is registered with the runtime for as long as it is in flight, so a
// completion always finds it, and it only writes to the Domain handle
// while it is still the connection that handle is fed from.
class SkillExecutionGatewayObserveChildStatusStreamConnection final
    : public CompletionHandler,
      public ::rosa::detail::RemoteDispatch<
          ::rosa::behavior::grpc::SkillExecutionGatewayObserveChildStatusNotification> {
   public:
    SkillExecutionGatewayObserveChildStatusStreamConnection(
        const ::std::shared_ptr<SkillExecutionGatewayObserveChildStatusStream>& owner,
        const ::std::shared_ptr<::rosa::behavior::grpc::SkillExecutionGateway::Stub>& stub,
        const ::std::shared_ptr<RemoteRuntime>& runtime,
        ::rosa::behavior::grpc::SkillExecutionGatewayObserveChildStatusRequest request, uint64_t token)
        : ::rosa::detail::RemoteDispatch<::rosa::behavior::grpc::SkillExecutionGatewayObserveChildStatusNotification>(
              false),
          owner_(owner),
          stub_(stub),
          runtime_(runtime),
          token_(token),
          request_(::std::move(request)) {
    }

    uint64_t token() const noexcept {
        return token_;
    }
    void start() {
        // Publish the reader before a completion can reach this handler.
        reader_ = stub_->PrepareAsyncObserveChildStatus(&context_, request_, runtime_->client_queue());
        reader_->StartCall(this);
    }

    // Aborts the call.  The read that is outstanding completes with a failure
    // and the operation finishes through the ordinary path, so a cancelled
    // stream still releases everything it holds.
    void cancel() noexcept override {
        context_.TryCancel();
    }

    void complete(bool ok) override {
        switch (phase_) {
        case Phase::kStarting:
            if (!ok) {
                phase_ = Phase::kConcluding;
                reader_->Finish(&status_, this);
                return;
            }
            phase_ = Phase::kReading;
            reader_->Read(&notification_, this);
            return;
        case Phase::kReading:
            if (!ok) {
                phase_ = Phase::kConcluding;
                reader_->Finish(&status_, this);
                return;
            }
            this->offer(::std::move(notification_));
            reader_->Read(&notification_, this);
            return;
        case Phase::kConcluding:
            this->finish();
            return;
        }
    }

   private:
    enum class Phase {
        kStarting,
        kReading,
        kConcluding
    };

    // Decodes one notification on the host callback executor.
    void deliver(::rosa::behavior::grpc::SkillExecutionGatewayObserveChildStatusNotification notification) override {
        // A frame this side cannot represent is a lost frame, not the end of
        // the stream: the frames after it are still readable, so only the loss
        // is reported.
        auto owner = owner_.lock();
        if (!owner || !owner->isCurrent(this) || owner->isClosing())
            return;
        auto decoded = decodeSkillExecutionGatewayObserveChildStatusNotification(notification);
        if (!decoded) {
            owner->transportFailure(TransportFailure(::rosa::TransportError::kInternal, 0, "undecodable frame"),
                                    token_);
            return;
        }
        delivered_ = true;
        owner->publish(::std::move(*decoded), token_);
    }

    // Ends the logical stream.  A failure the transport reported is an issue
    // like any other, so the Domain reads why the stream ended rather than
    // only that it did.
    void schedule() noexcept override {
        auto self =
            ::std::static_pointer_cast<SkillExecutionGatewayObserveChildStatusStreamConnection>(shared_from_this());
        runtime_->post_callbacks(::std::shared_ptr<::rosa::detail::CallbackTask>(self, self.get()));
    }
    void cancelTransport() noexcept override {
        context_.TryCancel();
    }
    void deliverGap() override {
    }
    void completeDispatch() noexcept override {
        runtime_->end_client_stream();
        runtime_->release_handler(this);
        auto owner = owner_.lock();
        if (owner && owner->isCurrent(this)) {
            ::rosa::detail::invokeCallback([&] {
                const auto failure = this->failure();
                if (!owner->isClosing() && failure != Failure::kNone) {
                    const bool exhausted = failure == Failure::kResourceExhausted;
                    owner->transportFailure(
                        TransportFailure(
                            exhausted ? ::rosa::TransportError::kResourceExhausted : ::rosa::TransportError::kInternal,
                            exhausted ? 8 : 13,
                            exhausted ? "remote delivery capacity exceeded" : "remote delivery failed"),
                        token_);
                } else if (!owner->isClosing() && !status_.ok()) {
                    owner->transportFailure(map_transport_status(status_.error_code(), status_.error_message()),
                                            token_);
                }
            });
            owner->close(token_);
            owner->finish(this);
        }
    }

    ::std::weak_ptr<SkillExecutionGatewayObserveChildStatusStream> owner_;
    ::std::shared_ptr<::rosa::behavior::grpc::SkillExecutionGateway::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    Phase phase_ = Phase::kStarting;
    bool delivered_ = false;
    const uint64_t token_;
    ::grpc::ClientContext context_;
    ::rosa::behavior::grpc::SkillExecutionGatewayObserveChildStatusRequest request_;
    ::rosa::behavior::grpc::SkillExecutionGatewayObserveChildStatusNotification notification_;
    ::grpc::Status status_;
    ::std::unique_ptr<
        ::grpc::ClientAsyncReader<::rosa::behavior::grpc::SkillExecutionGatewayObserveChildStatusNotification>>
        reader_;
};

inline void SkillExecutionGatewayObserveChildStatusStream::start(uint64_t token) {
    if (isClosing()) {
        close();
        return;
    }
    ::std::shared_ptr<SkillExecutionGatewayObserveChildStatusStreamConnection> connection, retired;
    {
        ::std::lock_guard<::std::mutex> lock(mutex_);
        if (sink_.session() != token)
            return;
        if (connection_ && connection_->token() == token)
            return;
        retired = ::std::move(connection_);
        connection = ::std::make_shared<SkillExecutionGatewayObserveChildStatusStreamConnection>(
            shared_from_this(), stub_, runtime_, request_, token);
        connection_ = connection;
    }
    if (retired)
        retired->cancel();
    if (isClosing()) {
        sink_.close();
        finish(connection.get());
        return;
    }
    if (!runtime_->begin_client_stream()) {
        transportFailure(TransportFailure(runtime_->stopping() ? ::rosa::TransportError::kCancelled
                                                               : ::rosa::TransportError::kResourceExhausted,
                                          runtime_->stopping() ? 1 : 8, "client stream admission rejected"),
                         token);
        close(token);
        finish(connection.get());
        return;
    }
    runtime_->retain_handler(connection);
    connection->start();
}

inline void SkillExecutionGatewayObserveChildStatusStream::stop(uint64_t token) {
    ::std::shared_ptr<SkillExecutionGatewayObserveChildStatusStreamConnection> retired;
    {
        ::std::lock_guard<::std::mutex> lock(mutex_);
        if (!connection_ || (token && connection_->token() != token))
            return;
        retired = ::std::move(connection_);
    }
    retired->cancel();
}

inline void SkillExecutionGatewayObserveChildStatusStream::close() noexcept {
    closed_.store(true);
    ::std::shared_ptr<SkillExecutionGatewayObserveChildStatusStreamConnection> active;
    {
        ::std::lock_guard<::std::mutex> lock(mutex_);
        active = connection_;
    }
    // Existing observations complete on the callback executor after cancellation.
    if (active)
        active->cancel();
    else
        sink_.close();
}

} // namespace

// Everything one proxy owns: the connection it was given, the stub built
// from it, the runtime its completions arrive on, and one shared state per
// capability.  Capability members are prefixed so that a capability cannot
// be named into a collision with the three fixed ones.
struct SkillExecutionGatewayGrpcProxy::Impl final {
    Impl(::std::shared_ptr<::grpc::Channel> channel, ::std::shared_ptr<RemoteRuntime> runtime,
         ::std::shared_ptr<ClientResources> calls)
        : channel_(::std::move(channel)),
          stub_(::rosa::behavior::grpc::SkillExecutionGateway::NewStub(channel_)),
          runtime_(::std::move(runtime)),
          calls_(::std::move(calls)) {
    }

    ::std::shared_ptr<::grpc::Channel> channel_;
    ::std::shared_ptr<::rosa::behavior::grpc::SkillExecutionGateway::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    ::std::shared_ptr<ClientResources> calls_;
};

SkillExecutionGatewayGrpcProxy::SkillExecutionGatewayGrpcProxy(::std::shared_ptr<::grpc::Channel> channel,
                                                               ::std::shared_ptr<RemoteRuntime> runtime)
    : SkillExecutionGatewayGrpcProxy(channel, runtime,
                                     ::std::make_shared<ClientResources>(runtime->max_client_unary())) {
}

SkillExecutionGatewayGrpcProxy::SkillExecutionGatewayGrpcProxy(::std::shared_ptr<::grpc::Channel> channel,
                                                               ::std::shared_ptr<RemoteRuntime> runtime,
                                                               ::std::shared_ptr<ClientResources> calls)
    : impl_(::std::make_unique<Impl>(::std::move(channel), ::std::move(runtime), ::std::move(calls))) {
    if (impl_->runtime_->client_queue() == nullptr) {
        throw ::std::invalid_argument("a proxy needs a runtime with a client completion queue");
    }
}

// The capabilities are owned by the shared states this drops, and each of
// those cancels its own connection on the way out.
SkillExecutionGatewayGrpcProxy::~SkillExecutionGatewayGrpcProxy() {
    impl_->calls_->close_unary();
}

::async::task<::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                   ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>>
SkillExecutionGatewayGrpcProxy::reportProgress(::rosa::behavior::SkillHostSessionId sessionId,
                                               ::rosa::behavior::SkillExecutionId executionId,
                                               ::rosa::behavior::JsonDocument progress) {
    SkillExecutionGatewayReportProgressRequestArguments arguments;
    arguments.sessionId = sessionId;
    arguments.executionId = executionId;
    arguments.progress = progress;
    auto call = ::std::make_shared<SkillExecutionGatewayReportProgressCall>(
        impl_->stub_, impl_->runtime_, encodeSkillExecutionGatewayReportProgressRequest(arguments), impl_->calls_);
    impl_->runtime_->retain_handler(call);
    return call->start();
}

::async::task<::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                   ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>>
SkillExecutionGatewayGrpcProxy::reportCheckpoint(::rosa::behavior::SkillHostSessionId sessionId,
                                                 ::rosa::behavior::SkillExecutionId executionId,
                                                 ::rosa::behavior::JsonDocument checkpoint) {
    SkillExecutionGatewayReportCheckpointRequestArguments arguments;
    arguments.sessionId = sessionId;
    arguments.executionId = executionId;
    arguments.checkpoint = checkpoint;
    auto call = ::std::make_shared<SkillExecutionGatewayReportCheckpointCall>(
        impl_->stub_, impl_->runtime_, encodeSkillExecutionGatewayReportCheckpointRequest(arguments), impl_->calls_);
    impl_->runtime_->retain_handler(call);
    return call->start();
}

::async::task<::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                   ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>>
SkillExecutionGatewayGrpcProxy::reportPaused(::rosa::behavior::SkillHostSessionId sessionId,
                                             ::rosa::behavior::SkillExecutionId executionId) {
    SkillExecutionGatewayReportPausedRequestArguments arguments;
    arguments.sessionId = sessionId;
    arguments.executionId = executionId;
    auto call = ::std::make_shared<SkillExecutionGatewayReportPausedCall>(
        impl_->stub_, impl_->runtime_, encodeSkillExecutionGatewayReportPausedRequest(arguments), impl_->calls_);
    impl_->runtime_->retain_handler(call);
    return call->start();
}

::async::task<::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                   ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>>
SkillExecutionGatewayGrpcProxy::reportResumeIntervention(::rosa::behavior::SkillHostSessionId sessionId,
                                                         ::rosa::behavior::SkillExecutionId executionId) {
    SkillExecutionGatewayReportResumeInterventionRequestArguments arguments;
    arguments.sessionId = sessionId;
    arguments.executionId = executionId;
    auto call = ::std::make_shared<SkillExecutionGatewayReportResumeInterventionCall>(
        impl_->stub_, impl_->runtime_, encodeSkillExecutionGatewayReportResumeInterventionRequest(arguments),
        impl_->calls_);
    impl_->runtime_->retain_handler(call);
    return call->start();
}

::async::task<::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                   ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>>
SkillExecutionGatewayGrpcProxy::clearResumeIntervention(::rosa::behavior::SkillHostSessionId sessionId,
                                                        ::rosa::behavior::SkillExecutionId executionId) {
    SkillExecutionGatewayClearResumeInterventionRequestArguments arguments;
    arguments.sessionId = sessionId;
    arguments.executionId = executionId;
    auto call = ::std::make_shared<SkillExecutionGatewayClearResumeInterventionCall>(
        impl_->stub_, impl_->runtime_, encodeSkillExecutionGatewayClearResumeInterventionRequest(arguments),
        impl_->calls_);
    impl_->runtime_->retain_handler(call);
    return call->start();
}

::async::task<::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                   ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>>
SkillExecutionGatewayGrpcProxy::reportSucceeded(::rosa::behavior::SkillHostSessionId sessionId,
                                                ::rosa::behavior::SkillExecutionId executionId,
                                                ::tl::optional<::rosa::behavior::JsonDocument> result) {
    SkillExecutionGatewayReportSucceededRequestArguments arguments;
    arguments.sessionId = sessionId;
    arguments.executionId = executionId;
    arguments.result = result;
    auto call = ::std::make_shared<SkillExecutionGatewayReportSucceededCall>(
        impl_->stub_, impl_->runtime_, encodeSkillExecutionGatewayReportSucceededRequest(arguments), impl_->calls_);
    impl_->runtime_->retain_handler(call);
    return call->start();
}

::async::task<::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                   ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>>
SkillExecutionGatewayGrpcProxy::reportFailed(::rosa::behavior::SkillHostSessionId sessionId,
                                             ::rosa::behavior::SkillExecutionId executionId,
                                             ::rosa::behavior::JsonDocument failure) {
    SkillExecutionGatewayReportFailedRequestArguments arguments;
    arguments.sessionId = sessionId;
    arguments.executionId = executionId;
    arguments.failure = failure;
    auto call = ::std::make_shared<SkillExecutionGatewayReportFailedCall>(
        impl_->stub_, impl_->runtime_, encodeSkillExecutionGatewayReportFailedRequest(arguments), impl_->calls_);
    impl_->runtime_->retain_handler(call);
    return call->start();
}

::async::task<::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                   ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>>
SkillExecutionGatewayGrpcProxy::reportStopped(::rosa::behavior::SkillHostSessionId sessionId,
                                              ::rosa::behavior::SkillExecutionId executionId) {
    SkillExecutionGatewayReportStoppedRequestArguments arguments;
    arguments.sessionId = sessionId;
    arguments.executionId = executionId;
    auto call = ::std::make_shared<SkillExecutionGatewayReportStoppedCall>(
        impl_->stub_, impl_->runtime_, encodeSkillExecutionGatewayReportStoppedRequest(arguments), impl_->calls_);
    impl_->runtime_->retain_handler(call);
    return call->start();
}

::async::task<::tl::expected<::rosa::behavior::SkillExecution,
                             ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                             ::rosa::behavior::StartChildSkillError, ::rosa::TransportError>>>
SkillExecutionGatewayGrpcProxy::startChild(::rosa::behavior::SkillHostSessionId sessionId,
                                           ::rosa::behavior::SkillExecutionId parentExecutionId,
                                           ::rosa::behavior::SkillRef skillRef,
                                           ::tl::optional<::rosa::behavior::JsonDocument> instruction) {
    SkillExecutionGatewayStartChildRequestArguments arguments;
    arguments.sessionId = sessionId;
    arguments.parentExecutionId = parentExecutionId;
    arguments.skillRef = skillRef;
    arguments.instruction = instruction;
    auto call = ::std::make_shared<SkillExecutionGatewayStartChildCall>(
        impl_->stub_, impl_->runtime_, encodeSkillExecutionGatewayStartChildRequest(arguments), impl_->calls_);
    impl_->runtime_->retain_handler(call);
    return call->start();
}

::async::task<
    ::tl::expected<void, ::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError,
                                         ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>>
SkillExecutionGatewayGrpcProxy::pauseChild(::rosa::behavior::SkillHostSessionId sessionId,
                                           ::rosa::behavior::SkillExecutionId parentExecutionId,
                                           ::rosa::behavior::SkillExecutionId childExecutionId) {
    SkillExecutionGatewayPauseChildRequestArguments arguments;
    arguments.sessionId = sessionId;
    arguments.parentExecutionId = parentExecutionId;
    arguments.childExecutionId = childExecutionId;
    auto call = ::std::make_shared<SkillExecutionGatewayPauseChildCall>(
        impl_->stub_, impl_->runtime_, encodeSkillExecutionGatewayPauseChildRequest(arguments), impl_->calls_);
    impl_->runtime_->retain_handler(call);
    return call->start();
}

::async::task<
    ::tl::expected<void, ::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError,
                                         ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>>
SkillExecutionGatewayGrpcProxy::resumeChild(::rosa::behavior::SkillHostSessionId sessionId,
                                            ::rosa::behavior::SkillExecutionId parentExecutionId,
                                            ::rosa::behavior::SkillExecutionId childExecutionId) {
    SkillExecutionGatewayResumeChildRequestArguments arguments;
    arguments.sessionId = sessionId;
    arguments.parentExecutionId = parentExecutionId;
    arguments.childExecutionId = childExecutionId;
    auto call = ::std::make_shared<SkillExecutionGatewayResumeChildCall>(
        impl_->stub_, impl_->runtime_, encodeSkillExecutionGatewayResumeChildRequest(arguments), impl_->calls_);
    impl_->runtime_->retain_handler(call);
    return call->start();
}

::async::task<
    ::tl::expected<void, ::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError,
                                         ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>>
SkillExecutionGatewayGrpcProxy::stopChild(::rosa::behavior::SkillHostSessionId sessionId,
                                          ::rosa::behavior::SkillExecutionId parentExecutionId,
                                          ::rosa::behavior::SkillExecutionId childExecutionId) {
    SkillExecutionGatewayStopChildRequestArguments arguments;
    arguments.sessionId = sessionId;
    arguments.parentExecutionId = parentExecutionId;
    arguments.childExecutionId = childExecutionId;
    auto call = ::std::make_shared<SkillExecutionGatewayStopChildCall>(
        impl_->stub_, impl_->runtime_, encodeSkillExecutionGatewayStopChildRequest(arguments), impl_->calls_);
    impl_->runtime_->retain_handler(call);
    return call->start();
}

::rosa::StateView<::rosa::behavior::SkillStatus,
                  ::rosa::Issue<::rosa::behavior::ChildSkillObservationError,
                                ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>
SkillExecutionGatewayGrpcProxy::observeChildStatus(::rosa::behavior::SkillHostSessionId sessionId,
                                                   ::rosa::behavior::SkillExecutionId parentExecutionId,
                                                   ::rosa::behavior::SkillExecutionId childExecutionId) const {
    auto state = ::std::make_shared<SkillExecutionGatewayObserveChildStatusStream>(
        impl_->stub_, impl_->runtime_, impl_->calls_, sessionId, parentExecutionId, childExecutionId);
    state->attach();
    return state->handle();
}
} // namespace rosa::behavior::detail
