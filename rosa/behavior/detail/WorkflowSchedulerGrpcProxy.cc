// ts2x-generated: DO NOT EDIT.
#include "rosa/behavior/detail/WorkflowSchedulerGrpcProxy.h"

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
class WorkflowSchedulerStartWorkflowCall final : public CompletionHandler {
   public:
    WorkflowSchedulerStartWorkflowCall(const ::std::shared_ptr<::rosa::behavior::grpc::WorkflowScheduler::Stub>& stub,
                                       const ::std::shared_ptr<RemoteRuntime>& runtime,
                                       ::rosa::behavior::grpc::WorkflowSchedulerStartWorkflowRequest request,
                                       ::std::shared_ptr<ClientResources> calls)
        : stub_(stub), runtime_(runtime), calls_(::std::move(calls)), request_(::std::move(request)) {
    }

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::behavior::StartWorkflowError, ::rosa::TransportError>>>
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
                ::tl::expected<void, ::rosa::Failure<::rosa::behavior::StartWorkflowError, ::rosa::TransportError>>(
                    ::tl::unexpected(
                        as_failure<::rosa::Failure<::rosa::behavior::StartWorkflowError, ::rosa::TransportError>>(
                            TransportFailure(exhausted ? ::rosa::TransportError::kResourceExhausted
                                                       : ::rosa::TransportError::kCancelled,
                                             exhausted ? 8 : 1,
                                             exhausted ? "client unary capacity exceeded" : "client closed")))));
            return task;
        }
        runtime_->configure_unary(context_);
        reader_ = stub_->AsyncStartWorkflow(&context_, request_, runtime_->client_queue());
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
                auto decoded = decodeWorkflowSchedulerStartWorkflowResponse(response_);
                if (decoded) {
                    event_.set(::std::move(*decoded));
                } else {
                    event_.set(::tl::expected<
                               void, ::rosa::Failure<::rosa::behavior::StartWorkflowError, ::rosa::TransportError>>(
                        ::tl::unexpected(
                            as_failure<::rosa::Failure<::rosa::behavior::StartWorkflowError, ::rosa::TransportError>>(
                                decoded.error()))));
                }
            } else {
                event_.set(
                    ::tl::expected<void, ::rosa::Failure<::rosa::behavior::StartWorkflowError, ::rosa::TransportError>>(
                        ::tl::unexpected(
                            as_failure<::rosa::Failure<::rosa::behavior::StartWorkflowError, ::rosa::TransportError>>(
                                map_transport_status(status_.error_code(), status_.error_message())))));
            }
        } catch (...) {
            event_.set_exception(::std::current_exception());
        }
    }

   private:
    ::std::shared_ptr<::rosa::behavior::grpc::WorkflowScheduler::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    // The event that completes the task `start` handed out.
    ::async::event_task<
        ::tl::expected<void, ::rosa::Failure<::rosa::behavior::StartWorkflowError, ::rosa::TransportError>>>
        event_;
    ::std::shared_ptr<ClientResources> calls_;
    ::grpc::ClientContext context_;
    ::rosa::behavior::grpc::WorkflowSchedulerStartWorkflowRequest request_;
    ::rosa::behavior::grpc::WorkflowSchedulerStartWorkflowResponse response_;
    ::grpc::Status status_;
    ::std::unique_ptr<::grpc::ClientAsyncResponseReader<::rosa::behavior::grpc::WorkflowSchedulerStartWorkflowResponse>>
        reader_;
};

// One unary call.
//
// The Domain value is fulfilled from the call's own completion event, so
// the event is owned here rather than by the caller's stack.
class WorkflowSchedulerPauseWorkflowCall final : public CompletionHandler {
   public:
    WorkflowSchedulerPauseWorkflowCall(const ::std::shared_ptr<::rosa::behavior::grpc::WorkflowScheduler::Stub>& stub,
                                       const ::std::shared_ptr<RemoteRuntime>& runtime,
                                       ::rosa::behavior::grpc::WorkflowSchedulerPauseWorkflowRequest request,
                                       ::std::shared_ptr<ClientResources> calls)
        : stub_(stub), runtime_(runtime), calls_(::std::move(calls)), request_(::std::move(request)) {
    }

    ::async::task<
        ::tl::expected<void, ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>>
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
                       void, ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>(
                ::tl::unexpected(
                    as_failure<::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>(
                        TransportFailure(
                            exhausted ? ::rosa::TransportError::kResourceExhausted : ::rosa::TransportError::kCancelled,
                            exhausted ? 8 : 1, exhausted ? "client unary capacity exceeded" : "client closed")))));
            return task;
        }
        runtime_->configure_unary(context_);
        reader_ = stub_->AsyncPauseWorkflow(&context_, request_, runtime_->client_queue());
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
                auto decoded = decodeWorkflowSchedulerPauseWorkflowResponse(response_);
                if (decoded) {
                    event_.set(::std::move(*decoded));
                } else {
                    event_.set(
                        ::tl::expected<
                            void, ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>(
                            ::tl::unexpected(as_failure<::rosa::Failure<::rosa::behavior::WorkflowSchedulingError,
                                                                        ::rosa::TransportError>>(decoded.error()))));
                }
            } else {
                event_.set(::tl::expected<
                           void, ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>(
                    ::tl::unexpected(
                        as_failure<::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>(
                            map_transport_status(status_.error_code(), status_.error_message())))));
            }
        } catch (...) {
            event_.set_exception(::std::current_exception());
        }
    }

   private:
    ::std::shared_ptr<::rosa::behavior::grpc::WorkflowScheduler::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    // The event that completes the task `start` handed out.
    ::async::event_task<
        ::tl::expected<void, ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>>
        event_;
    ::std::shared_ptr<ClientResources> calls_;
    ::grpc::ClientContext context_;
    ::rosa::behavior::grpc::WorkflowSchedulerPauseWorkflowRequest request_;
    ::rosa::behavior::grpc::WorkflowSchedulerPauseWorkflowResponse response_;
    ::grpc::Status status_;
    ::std::unique_ptr<::grpc::ClientAsyncResponseReader<::rosa::behavior::grpc::WorkflowSchedulerPauseWorkflowResponse>>
        reader_;
};

// One unary call.
//
// The Domain value is fulfilled from the call's own completion event, so
// the event is owned here rather than by the caller's stack.
class WorkflowSchedulerRestoreWorkflowCall final : public CompletionHandler {
   public:
    WorkflowSchedulerRestoreWorkflowCall(const ::std::shared_ptr<::rosa::behavior::grpc::WorkflowScheduler::Stub>& stub,
                                         const ::std::shared_ptr<RemoteRuntime>& runtime,
                                         ::rosa::behavior::grpc::WorkflowSchedulerRestoreWorkflowRequest request,
                                         ::std::shared_ptr<ClientResources> calls)
        : stub_(stub), runtime_(runtime), calls_(::std::move(calls)), request_(::std::move(request)) {
    }

    ::async::task<
        ::tl::expected<void, ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>>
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
                       void, ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>(
                ::tl::unexpected(
                    as_failure<::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>(
                        TransportFailure(
                            exhausted ? ::rosa::TransportError::kResourceExhausted : ::rosa::TransportError::kCancelled,
                            exhausted ? 8 : 1, exhausted ? "client unary capacity exceeded" : "client closed")))));
            return task;
        }
        runtime_->configure_unary(context_);
        reader_ = stub_->AsyncRestoreWorkflow(&context_, request_, runtime_->client_queue());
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
                auto decoded = decodeWorkflowSchedulerRestoreWorkflowResponse(response_);
                if (decoded) {
                    event_.set(::std::move(*decoded));
                } else {
                    event_.set(
                        ::tl::expected<
                            void, ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>(
                            ::tl::unexpected(as_failure<::rosa::Failure<::rosa::behavior::WorkflowSchedulingError,
                                                                        ::rosa::TransportError>>(decoded.error()))));
                }
            } else {
                event_.set(::tl::expected<
                           void, ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>(
                    ::tl::unexpected(
                        as_failure<::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>(
                            map_transport_status(status_.error_code(), status_.error_message())))));
            }
        } catch (...) {
            event_.set_exception(::std::current_exception());
        }
    }

   private:
    ::std::shared_ptr<::rosa::behavior::grpc::WorkflowScheduler::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    // The event that completes the task `start` handed out.
    ::async::event_task<
        ::tl::expected<void, ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>>
        event_;
    ::std::shared_ptr<ClientResources> calls_;
    ::grpc::ClientContext context_;
    ::rosa::behavior::grpc::WorkflowSchedulerRestoreWorkflowRequest request_;
    ::rosa::behavior::grpc::WorkflowSchedulerRestoreWorkflowResponse response_;
    ::grpc::Status status_;
    ::std::unique_ptr<
        ::grpc::ClientAsyncResponseReader<::rosa::behavior::grpc::WorkflowSchedulerRestoreWorkflowResponse>>
        reader_;
};

// One unary call.
//
// The Domain value is fulfilled from the call's own completion event, so
// the event is owned here rather than by the caller's stack.
class WorkflowSchedulerResumeWorkflowCall final : public CompletionHandler {
   public:
    WorkflowSchedulerResumeWorkflowCall(const ::std::shared_ptr<::rosa::behavior::grpc::WorkflowScheduler::Stub>& stub,
                                        const ::std::shared_ptr<RemoteRuntime>& runtime,
                                        ::rosa::behavior::grpc::WorkflowSchedulerResumeWorkflowRequest request,
                                        ::std::shared_ptr<ClientResources> calls)
        : stub_(stub), runtime_(runtime), calls_(::std::move(calls)), request_(::std::move(request)) {
    }

    ::async::task<
        ::tl::expected<void, ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>>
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
                       void, ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>(
                ::tl::unexpected(
                    as_failure<::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>(
                        TransportFailure(
                            exhausted ? ::rosa::TransportError::kResourceExhausted : ::rosa::TransportError::kCancelled,
                            exhausted ? 8 : 1, exhausted ? "client unary capacity exceeded" : "client closed")))));
            return task;
        }
        runtime_->configure_unary(context_);
        reader_ = stub_->AsyncResumeWorkflow(&context_, request_, runtime_->client_queue());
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
                auto decoded = decodeWorkflowSchedulerResumeWorkflowResponse(response_);
                if (decoded) {
                    event_.set(::std::move(*decoded));
                } else {
                    event_.set(
                        ::tl::expected<
                            void, ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>(
                            ::tl::unexpected(as_failure<::rosa::Failure<::rosa::behavior::WorkflowSchedulingError,
                                                                        ::rosa::TransportError>>(decoded.error()))));
                }
            } else {
                event_.set(::tl::expected<
                           void, ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>(
                    ::tl::unexpected(
                        as_failure<::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>(
                            map_transport_status(status_.error_code(), status_.error_message())))));
            }
        } catch (...) {
            event_.set_exception(::std::current_exception());
        }
    }

   private:
    ::std::shared_ptr<::rosa::behavior::grpc::WorkflowScheduler::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    // The event that completes the task `start` handed out.
    ::async::event_task<
        ::tl::expected<void, ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>>
        event_;
    ::std::shared_ptr<ClientResources> calls_;
    ::grpc::ClientContext context_;
    ::rosa::behavior::grpc::WorkflowSchedulerResumeWorkflowRequest request_;
    ::rosa::behavior::grpc::WorkflowSchedulerResumeWorkflowResponse response_;
    ::grpc::Status status_;
    ::std::unique_ptr<
        ::grpc::ClientAsyncResponseReader<::rosa::behavior::grpc::WorkflowSchedulerResumeWorkflowResponse>>
        reader_;
};

// One unary call.
//
// The Domain value is fulfilled from the call's own completion event, so
// the event is owned here rather than by the caller's stack.
class WorkflowSchedulerClearWorkflowResumeInterventionCall final : public CompletionHandler {
   public:
    WorkflowSchedulerClearWorkflowResumeInterventionCall(
        const ::std::shared_ptr<::rosa::behavior::grpc::WorkflowScheduler::Stub>& stub,
        const ::std::shared_ptr<RemoteRuntime>& runtime,
        ::rosa::behavior::grpc::WorkflowSchedulerClearWorkflowResumeInterventionRequest request,
        ::std::shared_ptr<ClientResources> calls)
        : stub_(stub), runtime_(runtime), calls_(::std::move(calls)), request_(::std::move(request)) {
    }

    ::async::task<
        ::tl::expected<void, ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>>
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
                       void, ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>(
                ::tl::unexpected(
                    as_failure<::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>(
                        TransportFailure(
                            exhausted ? ::rosa::TransportError::kResourceExhausted : ::rosa::TransportError::kCancelled,
                            exhausted ? 8 : 1, exhausted ? "client unary capacity exceeded" : "client closed")))));
            return task;
        }
        runtime_->configure_unary(context_);
        reader_ = stub_->AsyncClearWorkflowResumeIntervention(&context_, request_, runtime_->client_queue());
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
                auto decoded = decodeWorkflowSchedulerClearWorkflowResumeInterventionResponse(response_);
                if (decoded) {
                    event_.set(::std::move(*decoded));
                } else {
                    event_.set(
                        ::tl::expected<
                            void, ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>(
                            ::tl::unexpected(as_failure<::rosa::Failure<::rosa::behavior::WorkflowSchedulingError,
                                                                        ::rosa::TransportError>>(decoded.error()))));
                }
            } else {
                event_.set(::tl::expected<
                           void, ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>(
                    ::tl::unexpected(
                        as_failure<::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>(
                            map_transport_status(status_.error_code(), status_.error_message())))));
            }
        } catch (...) {
            event_.set_exception(::std::current_exception());
        }
    }

   private:
    ::std::shared_ptr<::rosa::behavior::grpc::WorkflowScheduler::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    // The event that completes the task `start` handed out.
    ::async::event_task<
        ::tl::expected<void, ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>>
        event_;
    ::std::shared_ptr<ClientResources> calls_;
    ::grpc::ClientContext context_;
    ::rosa::behavior::grpc::WorkflowSchedulerClearWorkflowResumeInterventionRequest request_;
    ::rosa::behavior::grpc::WorkflowSchedulerClearWorkflowResumeInterventionResponse response_;
    ::grpc::Status status_;
    ::std::unique_ptr<::grpc::ClientAsyncResponseReader<
        ::rosa::behavior::grpc::WorkflowSchedulerClearWorkflowResumeInterventionResponse>>
        reader_;
};

// One unary call.
//
// The Domain value is fulfilled from the call's own completion event, so
// the event is owned here rather than by the caller's stack.
class WorkflowSchedulerStopWorkflowCall final : public CompletionHandler {
   public:
    WorkflowSchedulerStopWorkflowCall(const ::std::shared_ptr<::rosa::behavior::grpc::WorkflowScheduler::Stub>& stub,
                                      const ::std::shared_ptr<RemoteRuntime>& runtime,
                                      ::rosa::behavior::grpc::WorkflowSchedulerStopWorkflowRequest request,
                                      ::std::shared_ptr<ClientResources> calls)
        : stub_(stub), runtime_(runtime), calls_(::std::move(calls)), request_(::std::move(request)) {
    }

    ::async::task<
        ::tl::expected<void, ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>>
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
                       void, ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>(
                ::tl::unexpected(
                    as_failure<::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>(
                        TransportFailure(
                            exhausted ? ::rosa::TransportError::kResourceExhausted : ::rosa::TransportError::kCancelled,
                            exhausted ? 8 : 1, exhausted ? "client unary capacity exceeded" : "client closed")))));
            return task;
        }
        runtime_->configure_unary(context_);
        reader_ = stub_->AsyncStopWorkflow(&context_, request_, runtime_->client_queue());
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
                auto decoded = decodeWorkflowSchedulerStopWorkflowResponse(response_);
                if (decoded) {
                    event_.set(::std::move(*decoded));
                } else {
                    event_.set(
                        ::tl::expected<
                            void, ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>(
                            ::tl::unexpected(as_failure<::rosa::Failure<::rosa::behavior::WorkflowSchedulingError,
                                                                        ::rosa::TransportError>>(decoded.error()))));
                }
            } else {
                event_.set(::tl::expected<
                           void, ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>(
                    ::tl::unexpected(
                        as_failure<::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>(
                            map_transport_status(status_.error_code(), status_.error_message())))));
            }
        } catch (...) {
            event_.set_exception(::std::current_exception());
        }
    }

   private:
    ::std::shared_ptr<::rosa::behavior::grpc::WorkflowScheduler::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    // The event that completes the task `start` handed out.
    ::async::event_task<
        ::tl::expected<void, ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>>
        event_;
    ::std::shared_ptr<ClientResources> calls_;
    ::grpc::ClientContext context_;
    ::rosa::behavior::grpc::WorkflowSchedulerStopWorkflowRequest request_;
    ::rosa::behavior::grpc::WorkflowSchedulerStopWorkflowResponse response_;
    ::grpc::Status status_;
    ::std::unique_ptr<::grpc::ClientAsyncResponseReader<::rosa::behavior::grpc::WorkflowSchedulerStopWorkflowResponse>>
        reader_;
};

class WorkflowSchedulerInFlightWorkflowStatusStreamConnection;
class WorkflowSchedulerObserveWorkflowStatusStreamConnection;

// One capability of one proxy.
//
// The Domain handle is created once and outlives every connection made
// through it, so a subscriber that arrives after the previous stream
// ended is served by a new one.  The connection itself is opened by the
// first subscriber and cancelled by the last, which is what makes an
// unwatched capability cost nothing.
class WorkflowSchedulerInFlightWorkflowStatusStream final
    : public ::std::enable_shared_from_this<WorkflowSchedulerInFlightWorkflowStatusStream>,
      public ClientResource {
   public:
    using decltype_issue = ::rosa::Issue<::rosa::TransportError>;
    WorkflowSchedulerInFlightWorkflowStatusStream(
        const ::std::shared_ptr<::rosa::behavior::grpc::WorkflowScheduler::Stub>& stub,
        const ::std::shared_ptr<RemoteRuntime>& runtime, const ::std::shared_ptr<ClientResources>& calls)
        : stub_(stub),
          runtime_(runtime),
          calls_(calls),
          request_(encodeWorkflowSchedulerInFlightWorkflowStatusRequest(
              WorkflowSchedulerInFlightWorkflowStatusRequestArguments())) {
    }

    // A handle that goes away takes its stream with it: a connection left
    // open would outlive the Domain handle it was feeding, and the
    // operation that reads it would still be holding a subscriber that is
    // gone.
    ~WorkflowSchedulerInFlightWorkflowStatusStream() {
        stop();
    }

    // Installs the observer that opens and closes the connection.  It is a
    // separate step because it needs a shared pointer to this state, which
    // a constructor does not have.
    void attach() {
        sink_.onSessionSubscribers([weak = ::std::weak_ptr<WorkflowSchedulerInFlightWorkflowStatusStream>(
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
    ::rosa::StateView<::tl::optional<::rosa::behavior::WorkflowStatus>, ::rosa::Issue<::rosa::TransportError>>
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
            sink_.issue(as_failure<::rosa::Issue<::rosa::TransportError>>(failure), token);
    }
    // Reports that the view can no longer vouch for what it last
    // observed.  A view has no gap to report, so an observation the
    // transport lost is an issue: the snapshot that follows carries the
    // last value the view did confirm, or nothing when it confirmed none.
    void issue(const ::rosa::Issue<::rosa::TransportError>& issue, uint64_t token) {
        sink_.issue(issue, token);
    }

    void publish(
        ::rosa::StateSnapshot<::tl::optional<::rosa::behavior::WorkflowStatus>, ::rosa::Issue<::rosa::TransportError>>
            snapshot,
        uint64_t token) {
        sink_.publish(::std::move(snapshot), token);
    }

    // Whether `connection` is still the one this handle is fed from.  A
    // frame that arrives for a replaced connection is dropped rather than
    // delivered to the subscribers of its successor.
    bool isCurrent(const WorkflowSchedulerInFlightWorkflowStatusStreamConnection* connection) {
        ::std::lock_guard<::std::mutex> lock(mutex_);
        return connection_.get() == connection;
    }

    // Drops the connection a completed or cancelled stream leaves behind.
    void finish(const WorkflowSchedulerInFlightWorkflowStatusStreamConnection* connection) {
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
    ::std::shared_ptr<::rosa::behavior::grpc::WorkflowScheduler::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    ::std::shared_ptr<ClientResources> calls_;
    ::std::atomic<bool> closed_{false};
    ::rosa::behavior::grpc::WorkflowSchedulerInFlightWorkflowStatusRequest request_;
    ::rosa::detail::RemoteStateSource<::tl::optional<::rosa::behavior::WorkflowStatus>,
                                      ::rosa::Issue<::rosa::TransportError>>
        sink_;
    ::std::mutex mutex_;
    ::std::shared_ptr<WorkflowSchedulerInFlightWorkflowStatusStreamConnection> connection_;
};

// One connection of one capability.
//
// It is registered with the runtime for as long as it is in flight, so a
// completion always finds it, and it only writes to the Domain handle
// while it is still the connection that handle is fed from.
class WorkflowSchedulerInFlightWorkflowStatusStreamConnection final
    : public CompletionHandler,
      public ::rosa::detail::RemoteDispatch<
          ::rosa::behavior::grpc::WorkflowSchedulerInFlightWorkflowStatusNotification> {
   public:
    WorkflowSchedulerInFlightWorkflowStatusStreamConnection(
        const ::std::shared_ptr<WorkflowSchedulerInFlightWorkflowStatusStream>& owner,
        const ::std::shared_ptr<::rosa::behavior::grpc::WorkflowScheduler::Stub>& stub,
        const ::std::shared_ptr<RemoteRuntime>& runtime,
        ::rosa::behavior::grpc::WorkflowSchedulerInFlightWorkflowStatusRequest request, uint64_t token)
        : ::rosa::detail::RemoteDispatch<::rosa::behavior::grpc::WorkflowSchedulerInFlightWorkflowStatusNotification>(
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
        reader_ = stub_->PrepareAsyncInFlightWorkflowStatus(&context_, request_, runtime_->client_queue());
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
    void deliver(::rosa::behavior::grpc::WorkflowSchedulerInFlightWorkflowStatusNotification notification) override {
        // A frame this side cannot represent is a lost frame, not the end of
        // the stream: the frames after it are still readable, so only the loss
        // is reported.
        auto owner = owner_.lock();
        if (!owner || !owner->isCurrent(this) || owner->isClosing())
            return;
        auto decoded = decodeWorkflowSchedulerInFlightWorkflowStatusNotification(notification);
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
            ::std::static_pointer_cast<WorkflowSchedulerInFlightWorkflowStatusStreamConnection>(shared_from_this());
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

    ::std::weak_ptr<WorkflowSchedulerInFlightWorkflowStatusStream> owner_;
    ::std::shared_ptr<::rosa::behavior::grpc::WorkflowScheduler::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    Phase phase_ = Phase::kStarting;
    bool delivered_ = false;
    const uint64_t token_;
    ::grpc::ClientContext context_;
    ::rosa::behavior::grpc::WorkflowSchedulerInFlightWorkflowStatusRequest request_;
    ::rosa::behavior::grpc::WorkflowSchedulerInFlightWorkflowStatusNotification notification_;
    ::grpc::Status status_;
    ::std::unique_ptr<
        ::grpc::ClientAsyncReader<::rosa::behavior::grpc::WorkflowSchedulerInFlightWorkflowStatusNotification>>
        reader_;
};

inline void WorkflowSchedulerInFlightWorkflowStatusStream::start(uint64_t token) {
    if (isClosing()) {
        close();
        return;
    }
    ::std::shared_ptr<WorkflowSchedulerInFlightWorkflowStatusStreamConnection> connection, retired;
    {
        ::std::lock_guard<::std::mutex> lock(mutex_);
        if (sink_.session() != token)
            return;
        if (connection_ && connection_->token() == token)
            return;
        retired = ::std::move(connection_);
        connection = ::std::make_shared<WorkflowSchedulerInFlightWorkflowStatusStreamConnection>(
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

inline void WorkflowSchedulerInFlightWorkflowStatusStream::stop(uint64_t token) {
    ::std::shared_ptr<WorkflowSchedulerInFlightWorkflowStatusStreamConnection> retired;
    {
        ::std::lock_guard<::std::mutex> lock(mutex_);
        if (!connection_ || (token && connection_->token() != token))
            return;
        retired = ::std::move(connection_);
    }
    retired->cancel();
}

inline void WorkflowSchedulerInFlightWorkflowStatusStream::close() noexcept {
    closed_.store(true);
    ::std::shared_ptr<WorkflowSchedulerInFlightWorkflowStatusStreamConnection> active;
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

// One capability of one proxy.
//
// The Domain handle is created once and outlives every connection made
// through it, so a subscriber that arrives after the previous stream
// ended is served by a new one.  The connection itself is opened by the
// first subscriber and cancelled by the last, which is what makes an
// unwatched capability cost nothing.
class WorkflowSchedulerObserveWorkflowStatusStream final
    : public ::std::enable_shared_from_this<WorkflowSchedulerObserveWorkflowStatusStream>,
      public ClientResource {
   public:
    using decltype_issue = ::rosa::Issue<::rosa::behavior::WorkflowObservationError, ::rosa::TransportError>;
    WorkflowSchedulerObserveWorkflowStatusStream(
        const ::std::shared_ptr<::rosa::behavior::grpc::WorkflowScheduler::Stub>& stub,
        const ::std::shared_ptr<RemoteRuntime>& runtime, const ::std::shared_ptr<ClientResources>& calls,
        ::rosa::behavior::WorkflowId workflowId)
        : stub_(stub),
          runtime_(runtime),
          calls_(calls),
          request_(encodeWorkflowSchedulerObserveWorkflowStatusRequest(
              WorkflowSchedulerObserveWorkflowStatusRequestArguments{workflowId})) {
    }

    // A handle that goes away takes its stream with it: a connection left
    // open would outlive the Domain handle it was feeding, and the
    // operation that reads it would still be holding a subscriber that is
    // gone.
    ~WorkflowSchedulerObserveWorkflowStatusStream() {
        stop();
    }

    // Installs the observer that opens and closes the connection.  It is a
    // separate step because it needs a shared pointer to this state, which
    // a constructor does not have.
    void attach() {
        sink_.onSessionSubscribers([weak = ::std::weak_ptr<WorkflowSchedulerObserveWorkflowStatusStream>(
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
    ::rosa::StateView<::rosa::behavior::WorkflowStatus,
                      ::rosa::Issue<::rosa::behavior::WorkflowObservationError, ::rosa::TransportError>>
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
                as_failure<::rosa::Issue<::rosa::behavior::WorkflowObservationError, ::rosa::TransportError>>(failure),
                token);
    }
    // Reports that the view can no longer vouch for what it last
    // observed.  A view has no gap to report, so an observation the
    // transport lost is an issue: the snapshot that follows carries the
    // last value the view did confirm, or nothing when it confirmed none.
    void issue(const ::rosa::Issue<::rosa::behavior::WorkflowObservationError, ::rosa::TransportError>& issue,
               uint64_t token) {
        sink_.issue(issue, token);
    }

    void publish(
        ::rosa::StateSnapshot<::rosa::behavior::WorkflowStatus,
                              ::rosa::Issue<::rosa::behavior::WorkflowObservationError, ::rosa::TransportError>>
            snapshot,
        uint64_t token) {
        sink_.publish(::std::move(snapshot), token);
    }

    // Whether `connection` is still the one this handle is fed from.  A
    // frame that arrives for a replaced connection is dropped rather than
    // delivered to the subscribers of its successor.
    bool isCurrent(const WorkflowSchedulerObserveWorkflowStatusStreamConnection* connection) {
        ::std::lock_guard<::std::mutex> lock(mutex_);
        return connection_.get() == connection;
    }

    // Drops the connection a completed or cancelled stream leaves behind.
    void finish(const WorkflowSchedulerObserveWorkflowStatusStreamConnection* connection) {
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
    ::std::shared_ptr<::rosa::behavior::grpc::WorkflowScheduler::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    ::std::shared_ptr<ClientResources> calls_;
    ::std::atomic<bool> closed_{false};
    ::rosa::behavior::grpc::WorkflowSchedulerObserveWorkflowStatusRequest request_;
    ::rosa::detail::RemoteStateSource<::rosa::behavior::WorkflowStatus,
                                      ::rosa::Issue<::rosa::behavior::WorkflowObservationError, ::rosa::TransportError>>
        sink_;
    ::std::mutex mutex_;
    ::std::shared_ptr<WorkflowSchedulerObserveWorkflowStatusStreamConnection> connection_;
};

// One connection of one capability.
//
// It is registered with the runtime for as long as it is in flight, so a
// completion always finds it, and it only writes to the Domain handle
// while it is still the connection that handle is fed from.
class WorkflowSchedulerObserveWorkflowStatusStreamConnection final
    : public CompletionHandler,
      public ::rosa::detail::RemoteDispatch<
          ::rosa::behavior::grpc::WorkflowSchedulerObserveWorkflowStatusNotification> {
   public:
    WorkflowSchedulerObserveWorkflowStatusStreamConnection(
        const ::std::shared_ptr<WorkflowSchedulerObserveWorkflowStatusStream>& owner,
        const ::std::shared_ptr<::rosa::behavior::grpc::WorkflowScheduler::Stub>& stub,
        const ::std::shared_ptr<RemoteRuntime>& runtime,
        ::rosa::behavior::grpc::WorkflowSchedulerObserveWorkflowStatusRequest request, uint64_t token)
        : ::rosa::detail::RemoteDispatch<::rosa::behavior::grpc::WorkflowSchedulerObserveWorkflowStatusNotification>(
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
        reader_ = stub_->PrepareAsyncObserveWorkflowStatus(&context_, request_, runtime_->client_queue());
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
    void deliver(::rosa::behavior::grpc::WorkflowSchedulerObserveWorkflowStatusNotification notification) override {
        // A frame this side cannot represent is a lost frame, not the end of
        // the stream: the frames after it are still readable, so only the loss
        // is reported.
        auto owner = owner_.lock();
        if (!owner || !owner->isCurrent(this) || owner->isClosing())
            return;
        auto decoded = decodeWorkflowSchedulerObserveWorkflowStatusNotification(notification);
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
            ::std::static_pointer_cast<WorkflowSchedulerObserveWorkflowStatusStreamConnection>(shared_from_this());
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

    ::std::weak_ptr<WorkflowSchedulerObserveWorkflowStatusStream> owner_;
    ::std::shared_ptr<::rosa::behavior::grpc::WorkflowScheduler::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    Phase phase_ = Phase::kStarting;
    bool delivered_ = false;
    const uint64_t token_;
    ::grpc::ClientContext context_;
    ::rosa::behavior::grpc::WorkflowSchedulerObserveWorkflowStatusRequest request_;
    ::rosa::behavior::grpc::WorkflowSchedulerObserveWorkflowStatusNotification notification_;
    ::grpc::Status status_;
    ::std::unique_ptr<
        ::grpc::ClientAsyncReader<::rosa::behavior::grpc::WorkflowSchedulerObserveWorkflowStatusNotification>>
        reader_;
};

inline void WorkflowSchedulerObserveWorkflowStatusStream::start(uint64_t token) {
    if (isClosing()) {
        close();
        return;
    }
    ::std::shared_ptr<WorkflowSchedulerObserveWorkflowStatusStreamConnection> connection, retired;
    {
        ::std::lock_guard<::std::mutex> lock(mutex_);
        if (sink_.session() != token)
            return;
        if (connection_ && connection_->token() == token)
            return;
        retired = ::std::move(connection_);
        connection = ::std::make_shared<WorkflowSchedulerObserveWorkflowStatusStreamConnection>(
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

inline void WorkflowSchedulerObserveWorkflowStatusStream::stop(uint64_t token) {
    ::std::shared_ptr<WorkflowSchedulerObserveWorkflowStatusStreamConnection> retired;
    {
        ::std::lock_guard<::std::mutex> lock(mutex_);
        if (!connection_ || (token && connection_->token() != token))
            return;
        retired = ::std::move(connection_);
    }
    retired->cancel();
}

inline void WorkflowSchedulerObserveWorkflowStatusStream::close() noexcept {
    closed_.store(true);
    ::std::shared_ptr<WorkflowSchedulerObserveWorkflowStatusStreamConnection> active;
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
struct WorkflowSchedulerGrpcProxy::Impl final {
    Impl(::std::shared_ptr<::grpc::Channel> channel, ::std::shared_ptr<RemoteRuntime> runtime,
         ::std::shared_ptr<ClientResources> calls)
        : channel_(::std::move(channel)),
          stub_(::rosa::behavior::grpc::WorkflowScheduler::NewStub(channel_)),
          runtime_(::std::move(runtime)),
          calls_(::std::move(calls)) {
        capability_inFlightWorkflowStatus_ =
            ::std::make_shared<WorkflowSchedulerInFlightWorkflowStatusStream>(stub_, runtime_, calls_);
        capability_inFlightWorkflowStatus_->attach();
    }

    ::std::shared_ptr<::grpc::Channel> channel_;
    ::std::shared_ptr<::rosa::behavior::grpc::WorkflowScheduler::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    ::std::shared_ptr<WorkflowSchedulerInFlightWorkflowStatusStream> capability_inFlightWorkflowStatus_;
    ::std::shared_ptr<ClientResources> calls_;
};

WorkflowSchedulerGrpcProxy::WorkflowSchedulerGrpcProxy(::std::shared_ptr<::grpc::Channel> channel,
                                                       ::std::shared_ptr<RemoteRuntime> runtime)
    : WorkflowSchedulerGrpcProxy(channel, runtime, ::std::make_shared<ClientResources>(runtime->max_client_unary())) {
}

WorkflowSchedulerGrpcProxy::WorkflowSchedulerGrpcProxy(::std::shared_ptr<::grpc::Channel> channel,
                                                       ::std::shared_ptr<RemoteRuntime> runtime,
                                                       ::std::shared_ptr<ClientResources> calls)
    : impl_(::std::make_unique<Impl>(::std::move(channel), ::std::move(runtime), ::std::move(calls))) {
    if (impl_->runtime_->client_queue() == nullptr) {
        throw ::std::invalid_argument("a proxy needs a runtime with a client completion queue");
    }
}

// The capabilities are owned by the shared states this drops, and each of
// those cancels its own connection on the way out.
WorkflowSchedulerGrpcProxy::~WorkflowSchedulerGrpcProxy() {
    impl_->calls_->close_unary();
}

::async::task<::tl::expected<void, ::rosa::Failure<::rosa::behavior::StartWorkflowError, ::rosa::TransportError>>>
WorkflowSchedulerGrpcProxy::startWorkflow(::rosa::behavior::WorkflowId workflowId) {
    WorkflowSchedulerStartWorkflowRequestArguments arguments;
    arguments.workflowId = workflowId;
    auto call = ::std::make_shared<WorkflowSchedulerStartWorkflowCall>(
        impl_->stub_, impl_->runtime_, encodeWorkflowSchedulerStartWorkflowRequest(arguments), impl_->calls_);
    impl_->runtime_->retain_handler(call);
    return call->start();
}

::async::task<::tl::expected<void, ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>>
WorkflowSchedulerGrpcProxy::pauseWorkflow(::rosa::behavior::WorkflowId workflowId) {
    WorkflowSchedulerPauseWorkflowRequestArguments arguments;
    arguments.workflowId = workflowId;
    auto call = ::std::make_shared<WorkflowSchedulerPauseWorkflowCall>(
        impl_->stub_, impl_->runtime_, encodeWorkflowSchedulerPauseWorkflowRequest(arguments), impl_->calls_);
    impl_->runtime_->retain_handler(call);
    return call->start();
}

::async::task<::tl::expected<void, ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>>
WorkflowSchedulerGrpcProxy::restoreWorkflow(::rosa::behavior::WorkflowId workflowId) {
    WorkflowSchedulerRestoreWorkflowRequestArguments arguments;
    arguments.workflowId = workflowId;
    auto call = ::std::make_shared<WorkflowSchedulerRestoreWorkflowCall>(
        impl_->stub_, impl_->runtime_, encodeWorkflowSchedulerRestoreWorkflowRequest(arguments), impl_->calls_);
    impl_->runtime_->retain_handler(call);
    return call->start();
}

::async::task<::tl::expected<void, ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>>
WorkflowSchedulerGrpcProxy::resumeWorkflow(::rosa::behavior::WorkflowId workflowId) {
    WorkflowSchedulerResumeWorkflowRequestArguments arguments;
    arguments.workflowId = workflowId;
    auto call = ::std::make_shared<WorkflowSchedulerResumeWorkflowCall>(
        impl_->stub_, impl_->runtime_, encodeWorkflowSchedulerResumeWorkflowRequest(arguments), impl_->calls_);
    impl_->runtime_->retain_handler(call);
    return call->start();
}

::async::task<::tl::expected<void, ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>>
WorkflowSchedulerGrpcProxy::clearWorkflowResumeIntervention(::rosa::behavior::WorkflowId workflowId) {
    WorkflowSchedulerClearWorkflowResumeInterventionRequestArguments arguments;
    arguments.workflowId = workflowId;
    auto call = ::std::make_shared<WorkflowSchedulerClearWorkflowResumeInterventionCall>(
        impl_->stub_, impl_->runtime_, encodeWorkflowSchedulerClearWorkflowResumeInterventionRequest(arguments),
        impl_->calls_);
    impl_->runtime_->retain_handler(call);
    return call->start();
}

::async::task<::tl::expected<void, ::rosa::Failure<::rosa::behavior::WorkflowSchedulingError, ::rosa::TransportError>>>
WorkflowSchedulerGrpcProxy::stopWorkflow(::rosa::behavior::WorkflowId workflowId) {
    WorkflowSchedulerStopWorkflowRequestArguments arguments;
    arguments.workflowId = workflowId;
    auto call = ::std::make_shared<WorkflowSchedulerStopWorkflowCall>(
        impl_->stub_, impl_->runtime_, encodeWorkflowSchedulerStopWorkflowRequest(arguments), impl_->calls_);
    impl_->runtime_->retain_handler(call);
    return call->start();
}

::rosa::StateView<::tl::optional<::rosa::behavior::WorkflowStatus>, ::rosa::Issue<::rosa::TransportError>>
WorkflowSchedulerGrpcProxy::inFlightWorkflowStatus() const {
    return impl_->capability_inFlightWorkflowStatus_->handle();
}

::rosa::StateView<::rosa::behavior::WorkflowStatus,
                  ::rosa::Issue<::rosa::behavior::WorkflowObservationError, ::rosa::TransportError>>
WorkflowSchedulerGrpcProxy::observeWorkflowStatus(::rosa::behavior::WorkflowId workflowId) const {
    auto state = ::std::make_shared<WorkflowSchedulerObserveWorkflowStatusStream>(impl_->stub_, impl_->runtime_,
                                                                                  impl_->calls_, workflowId);
    state->attach();
    return state->handle();
}
} // namespace rosa::behavior::detail
