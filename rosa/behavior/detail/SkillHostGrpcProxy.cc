// ts2x-generated: DO NOT EDIT.
#include "rosa/behavior/detail/SkillHostGrpcProxy.h"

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
class SkillHostStartExecutionCall final : public CompletionHandler {
   public:
    SkillHostStartExecutionCall(const ::std::shared_ptr<::rosa::behavior::grpc::SkillHost::Stub>& stub,
                                const ::std::shared_ptr<RemoteRuntime>& runtime,
                                ::rosa::behavior::grpc::SkillHostStartExecutionRequest request,
                                ::std::shared_ptr<ClientResources> calls)
        : stub_(stub), runtime_(runtime), calls_(::std::move(calls)), request_(::std::move(request)) {
    }

    ::async::task<::tl::expected<
        void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                              ::rosa::behavior::detail::StartSkillExecutionError, ::rosa::TransportError>>>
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
                ::tl::expected<
                    void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                          ::rosa::behavior::detail::StartSkillExecutionError, ::rosa::TransportError>>(
                    ::tl::unexpected(as_failure<::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                                ::rosa::behavior::detail::StartSkillExecutionError,
                                                                ::rosa::TransportError>>(
                        TransportFailure(
                            exhausted ? ::rosa::TransportError::kResourceExhausted : ::rosa::TransportError::kCancelled,
                            exhausted ? 8 : 1, exhausted ? "client unary capacity exceeded" : "client closed")))));
            return task;
        }
        runtime_->configure_unary(context_);
        reader_ = stub_->AsyncStartExecution(&context_, request_, runtime_->client_queue());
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
                auto decoded = decodeSkillHostStartExecutionResponse(response_);
                if (decoded) {
                    event_.set(::std::move(*decoded));
                } else {
                    event_.set(::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                                    ::rosa::behavior::detail::StartSkillExecutionError,
                                                                    ::rosa::TransportError>>(
                        ::tl::unexpected(as_failure<::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                                    ::rosa::behavior::detail::StartSkillExecutionError,
                                                                    ::rosa::TransportError>>(decoded.error()))));
                }
            } else {
                event_.set(::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                                ::rosa::behavior::detail::StartSkillExecutionError,
                                                                ::rosa::TransportError>>(
                    ::tl::unexpected(as_failure<::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                                ::rosa::behavior::detail::StartSkillExecutionError,
                                                                ::rosa::TransportError>>(
                        map_transport_status(status_.error_code(), status_.error_message())))));
            }
        } catch (...) {
            event_.set_exception(::std::current_exception());
        }
    }

   private:
    ::std::shared_ptr<::rosa::behavior::grpc::SkillHost::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    // The event that completes the task `start` handed out.
    ::async::event_task<::tl::expected<
        void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                              ::rosa::behavior::detail::StartSkillExecutionError, ::rosa::TransportError>>>
        event_;
    ::std::shared_ptr<ClientResources> calls_;
    ::grpc::ClientContext context_;
    ::rosa::behavior::grpc::SkillHostStartExecutionRequest request_;
    ::rosa::behavior::grpc::SkillHostStartExecutionResponse response_;
    ::grpc::Status status_;
    ::std::unique_ptr<::grpc::ClientAsyncResponseReader<::rosa::behavior::grpc::SkillHostStartExecutionResponse>>
        reader_;
};

// One unary call.
//
// The Domain value is fulfilled from the call's own completion event, so
// the event is owned here rather than by the caller's stack.
class SkillHostRestoreExecutionCall final : public CompletionHandler {
   public:
    SkillHostRestoreExecutionCall(const ::std::shared_ptr<::rosa::behavior::grpc::SkillHost::Stub>& stub,
                                  const ::std::shared_ptr<RemoteRuntime>& runtime,
                                  ::rosa::behavior::grpc::SkillHostRestoreExecutionRequest request,
                                  ::std::shared_ptr<ClientResources> calls)
        : stub_(stub), runtime_(runtime), calls_(::std::move(calls)), request_(::std::move(request)) {
    }

    ::async::task<
        ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::RestoreSkillExecutionError,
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
                       void, ::rosa::Failure<::rosa::behavior::detail::RestoreSkillExecutionError,
                                             ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>(
                ::tl::unexpected(
                    as_failure<
                        ::rosa::Failure<::rosa::behavior::detail::RestoreSkillExecutionError,
                                        ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>(
                        TransportFailure(
                            exhausted ? ::rosa::TransportError::kResourceExhausted : ::rosa::TransportError::kCancelled,
                            exhausted ? 8 : 1, exhausted ? "client unary capacity exceeded" : "client closed")))));
            return task;
        }
        runtime_->configure_unary(context_);
        reader_ = stub_->AsyncRestoreExecution(&context_, request_, runtime_->client_queue());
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
                auto decoded = decodeSkillHostRestoreExecutionResponse(response_);
                if (decoded) {
                    event_.set(::std::move(*decoded));
                } else {
                    event_.set(
                        ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::RestoreSkillExecutionError,
                                                             ::rosa::behavior::detail::SkillHostSessionError,
                                                             ::rosa::TransportError>>(
                            ::tl::unexpected(
                                as_failure<::rosa::Failure<::rosa::behavior::detail::RestoreSkillExecutionError,
                                                           ::rosa::behavior::detail::SkillHostSessionError,
                                                           ::rosa::TransportError>>(decoded.error()))));
                }
            } else {
                event_.set(::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::RestoreSkillExecutionError,
                                                                ::rosa::behavior::detail::SkillHostSessionError,
                                                                ::rosa::TransportError>>(
                    ::tl::unexpected(
                        as_failure<
                            ::rosa::Failure<::rosa::behavior::detail::RestoreSkillExecutionError,
                                            ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>(
                            map_transport_status(status_.error_code(), status_.error_message())))));
            }
        } catch (...) {
            event_.set_exception(::std::current_exception());
        }
    }

   private:
    ::std::shared_ptr<::rosa::behavior::grpc::SkillHost::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    // The event that completes the task `start` handed out.
    ::async::event_task<
        ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::RestoreSkillExecutionError,
                                             ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>>
        event_;
    ::std::shared_ptr<ClientResources> calls_;
    ::grpc::ClientContext context_;
    ::rosa::behavior::grpc::SkillHostRestoreExecutionRequest request_;
    ::rosa::behavior::grpc::SkillHostRestoreExecutionResponse response_;
    ::grpc::Status status_;
    ::std::unique_ptr<::grpc::ClientAsyncResponseReader<::rosa::behavior::grpc::SkillHostRestoreExecutionResponse>>
        reader_;
};

// One unary call.
//
// The Domain value is fulfilled from the call's own completion event, so
// the event is owned here rather than by the caller's stack.
class SkillHostPauseExecutionCall final : public CompletionHandler {
   public:
    SkillHostPauseExecutionCall(const ::std::shared_ptr<::rosa::behavior::grpc::SkillHost::Stub>& stub,
                                const ::std::shared_ptr<RemoteRuntime>& runtime,
                                ::rosa::behavior::grpc::SkillHostPauseExecutionRequest request,
                                ::std::shared_ptr<ClientResources> calls)
        : stub_(stub), runtime_(runtime), calls_(::std::move(calls)), request_(::std::move(request)) {
    }

    ::async::task<
        ::tl::expected<::std::chrono::duration<int64_t, ::std::nano>,
                       ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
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
                       ::std::chrono::duration<int64_t, ::std::nano>,
                       ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                                       ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>(
                ::tl::unexpected(
                    as_failure<
                        ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                                        ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>(
                        TransportFailure(
                            exhausted ? ::rosa::TransportError::kResourceExhausted : ::rosa::TransportError::kCancelled,
                            exhausted ? 8 : 1, exhausted ? "client unary capacity exceeded" : "client closed")))));
            return task;
        }
        runtime_->configure_unary(context_);
        reader_ = stub_->AsyncPauseExecution(&context_, request_, runtime_->client_queue());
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
                auto decoded = decodeSkillHostPauseExecutionResponse(response_);
                if (decoded) {
                    event_.set(::std::move(*decoded));
                } else {
                    event_.set(
                        ::tl::expected<
                            ::std::chrono::duration<int64_t, ::std::nano>,
                            ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                                            ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>(
                            ::tl::unexpected(
                                as_failure<::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                                                           ::rosa::behavior::detail::SkillHostSessionError,
                                                           ::rosa::TransportError>>(decoded.error()))));
                }
            } else {
                event_.set(::tl::expected<
                           ::std::chrono::duration<int64_t, ::std::nano>,
                           ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                                           ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>(
                    ::tl::unexpected(
                        as_failure<
                            ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                                            ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>(
                            map_transport_status(status_.error_code(), status_.error_message())))));
            }
        } catch (...) {
            event_.set_exception(::std::current_exception());
        }
    }

   private:
    ::std::shared_ptr<::rosa::behavior::grpc::SkillHost::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    // The event that completes the task `start` handed out.
    ::async::event_task<
        ::tl::expected<::std::chrono::duration<int64_t, ::std::nano>,
                       ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                                       ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>>
        event_;
    ::std::shared_ptr<ClientResources> calls_;
    ::grpc::ClientContext context_;
    ::rosa::behavior::grpc::SkillHostPauseExecutionRequest request_;
    ::rosa::behavior::grpc::SkillHostPauseExecutionResponse response_;
    ::grpc::Status status_;
    ::std::unique_ptr<::grpc::ClientAsyncResponseReader<::rosa::behavior::grpc::SkillHostPauseExecutionResponse>>
        reader_;
};

// One unary call.
//
// The Domain value is fulfilled from the call's own completion event, so
// the event is owned here rather than by the caller's stack.
class SkillHostResumeExecutionCall final : public CompletionHandler {
   public:
    SkillHostResumeExecutionCall(const ::std::shared_ptr<::rosa::behavior::grpc::SkillHost::Stub>& stub,
                                 const ::std::shared_ptr<RemoteRuntime>& runtime,
                                 ::rosa::behavior::grpc::SkillHostResumeExecutionRequest request,
                                 ::std::shared_ptr<ClientResources> calls)
        : stub_(stub), runtime_(runtime), calls_(::std::move(calls)), request_(::std::move(request)) {
    }

    ::async::task<
        ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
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
                       void, ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                                             ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>(
                ::tl::unexpected(
                    as_failure<
                        ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                                        ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>(
                        TransportFailure(
                            exhausted ? ::rosa::TransportError::kResourceExhausted : ::rosa::TransportError::kCancelled,
                            exhausted ? 8 : 1, exhausted ? "client unary capacity exceeded" : "client closed")))));
            return task;
        }
        runtime_->configure_unary(context_);
        reader_ = stub_->AsyncResumeExecution(&context_, request_, runtime_->client_queue());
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
                auto decoded = decodeSkillHostResumeExecutionResponse(response_);
                if (decoded) {
                    event_.set(::std::move(*decoded));
                } else {
                    event_.set(
                        ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                                                             ::rosa::behavior::detail::SkillHostSessionError,
                                                             ::rosa::TransportError>>(
                            ::tl::unexpected(
                                as_failure<::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                                                           ::rosa::behavior::detail::SkillHostSessionError,
                                                           ::rosa::TransportError>>(decoded.error()))));
                }
            } else {
                event_.set(::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                                                                ::rosa::behavior::detail::SkillHostSessionError,
                                                                ::rosa::TransportError>>(
                    ::tl::unexpected(
                        as_failure<
                            ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                                            ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>(
                            map_transport_status(status_.error_code(), status_.error_message())))));
            }
        } catch (...) {
            event_.set_exception(::std::current_exception());
        }
    }

   private:
    ::std::shared_ptr<::rosa::behavior::grpc::SkillHost::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    // The event that completes the task `start` handed out.
    ::async::event_task<
        ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                                             ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>>
        event_;
    ::std::shared_ptr<ClientResources> calls_;
    ::grpc::ClientContext context_;
    ::rosa::behavior::grpc::SkillHostResumeExecutionRequest request_;
    ::rosa::behavior::grpc::SkillHostResumeExecutionResponse response_;
    ::grpc::Status status_;
    ::std::unique_ptr<::grpc::ClientAsyncResponseReader<::rosa::behavior::grpc::SkillHostResumeExecutionResponse>>
        reader_;
};

// One unary call.
//
// The Domain value is fulfilled from the call's own completion event, so
// the event is owned here rather than by the caller's stack.
class SkillHostStopExecutionCall final : public CompletionHandler {
   public:
    SkillHostStopExecutionCall(const ::std::shared_ptr<::rosa::behavior::grpc::SkillHost::Stub>& stub,
                               const ::std::shared_ptr<RemoteRuntime>& runtime,
                               ::rosa::behavior::grpc::SkillHostStopExecutionRequest request,
                               ::std::shared_ptr<ClientResources> calls)
        : stub_(stub), runtime_(runtime), calls_(::std::move(calls)), request_(::std::move(request)) {
    }

    ::async::task<
        ::tl::expected<::std::chrono::duration<int64_t, ::std::nano>,
                       ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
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
                       ::std::chrono::duration<int64_t, ::std::nano>,
                       ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                                       ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>(
                ::tl::unexpected(
                    as_failure<
                        ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                                        ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>(
                        TransportFailure(
                            exhausted ? ::rosa::TransportError::kResourceExhausted : ::rosa::TransportError::kCancelled,
                            exhausted ? 8 : 1, exhausted ? "client unary capacity exceeded" : "client closed")))));
            return task;
        }
        runtime_->configure_unary(context_);
        reader_ = stub_->AsyncStopExecution(&context_, request_, runtime_->client_queue());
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
                auto decoded = decodeSkillHostStopExecutionResponse(response_);
                if (decoded) {
                    event_.set(::std::move(*decoded));
                } else {
                    event_.set(
                        ::tl::expected<
                            ::std::chrono::duration<int64_t, ::std::nano>,
                            ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                                            ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>(
                            ::tl::unexpected(
                                as_failure<::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                                                           ::rosa::behavior::detail::SkillHostSessionError,
                                                           ::rosa::TransportError>>(decoded.error()))));
                }
            } else {
                event_.set(::tl::expected<
                           ::std::chrono::duration<int64_t, ::std::nano>,
                           ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                                           ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>(
                    ::tl::unexpected(
                        as_failure<
                            ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                                            ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>(
                            map_transport_status(status_.error_code(), status_.error_message())))));
            }
        } catch (...) {
            event_.set_exception(::std::current_exception());
        }
    }

   private:
    ::std::shared_ptr<::rosa::behavior::grpc::SkillHost::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    // The event that completes the task `start` handed out.
    ::async::event_task<
        ::tl::expected<::std::chrono::duration<int64_t, ::std::nano>,
                       ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                                       ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>>
        event_;
    ::std::shared_ptr<ClientResources> calls_;
    ::grpc::ClientContext context_;
    ::rosa::behavior::grpc::SkillHostStopExecutionRequest request_;
    ::rosa::behavior::grpc::SkillHostStopExecutionResponse response_;
    ::grpc::Status status_;
    ::std::unique_ptr<::grpc::ClientAsyncResponseReader<::rosa::behavior::grpc::SkillHostStopExecutionResponse>>
        reader_;
};

// One unary call.
//
// The Domain value is fulfilled from the call's own completion event, so
// the event is owned here rather than by the caller's stack.
class SkillHostNotifyEStopCall final : public CompletionHandler {
   public:
    SkillHostNotifyEStopCall(const ::std::shared_ptr<::rosa::behavior::grpc::SkillHost::Stub>& stub,
                             const ::std::shared_ptr<RemoteRuntime>& runtime,
                             ::rosa::behavior::grpc::SkillHostNotifyEStopRequest request,
                             ::std::shared_ptr<ClientResources> calls)
        : stub_(stub), runtime_(runtime), calls_(::std::move(calls)), request_(::std::move(request)) {
    }

    ::async::task<
        ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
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
                       void, ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                                             ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>(
                ::tl::unexpected(
                    as_failure<
                        ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                                        ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>(
                        TransportFailure(
                            exhausted ? ::rosa::TransportError::kResourceExhausted : ::rosa::TransportError::kCancelled,
                            exhausted ? 8 : 1, exhausted ? "client unary capacity exceeded" : "client closed")))));
            return task;
        }
        runtime_->configure_unary(context_);
        reader_ = stub_->AsyncNotifyEStop(&context_, request_, runtime_->client_queue());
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
                auto decoded = decodeSkillHostNotifyEStopResponse(response_);
                if (decoded) {
                    event_.set(::std::move(*decoded));
                } else {
                    event_.set(
                        ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                                                             ::rosa::behavior::detail::SkillHostSessionError,
                                                             ::rosa::TransportError>>(
                            ::tl::unexpected(
                                as_failure<::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                                                           ::rosa::behavior::detail::SkillHostSessionError,
                                                           ::rosa::TransportError>>(decoded.error()))));
                }
            } else {
                event_.set(::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                                                                ::rosa::behavior::detail::SkillHostSessionError,
                                                                ::rosa::TransportError>>(
                    ::tl::unexpected(
                        as_failure<
                            ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                                            ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>(
                            map_transport_status(status_.error_code(), status_.error_message())))));
            }
        } catch (...) {
            event_.set_exception(::std::current_exception());
        }
    }

   private:
    ::std::shared_ptr<::rosa::behavior::grpc::SkillHost::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    // The event that completes the task `start` handed out.
    ::async::event_task<
        ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                                             ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>>
        event_;
    ::std::shared_ptr<ClientResources> calls_;
    ::grpc::ClientContext context_;
    ::rosa::behavior::grpc::SkillHostNotifyEStopRequest request_;
    ::rosa::behavior::grpc::SkillHostNotifyEStopResponse response_;
    ::grpc::Status status_;
    ::std::unique_ptr<::grpc::ClientAsyncResponseReader<::rosa::behavior::grpc::SkillHostNotifyEStopResponse>> reader_;
};

} // namespace

// Everything one proxy owns: the connection it was given, the stub built
// from it, the runtime its completions arrive on, and one shared state per
// capability.  Capability members are prefixed so that a capability cannot
// be named into a collision with the three fixed ones.
struct SkillHostGrpcProxy::Impl final {
    Impl(::std::shared_ptr<::grpc::Channel> channel, ::std::shared_ptr<RemoteRuntime> runtime,
         ::std::shared_ptr<ClientResources> calls)
        : channel_(::std::move(channel)),
          stub_(::rosa::behavior::grpc::SkillHost::NewStub(channel_)),
          runtime_(::std::move(runtime)),
          calls_(::std::move(calls)) {
        (void)stub_;
    }

    ::std::shared_ptr<::grpc::Channel> channel_;
    ::std::shared_ptr<::rosa::behavior::grpc::SkillHost::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    ::std::shared_ptr<ClientResources> calls_;
};

SkillHostGrpcProxy::SkillHostGrpcProxy(::std::shared_ptr<::grpc::Channel> channel,
                                       ::std::shared_ptr<RemoteRuntime> runtime)
    : SkillHostGrpcProxy(channel, runtime, ::std::make_shared<ClientResources>(runtime->max_client_unary())) {
}

SkillHostGrpcProxy::SkillHostGrpcProxy(::std::shared_ptr<::grpc::Channel> channel,
                                       ::std::shared_ptr<RemoteRuntime> runtime,
                                       ::std::shared_ptr<ClientResources> calls)
    : impl_(::std::make_unique<Impl>(::std::move(channel), ::std::move(runtime), ::std::move(calls))) {
    if (impl_->runtime_->client_queue() == nullptr) {
        throw ::std::invalid_argument("a proxy needs a runtime with a client completion queue");
    }
}

// The capabilities are owned by the shared states this drops, and each of
// those cancels its own connection on the way out.
SkillHostGrpcProxy::~SkillHostGrpcProxy() {
    impl_->calls_->close_unary();
}

::async::task<
    ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                         ::rosa::behavior::detail::StartSkillExecutionError, ::rosa::TransportError>>>
SkillHostGrpcProxy::startExecution(::rosa::behavior::SkillHostSessionId sessionId,
                                   ::rosa::behavior::SkillExecution execution) {
    SkillHostStartExecutionRequestArguments arguments;
    arguments.sessionId = sessionId;
    arguments.execution = execution;
    auto call = ::std::make_shared<SkillHostStartExecutionCall>(
        impl_->stub_, impl_->runtime_, encodeSkillHostStartExecutionRequest(arguments), impl_->calls_);
    impl_->runtime_->retain_handler(call);
    return call->start();
}

::async::task<
    ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::RestoreSkillExecutionError,
                                         ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>>
SkillHostGrpcProxy::restoreExecution(::rosa::behavior::SkillHostSessionId sessionId,
                                     ::rosa::behavior::SkillExecution execution) {
    SkillHostRestoreExecutionRequestArguments arguments;
    arguments.sessionId = sessionId;
    arguments.execution = execution;
    auto call = ::std::make_shared<SkillHostRestoreExecutionCall>(
        impl_->stub_, impl_->runtime_, encodeSkillHostRestoreExecutionRequest(arguments), impl_->calls_);
    impl_->runtime_->retain_handler(call);
    return call->start();
}

::async::task<::tl::expected<::std::chrono::duration<int64_t, ::std::nano>,
                             ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                                             ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>>
SkillHostGrpcProxy::pauseExecution(::rosa::behavior::SkillHostSessionId sessionId,
                                   ::rosa::behavior::SkillExecutionId executionId) {
    SkillHostPauseExecutionRequestArguments arguments;
    arguments.sessionId = sessionId;
    arguments.executionId = executionId;
    auto call = ::std::make_shared<SkillHostPauseExecutionCall>(
        impl_->stub_, impl_->runtime_, encodeSkillHostPauseExecutionRequest(arguments), impl_->calls_);
    impl_->runtime_->retain_handler(call);
    return call->start();
}

::async::task<
    ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                                         ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>>
SkillHostGrpcProxy::resumeExecution(::rosa::behavior::SkillHostSessionId sessionId,
                                    ::rosa::behavior::SkillExecutionId executionId) {
    SkillHostResumeExecutionRequestArguments arguments;
    arguments.sessionId = sessionId;
    arguments.executionId = executionId;
    auto call = ::std::make_shared<SkillHostResumeExecutionCall>(
        impl_->stub_, impl_->runtime_, encodeSkillHostResumeExecutionRequest(arguments), impl_->calls_);
    impl_->runtime_->retain_handler(call);
    return call->start();
}

::async::task<::tl::expected<::std::chrono::duration<int64_t, ::std::nano>,
                             ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                                             ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>>
SkillHostGrpcProxy::stopExecution(::rosa::behavior::SkillHostSessionId sessionId,
                                  ::rosa::behavior::SkillExecutionId executionId) {
    SkillHostStopExecutionRequestArguments arguments;
    arguments.sessionId = sessionId;
    arguments.executionId = executionId;
    auto call = ::std::make_shared<SkillHostStopExecutionCall>(
        impl_->stub_, impl_->runtime_, encodeSkillHostStopExecutionRequest(arguments), impl_->calls_);
    impl_->runtime_->retain_handler(call);
    return call->start();
}

::async::task<
    ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                                         ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>>
SkillHostGrpcProxy::notifyEStop(::rosa::behavior::SkillHostSessionId sessionId,
                                ::rosa::behavior::SkillExecutionId executionId, ::rosa::behavior::EStopAction action) {
    SkillHostNotifyEStopRequestArguments arguments;
    arguments.sessionId = sessionId;
    arguments.executionId = executionId;
    arguments.action = action;
    auto call = ::std::make_shared<SkillHostNotifyEStopCall>(
        impl_->stub_, impl_->runtime_, encodeSkillHostNotifyEStopRequest(arguments), impl_->calls_);
    impl_->runtime_->retain_handler(call);
    return call->start();
}

} // namespace rosa::behavior::detail
