// ts2x-generated: DO NOT EDIT.
#include "rosa/behavior/detail/SkillExecutionGatewayGrpcServantInvoker.h"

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

#include <deque>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <tl/expected.hpp>
#include <utility>

#include "rosa/behavior/detail/BehaviorCodec.h"
#include "rosa/behavior/grpc/behavior.grpc.pb.h"

namespace rosa::behavior::detail {

// One unary call, from the moment its slot is armed to the moment it is
// answered.
//
// The queue thread only decodes and hands the call on; the servant runs on
// the caller's executor, and the answer is encoded by the continuation of
// the Domain task, so nothing on this path waits for it.
class SkillExecutionGatewayGrpcServantInvoker::SkillExecutionGatewayReportProgressSlot final
    : public CompletionHandler {
   public:
    SkillExecutionGatewayReportProgressSlot(::std::shared_ptr<SkillExecutionGatewayGrpcServantInvoker> service,
                                            ::std::shared_ptr<::rosa::behavior::detail::SkillExecutionGateway> servant,
                                            ::std::shared_ptr<RemoteRuntime> runtime)
        : service_(service), servant_(::std::move(servant)), runtime_(::std::move(runtime)), responder_(&context_) {
    }

    void arm() {
        auto self = ::std::static_pointer_cast<SkillExecutionGatewayReportProgressSlot>(shared_from_this());
        done_ = ::std::make_shared<Done>(self, runtime_);
        runtime_->retain_handler(done_);
        context_.AsyncNotifyWhenDone(done_.get());
        service_->RequestReportProgress(&context_, &request_, &responder_, runtime_->server_queue(),
                                        runtime_->server_queue(), this);
    }

    void complete(bool ok) override {
        if (!answering_.load()) {
            if (!ok) {
                // The server is shutting down, so the slot stays empty.
                runtime_->release_handler(done_.get());
                runtime_->release_handler(this);
                return;
            }
            admitted_.store(runtime_->begin_server_unary());
            answering_.store(true);
            if (!runtime_->stopping())
                service_->arm_reportProgress();
            if (cancelled_.load()) {
                peer_cancelled();
                return;
            }
            if (!admitted_.load()) {
                refuse(::grpc::Status(
                    runtime_->stopping() ? ::grpc::StatusCode::CANCELLED : ::grpc::StatusCode::RESOURCE_EXHAUSTED,
                    "unary admission rejected"));
                return;
            }
            auto self = ::std::static_pointer_cast<SkillExecutionGatewayReportProgressSlot>(shared_from_this());
            if (!runtime_->post([self] { self->dispatch(); }))
                refuse(::grpc::Status(::grpc::StatusCode::UNAVAILABLE, "executor rejected request"));
            return;
        }
        responded_.store(true);
        conclude();
    }

   private:
    void dispatch() {
        if (finishing_.load())
            return;
        if (runtime_->stopping()) {
            refuse(::grpc::Status(::grpc::StatusCode::CANCELLED, "runtime stopping"));
            return;
        }
        try {
            auto arguments = decodeSkillExecutionGatewayReportProgressRequest(request_);
            if (!arguments) {
                // A request the Domain cannot represent is never answered with
                // success.
                refuse(::grpc::Status(::grpc::StatusCode::INVALID_ARGUMENT, "malformed request"));
                return;
            }
            auto self = ::std::static_pointer_cast<SkillExecutionGatewayReportProgressSlot>(shared_from_this());
            // The continuation takes the task rather than its value: a servant that
            // fails without producing one leaves a cancelled task, whose value
            // continuation would never run and whose call would then never be
            // answered.
            servant_->reportProgress(arguments->sessionId, arguments->executionId, arguments->progress)
                .then([weak = ::std::weak_ptr<SkillExecutionGatewayReportProgressSlot>(self)](
                          ::async::task<::tl::expected<
                              void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                    ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>>
                              task) {
                    auto self = weak.lock();
                    if (!self || self->finishing_.load())
                        return;
                    try {
                        self->response_ = encodeSkillExecutionGatewayReportProgressResponse(task.get());
                        if (!self->finishing_.exchange(true))
                            self->responder_.Finish(self->response_, ::grpc::Status::OK, self.get());
                    } catch (const ::async::task_canceled&) {
                        self->refuse(::grpc::Status(::grpc::StatusCode::CANCELLED, "servant task cancelled"));
                    } catch (...) {
                        self->refuse(
                            ::grpc::Status(::grpc::StatusCode::INTERNAL, "servant task or response encoding failed"));
                    }
                });
        } catch (...) {
            refuse(::grpc::Status(::grpc::StatusCode::INTERNAL, "servant invocation failed"));
        }
    }

    void refuse(const ::grpc::Status& status) {
        if (!finishing_.exchange(true))
            responder_.FinishWithError(status, this);
    }

    void peer_cancelled() {
        // Done already proves peer termination. No new Finish is needed.
        if (!finishing_.exchange(true))
            responded_.store(true);
        conclude();
    }
    void conclude() {
        if (ended_.load() && responded_.load() && !released_.exchange(true)) {
            if (admitted_.load())
                runtime_->end_server_unary();
            runtime_->release_handler(this);
        }
    }
    class Done final : public CompletionHandler {
       public:
        Done(::std::weak_ptr<SkillExecutionGatewayReportProgressSlot> slot, ::std::shared_ptr<RemoteRuntime> runtime)
            : slot_(::std::move(slot)), runtime_(::std::move(runtime)) {
        }
        void complete(bool) override {
            if (auto slot = slot_.lock()) {
                slot->ended_.store(true);
                if (slot->context_.IsCancelled()) {
                    slot->cancelled_.store(true);
                    if (slot->answering_.load())
                        slot->peer_cancelled();
                }
                slot->conclude();
            }
            runtime_->release_handler(this);
        }

       private:
        ::std::weak_ptr<SkillExecutionGatewayReportProgressSlot> slot_;
        ::std::shared_ptr<RemoteRuntime> runtime_;
    };

    ::std::shared_ptr<SkillExecutionGatewayGrpcServantInvoker> service_;
    ::std::shared_ptr<::rosa::behavior::detail::SkillExecutionGateway> servant_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    ::std::shared_ptr<Done> done_;
    ::std::atomic<bool> answering_{false}, ended_{false}, responded_{false}, cancelled_{false}, released_{false};
    ::std::atomic<bool> finishing_{false}, admitted_{false};
    ::grpc::ServerContext context_;
    ::rosa::behavior::grpc::SkillExecutionGatewayReportProgressRequest request_;
    ::rosa::behavior::grpc::SkillExecutionGatewayReportProgressResponse response_;
    ::grpc::ServerAsyncResponseWriter<::rosa::behavior::grpc::SkillExecutionGatewayReportProgressResponse> responder_;
};

// One unary call, from the moment its slot is armed to the moment it is
// answered.
//
// The queue thread only decodes and hands the call on; the servant runs on
// the caller's executor, and the answer is encoded by the continuation of
// the Domain task, so nothing on this path waits for it.
class SkillExecutionGatewayGrpcServantInvoker::SkillExecutionGatewayReportCheckpointSlot final
    : public CompletionHandler {
   public:
    SkillExecutionGatewayReportCheckpointSlot(
        ::std::shared_ptr<SkillExecutionGatewayGrpcServantInvoker> service,
        ::std::shared_ptr<::rosa::behavior::detail::SkillExecutionGateway> servant,
        ::std::shared_ptr<RemoteRuntime> runtime)
        : service_(service), servant_(::std::move(servant)), runtime_(::std::move(runtime)), responder_(&context_) {
    }

    void arm() {
        auto self = ::std::static_pointer_cast<SkillExecutionGatewayReportCheckpointSlot>(shared_from_this());
        done_ = ::std::make_shared<Done>(self, runtime_);
        runtime_->retain_handler(done_);
        context_.AsyncNotifyWhenDone(done_.get());
        service_->RequestReportCheckpoint(&context_, &request_, &responder_, runtime_->server_queue(),
                                          runtime_->server_queue(), this);
    }

    void complete(bool ok) override {
        if (!answering_.load()) {
            if (!ok) {
                // The server is shutting down, so the slot stays empty.
                runtime_->release_handler(done_.get());
                runtime_->release_handler(this);
                return;
            }
            admitted_.store(runtime_->begin_server_unary());
            answering_.store(true);
            if (!runtime_->stopping())
                service_->arm_reportCheckpoint();
            if (cancelled_.load()) {
                peer_cancelled();
                return;
            }
            if (!admitted_.load()) {
                refuse(::grpc::Status(
                    runtime_->stopping() ? ::grpc::StatusCode::CANCELLED : ::grpc::StatusCode::RESOURCE_EXHAUSTED,
                    "unary admission rejected"));
                return;
            }
            auto self = ::std::static_pointer_cast<SkillExecutionGatewayReportCheckpointSlot>(shared_from_this());
            if (!runtime_->post([self] { self->dispatch(); }))
                refuse(::grpc::Status(::grpc::StatusCode::UNAVAILABLE, "executor rejected request"));
            return;
        }
        responded_.store(true);
        conclude();
    }

   private:
    void dispatch() {
        if (finishing_.load())
            return;
        if (runtime_->stopping()) {
            refuse(::grpc::Status(::grpc::StatusCode::CANCELLED, "runtime stopping"));
            return;
        }
        try {
            auto arguments = decodeSkillExecutionGatewayReportCheckpointRequest(request_);
            if (!arguments) {
                // A request the Domain cannot represent is never answered with
                // success.
                refuse(::grpc::Status(::grpc::StatusCode::INVALID_ARGUMENT, "malformed request"));
                return;
            }
            auto self = ::std::static_pointer_cast<SkillExecutionGatewayReportCheckpointSlot>(shared_from_this());
            // The continuation takes the task rather than its value: a servant that
            // fails without producing one leaves a cancelled task, whose value
            // continuation would never run and whose call would then never be
            // answered.
            servant_->reportCheckpoint(arguments->sessionId, arguments->executionId, arguments->checkpoint)
                .then([weak = ::std::weak_ptr<SkillExecutionGatewayReportCheckpointSlot>(self)](
                          ::async::task<::tl::expected<
                              void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                    ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>>
                              task) {
                    auto self = weak.lock();
                    if (!self || self->finishing_.load())
                        return;
                    try {
                        self->response_ = encodeSkillExecutionGatewayReportCheckpointResponse(task.get());
                        if (!self->finishing_.exchange(true))
                            self->responder_.Finish(self->response_, ::grpc::Status::OK, self.get());
                    } catch (const ::async::task_canceled&) {
                        self->refuse(::grpc::Status(::grpc::StatusCode::CANCELLED, "servant task cancelled"));
                    } catch (...) {
                        self->refuse(
                            ::grpc::Status(::grpc::StatusCode::INTERNAL, "servant task or response encoding failed"));
                    }
                });
        } catch (...) {
            refuse(::grpc::Status(::grpc::StatusCode::INTERNAL, "servant invocation failed"));
        }
    }

    void refuse(const ::grpc::Status& status) {
        if (!finishing_.exchange(true))
            responder_.FinishWithError(status, this);
    }

    void peer_cancelled() {
        // Done already proves peer termination. No new Finish is needed.
        if (!finishing_.exchange(true))
            responded_.store(true);
        conclude();
    }
    void conclude() {
        if (ended_.load() && responded_.load() && !released_.exchange(true)) {
            if (admitted_.load())
                runtime_->end_server_unary();
            runtime_->release_handler(this);
        }
    }
    class Done final : public CompletionHandler {
       public:
        Done(::std::weak_ptr<SkillExecutionGatewayReportCheckpointSlot> slot, ::std::shared_ptr<RemoteRuntime> runtime)
            : slot_(::std::move(slot)), runtime_(::std::move(runtime)) {
        }
        void complete(bool) override {
            if (auto slot = slot_.lock()) {
                slot->ended_.store(true);
                if (slot->context_.IsCancelled()) {
                    slot->cancelled_.store(true);
                    if (slot->answering_.load())
                        slot->peer_cancelled();
                }
                slot->conclude();
            }
            runtime_->release_handler(this);
        }

       private:
        ::std::weak_ptr<SkillExecutionGatewayReportCheckpointSlot> slot_;
        ::std::shared_ptr<RemoteRuntime> runtime_;
    };

    ::std::shared_ptr<SkillExecutionGatewayGrpcServantInvoker> service_;
    ::std::shared_ptr<::rosa::behavior::detail::SkillExecutionGateway> servant_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    ::std::shared_ptr<Done> done_;
    ::std::atomic<bool> answering_{false}, ended_{false}, responded_{false}, cancelled_{false}, released_{false};
    ::std::atomic<bool> finishing_{false}, admitted_{false};
    ::grpc::ServerContext context_;
    ::rosa::behavior::grpc::SkillExecutionGatewayReportCheckpointRequest request_;
    ::rosa::behavior::grpc::SkillExecutionGatewayReportCheckpointResponse response_;
    ::grpc::ServerAsyncResponseWriter<::rosa::behavior::grpc::SkillExecutionGatewayReportCheckpointResponse> responder_;
};

// One unary call, from the moment its slot is armed to the moment it is
// answered.
//
// The queue thread only decodes and hands the call on; the servant runs on
// the caller's executor, and the answer is encoded by the continuation of
// the Domain task, so nothing on this path waits for it.
class SkillExecutionGatewayGrpcServantInvoker::SkillExecutionGatewayReportPausedSlot final : public CompletionHandler {
   public:
    SkillExecutionGatewayReportPausedSlot(::std::shared_ptr<SkillExecutionGatewayGrpcServantInvoker> service,
                                          ::std::shared_ptr<::rosa::behavior::detail::SkillExecutionGateway> servant,
                                          ::std::shared_ptr<RemoteRuntime> runtime)
        : service_(service), servant_(::std::move(servant)), runtime_(::std::move(runtime)), responder_(&context_) {
    }

    void arm() {
        auto self = ::std::static_pointer_cast<SkillExecutionGatewayReportPausedSlot>(shared_from_this());
        done_ = ::std::make_shared<Done>(self, runtime_);
        runtime_->retain_handler(done_);
        context_.AsyncNotifyWhenDone(done_.get());
        service_->RequestReportPaused(&context_, &request_, &responder_, runtime_->server_queue(),
                                      runtime_->server_queue(), this);
    }

    void complete(bool ok) override {
        if (!answering_.load()) {
            if (!ok) {
                // The server is shutting down, so the slot stays empty.
                runtime_->release_handler(done_.get());
                runtime_->release_handler(this);
                return;
            }
            admitted_.store(runtime_->begin_server_unary());
            answering_.store(true);
            if (!runtime_->stopping())
                service_->arm_reportPaused();
            if (cancelled_.load()) {
                peer_cancelled();
                return;
            }
            if (!admitted_.load()) {
                refuse(::grpc::Status(
                    runtime_->stopping() ? ::grpc::StatusCode::CANCELLED : ::grpc::StatusCode::RESOURCE_EXHAUSTED,
                    "unary admission rejected"));
                return;
            }
            auto self = ::std::static_pointer_cast<SkillExecutionGatewayReportPausedSlot>(shared_from_this());
            if (!runtime_->post([self] { self->dispatch(); }))
                refuse(::grpc::Status(::grpc::StatusCode::UNAVAILABLE, "executor rejected request"));
            return;
        }
        responded_.store(true);
        conclude();
    }

   private:
    void dispatch() {
        if (finishing_.load())
            return;
        if (runtime_->stopping()) {
            refuse(::grpc::Status(::grpc::StatusCode::CANCELLED, "runtime stopping"));
            return;
        }
        try {
            auto arguments = decodeSkillExecutionGatewayReportPausedRequest(request_);
            if (!arguments) {
                // A request the Domain cannot represent is never answered with
                // success.
                refuse(::grpc::Status(::grpc::StatusCode::INVALID_ARGUMENT, "malformed request"));
                return;
            }
            auto self = ::std::static_pointer_cast<SkillExecutionGatewayReportPausedSlot>(shared_from_this());
            // The continuation takes the task rather than its value: a servant that
            // fails without producing one leaves a cancelled task, whose value
            // continuation would never run and whose call would then never be
            // answered.
            servant_->reportPaused(arguments->sessionId, arguments->executionId)
                .then([weak = ::std::weak_ptr<SkillExecutionGatewayReportPausedSlot>(self)](
                          ::async::task<::tl::expected<
                              void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                    ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>>
                              task) {
                    auto self = weak.lock();
                    if (!self || self->finishing_.load())
                        return;
                    try {
                        self->response_ = encodeSkillExecutionGatewayReportPausedResponse(task.get());
                        if (!self->finishing_.exchange(true))
                            self->responder_.Finish(self->response_, ::grpc::Status::OK, self.get());
                    } catch (const ::async::task_canceled&) {
                        self->refuse(::grpc::Status(::grpc::StatusCode::CANCELLED, "servant task cancelled"));
                    } catch (...) {
                        self->refuse(
                            ::grpc::Status(::grpc::StatusCode::INTERNAL, "servant task or response encoding failed"));
                    }
                });
        } catch (...) {
            refuse(::grpc::Status(::grpc::StatusCode::INTERNAL, "servant invocation failed"));
        }
    }

    void refuse(const ::grpc::Status& status) {
        if (!finishing_.exchange(true))
            responder_.FinishWithError(status, this);
    }

    void peer_cancelled() {
        // Done already proves peer termination. No new Finish is needed.
        if (!finishing_.exchange(true))
            responded_.store(true);
        conclude();
    }
    void conclude() {
        if (ended_.load() && responded_.load() && !released_.exchange(true)) {
            if (admitted_.load())
                runtime_->end_server_unary();
            runtime_->release_handler(this);
        }
    }
    class Done final : public CompletionHandler {
       public:
        Done(::std::weak_ptr<SkillExecutionGatewayReportPausedSlot> slot, ::std::shared_ptr<RemoteRuntime> runtime)
            : slot_(::std::move(slot)), runtime_(::std::move(runtime)) {
        }
        void complete(bool) override {
            if (auto slot = slot_.lock()) {
                slot->ended_.store(true);
                if (slot->context_.IsCancelled()) {
                    slot->cancelled_.store(true);
                    if (slot->answering_.load())
                        slot->peer_cancelled();
                }
                slot->conclude();
            }
            runtime_->release_handler(this);
        }

       private:
        ::std::weak_ptr<SkillExecutionGatewayReportPausedSlot> slot_;
        ::std::shared_ptr<RemoteRuntime> runtime_;
    };

    ::std::shared_ptr<SkillExecutionGatewayGrpcServantInvoker> service_;
    ::std::shared_ptr<::rosa::behavior::detail::SkillExecutionGateway> servant_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    ::std::shared_ptr<Done> done_;
    ::std::atomic<bool> answering_{false}, ended_{false}, responded_{false}, cancelled_{false}, released_{false};
    ::std::atomic<bool> finishing_{false}, admitted_{false};
    ::grpc::ServerContext context_;
    ::rosa::behavior::grpc::SkillExecutionGatewayReportPausedRequest request_;
    ::rosa::behavior::grpc::SkillExecutionGatewayReportPausedResponse response_;
    ::grpc::ServerAsyncResponseWriter<::rosa::behavior::grpc::SkillExecutionGatewayReportPausedResponse> responder_;
};

// One unary call, from the moment its slot is armed to the moment it is
// answered.
//
// The queue thread only decodes and hands the call on; the servant runs on
// the caller's executor, and the answer is encoded by the continuation of
// the Domain task, so nothing on this path waits for it.
class SkillExecutionGatewayGrpcServantInvoker::SkillExecutionGatewayReportResumeInterventionSlot final
    : public CompletionHandler {
   public:
    SkillExecutionGatewayReportResumeInterventionSlot(
        ::std::shared_ptr<SkillExecutionGatewayGrpcServantInvoker> service,
        ::std::shared_ptr<::rosa::behavior::detail::SkillExecutionGateway> servant,
        ::std::shared_ptr<RemoteRuntime> runtime)
        : service_(service), servant_(::std::move(servant)), runtime_(::std::move(runtime)), responder_(&context_) {
    }

    void arm() {
        auto self = ::std::static_pointer_cast<SkillExecutionGatewayReportResumeInterventionSlot>(shared_from_this());
        done_ = ::std::make_shared<Done>(self, runtime_);
        runtime_->retain_handler(done_);
        context_.AsyncNotifyWhenDone(done_.get());
        service_->RequestReportResumeIntervention(&context_, &request_, &responder_, runtime_->server_queue(),
                                                  runtime_->server_queue(), this);
    }

    void complete(bool ok) override {
        if (!answering_.load()) {
            if (!ok) {
                // The server is shutting down, so the slot stays empty.
                runtime_->release_handler(done_.get());
                runtime_->release_handler(this);
                return;
            }
            admitted_.store(runtime_->begin_server_unary());
            answering_.store(true);
            if (!runtime_->stopping())
                service_->arm_reportResumeIntervention();
            if (cancelled_.load()) {
                peer_cancelled();
                return;
            }
            if (!admitted_.load()) {
                refuse(::grpc::Status(
                    runtime_->stopping() ? ::grpc::StatusCode::CANCELLED : ::grpc::StatusCode::RESOURCE_EXHAUSTED,
                    "unary admission rejected"));
                return;
            }
            auto self =
                ::std::static_pointer_cast<SkillExecutionGatewayReportResumeInterventionSlot>(shared_from_this());
            if (!runtime_->post([self] { self->dispatch(); }))
                refuse(::grpc::Status(::grpc::StatusCode::UNAVAILABLE, "executor rejected request"));
            return;
        }
        responded_.store(true);
        conclude();
    }

   private:
    void dispatch() {
        if (finishing_.load())
            return;
        if (runtime_->stopping()) {
            refuse(::grpc::Status(::grpc::StatusCode::CANCELLED, "runtime stopping"));
            return;
        }
        try {
            auto arguments = decodeSkillExecutionGatewayReportResumeInterventionRequest(request_);
            if (!arguments) {
                // A request the Domain cannot represent is never answered with
                // success.
                refuse(::grpc::Status(::grpc::StatusCode::INVALID_ARGUMENT, "malformed request"));
                return;
            }
            auto self =
                ::std::static_pointer_cast<SkillExecutionGatewayReportResumeInterventionSlot>(shared_from_this());
            // The continuation takes the task rather than its value: a servant that
            // fails without producing one leaves a cancelled task, whose value
            // continuation would never run and whose call would then never be
            // answered.
            servant_->reportResumeIntervention(arguments->sessionId, arguments->executionId)
                .then([weak = ::std::weak_ptr<SkillExecutionGatewayReportResumeInterventionSlot>(self)](
                          ::async::task<::tl::expected<
                              void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                    ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>>
                              task) {
                    auto self = weak.lock();
                    if (!self || self->finishing_.load())
                        return;
                    try {
                        self->response_ = encodeSkillExecutionGatewayReportResumeInterventionResponse(task.get());
                        if (!self->finishing_.exchange(true))
                            self->responder_.Finish(self->response_, ::grpc::Status::OK, self.get());
                    } catch (const ::async::task_canceled&) {
                        self->refuse(::grpc::Status(::grpc::StatusCode::CANCELLED, "servant task cancelled"));
                    } catch (...) {
                        self->refuse(
                            ::grpc::Status(::grpc::StatusCode::INTERNAL, "servant task or response encoding failed"));
                    }
                });
        } catch (...) {
            refuse(::grpc::Status(::grpc::StatusCode::INTERNAL, "servant invocation failed"));
        }
    }

    void refuse(const ::grpc::Status& status) {
        if (!finishing_.exchange(true))
            responder_.FinishWithError(status, this);
    }

    void peer_cancelled() {
        // Done already proves peer termination. No new Finish is needed.
        if (!finishing_.exchange(true))
            responded_.store(true);
        conclude();
    }
    void conclude() {
        if (ended_.load() && responded_.load() && !released_.exchange(true)) {
            if (admitted_.load())
                runtime_->end_server_unary();
            runtime_->release_handler(this);
        }
    }
    class Done final : public CompletionHandler {
       public:
        Done(::std::weak_ptr<SkillExecutionGatewayReportResumeInterventionSlot> slot,
             ::std::shared_ptr<RemoteRuntime> runtime)
            : slot_(::std::move(slot)), runtime_(::std::move(runtime)) {
        }
        void complete(bool) override {
            if (auto slot = slot_.lock()) {
                slot->ended_.store(true);
                if (slot->context_.IsCancelled()) {
                    slot->cancelled_.store(true);
                    if (slot->answering_.load())
                        slot->peer_cancelled();
                }
                slot->conclude();
            }
            runtime_->release_handler(this);
        }

       private:
        ::std::weak_ptr<SkillExecutionGatewayReportResumeInterventionSlot> slot_;
        ::std::shared_ptr<RemoteRuntime> runtime_;
    };

    ::std::shared_ptr<SkillExecutionGatewayGrpcServantInvoker> service_;
    ::std::shared_ptr<::rosa::behavior::detail::SkillExecutionGateway> servant_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    ::std::shared_ptr<Done> done_;
    ::std::atomic<bool> answering_{false}, ended_{false}, responded_{false}, cancelled_{false}, released_{false};
    ::std::atomic<bool> finishing_{false}, admitted_{false};
    ::grpc::ServerContext context_;
    ::rosa::behavior::grpc::SkillExecutionGatewayReportResumeInterventionRequest request_;
    ::rosa::behavior::grpc::SkillExecutionGatewayReportResumeInterventionResponse response_;
    ::grpc::ServerAsyncResponseWriter<::rosa::behavior::grpc::SkillExecutionGatewayReportResumeInterventionResponse>
        responder_;
};

// One unary call, from the moment its slot is armed to the moment it is
// answered.
//
// The queue thread only decodes and hands the call on; the servant runs on
// the caller's executor, and the answer is encoded by the continuation of
// the Domain task, so nothing on this path waits for it.
class SkillExecutionGatewayGrpcServantInvoker::SkillExecutionGatewayClearResumeInterventionSlot final
    : public CompletionHandler {
   public:
    SkillExecutionGatewayClearResumeInterventionSlot(
        ::std::shared_ptr<SkillExecutionGatewayGrpcServantInvoker> service,
        ::std::shared_ptr<::rosa::behavior::detail::SkillExecutionGateway> servant,
        ::std::shared_ptr<RemoteRuntime> runtime)
        : service_(service), servant_(::std::move(servant)), runtime_(::std::move(runtime)), responder_(&context_) {
    }

    void arm() {
        auto self = ::std::static_pointer_cast<SkillExecutionGatewayClearResumeInterventionSlot>(shared_from_this());
        done_ = ::std::make_shared<Done>(self, runtime_);
        runtime_->retain_handler(done_);
        context_.AsyncNotifyWhenDone(done_.get());
        service_->RequestClearResumeIntervention(&context_, &request_, &responder_, runtime_->server_queue(),
                                                 runtime_->server_queue(), this);
    }

    void complete(bool ok) override {
        if (!answering_.load()) {
            if (!ok) {
                // The server is shutting down, so the slot stays empty.
                runtime_->release_handler(done_.get());
                runtime_->release_handler(this);
                return;
            }
            admitted_.store(runtime_->begin_server_unary());
            answering_.store(true);
            if (!runtime_->stopping())
                service_->arm_clearResumeIntervention();
            if (cancelled_.load()) {
                peer_cancelled();
                return;
            }
            if (!admitted_.load()) {
                refuse(::grpc::Status(
                    runtime_->stopping() ? ::grpc::StatusCode::CANCELLED : ::grpc::StatusCode::RESOURCE_EXHAUSTED,
                    "unary admission rejected"));
                return;
            }
            auto self =
                ::std::static_pointer_cast<SkillExecutionGatewayClearResumeInterventionSlot>(shared_from_this());
            if (!runtime_->post([self] { self->dispatch(); }))
                refuse(::grpc::Status(::grpc::StatusCode::UNAVAILABLE, "executor rejected request"));
            return;
        }
        responded_.store(true);
        conclude();
    }

   private:
    void dispatch() {
        if (finishing_.load())
            return;
        if (runtime_->stopping()) {
            refuse(::grpc::Status(::grpc::StatusCode::CANCELLED, "runtime stopping"));
            return;
        }
        try {
            auto arguments = decodeSkillExecutionGatewayClearResumeInterventionRequest(request_);
            if (!arguments) {
                // A request the Domain cannot represent is never answered with
                // success.
                refuse(::grpc::Status(::grpc::StatusCode::INVALID_ARGUMENT, "malformed request"));
                return;
            }
            auto self =
                ::std::static_pointer_cast<SkillExecutionGatewayClearResumeInterventionSlot>(shared_from_this());
            // The continuation takes the task rather than its value: a servant that
            // fails without producing one leaves a cancelled task, whose value
            // continuation would never run and whose call would then never be
            // answered.
            servant_->clearResumeIntervention(arguments->sessionId, arguments->executionId)
                .then([weak = ::std::weak_ptr<SkillExecutionGatewayClearResumeInterventionSlot>(self)](
                          ::async::task<::tl::expected<
                              void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                    ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>>
                              task) {
                    auto self = weak.lock();
                    if (!self || self->finishing_.load())
                        return;
                    try {
                        self->response_ = encodeSkillExecutionGatewayClearResumeInterventionResponse(task.get());
                        if (!self->finishing_.exchange(true))
                            self->responder_.Finish(self->response_, ::grpc::Status::OK, self.get());
                    } catch (const ::async::task_canceled&) {
                        self->refuse(::grpc::Status(::grpc::StatusCode::CANCELLED, "servant task cancelled"));
                    } catch (...) {
                        self->refuse(
                            ::grpc::Status(::grpc::StatusCode::INTERNAL, "servant task or response encoding failed"));
                    }
                });
        } catch (...) {
            refuse(::grpc::Status(::grpc::StatusCode::INTERNAL, "servant invocation failed"));
        }
    }

    void refuse(const ::grpc::Status& status) {
        if (!finishing_.exchange(true))
            responder_.FinishWithError(status, this);
    }

    void peer_cancelled() {
        // Done already proves peer termination. No new Finish is needed.
        if (!finishing_.exchange(true))
            responded_.store(true);
        conclude();
    }
    void conclude() {
        if (ended_.load() && responded_.load() && !released_.exchange(true)) {
            if (admitted_.load())
                runtime_->end_server_unary();
            runtime_->release_handler(this);
        }
    }
    class Done final : public CompletionHandler {
       public:
        Done(::std::weak_ptr<SkillExecutionGatewayClearResumeInterventionSlot> slot,
             ::std::shared_ptr<RemoteRuntime> runtime)
            : slot_(::std::move(slot)), runtime_(::std::move(runtime)) {
        }
        void complete(bool) override {
            if (auto slot = slot_.lock()) {
                slot->ended_.store(true);
                if (slot->context_.IsCancelled()) {
                    slot->cancelled_.store(true);
                    if (slot->answering_.load())
                        slot->peer_cancelled();
                }
                slot->conclude();
            }
            runtime_->release_handler(this);
        }

       private:
        ::std::weak_ptr<SkillExecutionGatewayClearResumeInterventionSlot> slot_;
        ::std::shared_ptr<RemoteRuntime> runtime_;
    };

    ::std::shared_ptr<SkillExecutionGatewayGrpcServantInvoker> service_;
    ::std::shared_ptr<::rosa::behavior::detail::SkillExecutionGateway> servant_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    ::std::shared_ptr<Done> done_;
    ::std::atomic<bool> answering_{false}, ended_{false}, responded_{false}, cancelled_{false}, released_{false};
    ::std::atomic<bool> finishing_{false}, admitted_{false};
    ::grpc::ServerContext context_;
    ::rosa::behavior::grpc::SkillExecutionGatewayClearResumeInterventionRequest request_;
    ::rosa::behavior::grpc::SkillExecutionGatewayClearResumeInterventionResponse response_;
    ::grpc::ServerAsyncResponseWriter<::rosa::behavior::grpc::SkillExecutionGatewayClearResumeInterventionResponse>
        responder_;
};

// One unary call, from the moment its slot is armed to the moment it is
// answered.
//
// The queue thread only decodes and hands the call on; the servant runs on
// the caller's executor, and the answer is encoded by the continuation of
// the Domain task, so nothing on this path waits for it.
class SkillExecutionGatewayGrpcServantInvoker::SkillExecutionGatewayReportSucceededSlot final
    : public CompletionHandler {
   public:
    SkillExecutionGatewayReportSucceededSlot(::std::shared_ptr<SkillExecutionGatewayGrpcServantInvoker> service,
                                             ::std::shared_ptr<::rosa::behavior::detail::SkillExecutionGateway> servant,
                                             ::std::shared_ptr<RemoteRuntime> runtime)
        : service_(service), servant_(::std::move(servant)), runtime_(::std::move(runtime)), responder_(&context_) {
    }

    void arm() {
        auto self = ::std::static_pointer_cast<SkillExecutionGatewayReportSucceededSlot>(shared_from_this());
        done_ = ::std::make_shared<Done>(self, runtime_);
        runtime_->retain_handler(done_);
        context_.AsyncNotifyWhenDone(done_.get());
        service_->RequestReportSucceeded(&context_, &request_, &responder_, runtime_->server_queue(),
                                         runtime_->server_queue(), this);
    }

    void complete(bool ok) override {
        if (!answering_.load()) {
            if (!ok) {
                // The server is shutting down, so the slot stays empty.
                runtime_->release_handler(done_.get());
                runtime_->release_handler(this);
                return;
            }
            admitted_.store(runtime_->begin_server_unary());
            answering_.store(true);
            if (!runtime_->stopping())
                service_->arm_reportSucceeded();
            if (cancelled_.load()) {
                peer_cancelled();
                return;
            }
            if (!admitted_.load()) {
                refuse(::grpc::Status(
                    runtime_->stopping() ? ::grpc::StatusCode::CANCELLED : ::grpc::StatusCode::RESOURCE_EXHAUSTED,
                    "unary admission rejected"));
                return;
            }
            auto self = ::std::static_pointer_cast<SkillExecutionGatewayReportSucceededSlot>(shared_from_this());
            if (!runtime_->post([self] { self->dispatch(); }))
                refuse(::grpc::Status(::grpc::StatusCode::UNAVAILABLE, "executor rejected request"));
            return;
        }
        responded_.store(true);
        conclude();
    }

   private:
    void dispatch() {
        if (finishing_.load())
            return;
        if (runtime_->stopping()) {
            refuse(::grpc::Status(::grpc::StatusCode::CANCELLED, "runtime stopping"));
            return;
        }
        try {
            auto arguments = decodeSkillExecutionGatewayReportSucceededRequest(request_);
            if (!arguments) {
                // A request the Domain cannot represent is never answered with
                // success.
                refuse(::grpc::Status(::grpc::StatusCode::INVALID_ARGUMENT, "malformed request"));
                return;
            }
            auto self = ::std::static_pointer_cast<SkillExecutionGatewayReportSucceededSlot>(shared_from_this());
            // The continuation takes the task rather than its value: a servant that
            // fails without producing one leaves a cancelled task, whose value
            // continuation would never run and whose call would then never be
            // answered.
            servant_->reportSucceeded(arguments->sessionId, arguments->executionId, arguments->result)
                .then([weak = ::std::weak_ptr<SkillExecutionGatewayReportSucceededSlot>(self)](
                          ::async::task<::tl::expected<
                              void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                    ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>>
                              task) {
                    auto self = weak.lock();
                    if (!self || self->finishing_.load())
                        return;
                    try {
                        self->response_ = encodeSkillExecutionGatewayReportSucceededResponse(task.get());
                        if (!self->finishing_.exchange(true))
                            self->responder_.Finish(self->response_, ::grpc::Status::OK, self.get());
                    } catch (const ::async::task_canceled&) {
                        self->refuse(::grpc::Status(::grpc::StatusCode::CANCELLED, "servant task cancelled"));
                    } catch (...) {
                        self->refuse(
                            ::grpc::Status(::grpc::StatusCode::INTERNAL, "servant task or response encoding failed"));
                    }
                });
        } catch (...) {
            refuse(::grpc::Status(::grpc::StatusCode::INTERNAL, "servant invocation failed"));
        }
    }

    void refuse(const ::grpc::Status& status) {
        if (!finishing_.exchange(true))
            responder_.FinishWithError(status, this);
    }

    void peer_cancelled() {
        // Done already proves peer termination. No new Finish is needed.
        if (!finishing_.exchange(true))
            responded_.store(true);
        conclude();
    }
    void conclude() {
        if (ended_.load() && responded_.load() && !released_.exchange(true)) {
            if (admitted_.load())
                runtime_->end_server_unary();
            runtime_->release_handler(this);
        }
    }
    class Done final : public CompletionHandler {
       public:
        Done(::std::weak_ptr<SkillExecutionGatewayReportSucceededSlot> slot, ::std::shared_ptr<RemoteRuntime> runtime)
            : slot_(::std::move(slot)), runtime_(::std::move(runtime)) {
        }
        void complete(bool) override {
            if (auto slot = slot_.lock()) {
                slot->ended_.store(true);
                if (slot->context_.IsCancelled()) {
                    slot->cancelled_.store(true);
                    if (slot->answering_.load())
                        slot->peer_cancelled();
                }
                slot->conclude();
            }
            runtime_->release_handler(this);
        }

       private:
        ::std::weak_ptr<SkillExecutionGatewayReportSucceededSlot> slot_;
        ::std::shared_ptr<RemoteRuntime> runtime_;
    };

    ::std::shared_ptr<SkillExecutionGatewayGrpcServantInvoker> service_;
    ::std::shared_ptr<::rosa::behavior::detail::SkillExecutionGateway> servant_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    ::std::shared_ptr<Done> done_;
    ::std::atomic<bool> answering_{false}, ended_{false}, responded_{false}, cancelled_{false}, released_{false};
    ::std::atomic<bool> finishing_{false}, admitted_{false};
    ::grpc::ServerContext context_;
    ::rosa::behavior::grpc::SkillExecutionGatewayReportSucceededRequest request_;
    ::rosa::behavior::grpc::SkillExecutionGatewayReportSucceededResponse response_;
    ::grpc::ServerAsyncResponseWriter<::rosa::behavior::grpc::SkillExecutionGatewayReportSucceededResponse> responder_;
};

// One unary call, from the moment its slot is armed to the moment it is
// answered.
//
// The queue thread only decodes and hands the call on; the servant runs on
// the caller's executor, and the answer is encoded by the continuation of
// the Domain task, so nothing on this path waits for it.
class SkillExecutionGatewayGrpcServantInvoker::SkillExecutionGatewayReportFailedSlot final : public CompletionHandler {
   public:
    SkillExecutionGatewayReportFailedSlot(::std::shared_ptr<SkillExecutionGatewayGrpcServantInvoker> service,
                                          ::std::shared_ptr<::rosa::behavior::detail::SkillExecutionGateway> servant,
                                          ::std::shared_ptr<RemoteRuntime> runtime)
        : service_(service), servant_(::std::move(servant)), runtime_(::std::move(runtime)), responder_(&context_) {
    }

    void arm() {
        auto self = ::std::static_pointer_cast<SkillExecutionGatewayReportFailedSlot>(shared_from_this());
        done_ = ::std::make_shared<Done>(self, runtime_);
        runtime_->retain_handler(done_);
        context_.AsyncNotifyWhenDone(done_.get());
        service_->RequestReportFailed(&context_, &request_, &responder_, runtime_->server_queue(),
                                      runtime_->server_queue(), this);
    }

    void complete(bool ok) override {
        if (!answering_.load()) {
            if (!ok) {
                // The server is shutting down, so the slot stays empty.
                runtime_->release_handler(done_.get());
                runtime_->release_handler(this);
                return;
            }
            admitted_.store(runtime_->begin_server_unary());
            answering_.store(true);
            if (!runtime_->stopping())
                service_->arm_reportFailed();
            if (cancelled_.load()) {
                peer_cancelled();
                return;
            }
            if (!admitted_.load()) {
                refuse(::grpc::Status(
                    runtime_->stopping() ? ::grpc::StatusCode::CANCELLED : ::grpc::StatusCode::RESOURCE_EXHAUSTED,
                    "unary admission rejected"));
                return;
            }
            auto self = ::std::static_pointer_cast<SkillExecutionGatewayReportFailedSlot>(shared_from_this());
            if (!runtime_->post([self] { self->dispatch(); }))
                refuse(::grpc::Status(::grpc::StatusCode::UNAVAILABLE, "executor rejected request"));
            return;
        }
        responded_.store(true);
        conclude();
    }

   private:
    void dispatch() {
        if (finishing_.load())
            return;
        if (runtime_->stopping()) {
            refuse(::grpc::Status(::grpc::StatusCode::CANCELLED, "runtime stopping"));
            return;
        }
        try {
            auto arguments = decodeSkillExecutionGatewayReportFailedRequest(request_);
            if (!arguments) {
                // A request the Domain cannot represent is never answered with
                // success.
                refuse(::grpc::Status(::grpc::StatusCode::INVALID_ARGUMENT, "malformed request"));
                return;
            }
            auto self = ::std::static_pointer_cast<SkillExecutionGatewayReportFailedSlot>(shared_from_this());
            // The continuation takes the task rather than its value: a servant that
            // fails without producing one leaves a cancelled task, whose value
            // continuation would never run and whose call would then never be
            // answered.
            servant_->reportFailed(arguments->sessionId, arguments->executionId, arguments->failure)
                .then([weak = ::std::weak_ptr<SkillExecutionGatewayReportFailedSlot>(self)](
                          ::async::task<::tl::expected<
                              void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                    ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>>
                              task) {
                    auto self = weak.lock();
                    if (!self || self->finishing_.load())
                        return;
                    try {
                        self->response_ = encodeSkillExecutionGatewayReportFailedResponse(task.get());
                        if (!self->finishing_.exchange(true))
                            self->responder_.Finish(self->response_, ::grpc::Status::OK, self.get());
                    } catch (const ::async::task_canceled&) {
                        self->refuse(::grpc::Status(::grpc::StatusCode::CANCELLED, "servant task cancelled"));
                    } catch (...) {
                        self->refuse(
                            ::grpc::Status(::grpc::StatusCode::INTERNAL, "servant task or response encoding failed"));
                    }
                });
        } catch (...) {
            refuse(::grpc::Status(::grpc::StatusCode::INTERNAL, "servant invocation failed"));
        }
    }

    void refuse(const ::grpc::Status& status) {
        if (!finishing_.exchange(true))
            responder_.FinishWithError(status, this);
    }

    void peer_cancelled() {
        // Done already proves peer termination. No new Finish is needed.
        if (!finishing_.exchange(true))
            responded_.store(true);
        conclude();
    }
    void conclude() {
        if (ended_.load() && responded_.load() && !released_.exchange(true)) {
            if (admitted_.load())
                runtime_->end_server_unary();
            runtime_->release_handler(this);
        }
    }
    class Done final : public CompletionHandler {
       public:
        Done(::std::weak_ptr<SkillExecutionGatewayReportFailedSlot> slot, ::std::shared_ptr<RemoteRuntime> runtime)
            : slot_(::std::move(slot)), runtime_(::std::move(runtime)) {
        }
        void complete(bool) override {
            if (auto slot = slot_.lock()) {
                slot->ended_.store(true);
                if (slot->context_.IsCancelled()) {
                    slot->cancelled_.store(true);
                    if (slot->answering_.load())
                        slot->peer_cancelled();
                }
                slot->conclude();
            }
            runtime_->release_handler(this);
        }

       private:
        ::std::weak_ptr<SkillExecutionGatewayReportFailedSlot> slot_;
        ::std::shared_ptr<RemoteRuntime> runtime_;
    };

    ::std::shared_ptr<SkillExecutionGatewayGrpcServantInvoker> service_;
    ::std::shared_ptr<::rosa::behavior::detail::SkillExecutionGateway> servant_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    ::std::shared_ptr<Done> done_;
    ::std::atomic<bool> answering_{false}, ended_{false}, responded_{false}, cancelled_{false}, released_{false};
    ::std::atomic<bool> finishing_{false}, admitted_{false};
    ::grpc::ServerContext context_;
    ::rosa::behavior::grpc::SkillExecutionGatewayReportFailedRequest request_;
    ::rosa::behavior::grpc::SkillExecutionGatewayReportFailedResponse response_;
    ::grpc::ServerAsyncResponseWriter<::rosa::behavior::grpc::SkillExecutionGatewayReportFailedResponse> responder_;
};

// One unary call, from the moment its slot is armed to the moment it is
// answered.
//
// The queue thread only decodes and hands the call on; the servant runs on
// the caller's executor, and the answer is encoded by the continuation of
// the Domain task, so nothing on this path waits for it.
class SkillExecutionGatewayGrpcServantInvoker::SkillExecutionGatewayReportStoppedSlot final : public CompletionHandler {
   public:
    SkillExecutionGatewayReportStoppedSlot(::std::shared_ptr<SkillExecutionGatewayGrpcServantInvoker> service,
                                           ::std::shared_ptr<::rosa::behavior::detail::SkillExecutionGateway> servant,
                                           ::std::shared_ptr<RemoteRuntime> runtime)
        : service_(service), servant_(::std::move(servant)), runtime_(::std::move(runtime)), responder_(&context_) {
    }

    void arm() {
        auto self = ::std::static_pointer_cast<SkillExecutionGatewayReportStoppedSlot>(shared_from_this());
        done_ = ::std::make_shared<Done>(self, runtime_);
        runtime_->retain_handler(done_);
        context_.AsyncNotifyWhenDone(done_.get());
        service_->RequestReportStopped(&context_, &request_, &responder_, runtime_->server_queue(),
                                       runtime_->server_queue(), this);
    }

    void complete(bool ok) override {
        if (!answering_.load()) {
            if (!ok) {
                // The server is shutting down, so the slot stays empty.
                runtime_->release_handler(done_.get());
                runtime_->release_handler(this);
                return;
            }
            admitted_.store(runtime_->begin_server_unary());
            answering_.store(true);
            if (!runtime_->stopping())
                service_->arm_reportStopped();
            if (cancelled_.load()) {
                peer_cancelled();
                return;
            }
            if (!admitted_.load()) {
                refuse(::grpc::Status(
                    runtime_->stopping() ? ::grpc::StatusCode::CANCELLED : ::grpc::StatusCode::RESOURCE_EXHAUSTED,
                    "unary admission rejected"));
                return;
            }
            auto self = ::std::static_pointer_cast<SkillExecutionGatewayReportStoppedSlot>(shared_from_this());
            if (!runtime_->post([self] { self->dispatch(); }))
                refuse(::grpc::Status(::grpc::StatusCode::UNAVAILABLE, "executor rejected request"));
            return;
        }
        responded_.store(true);
        conclude();
    }

   private:
    void dispatch() {
        if (finishing_.load())
            return;
        if (runtime_->stopping()) {
            refuse(::grpc::Status(::grpc::StatusCode::CANCELLED, "runtime stopping"));
            return;
        }
        try {
            auto arguments = decodeSkillExecutionGatewayReportStoppedRequest(request_);
            if (!arguments) {
                // A request the Domain cannot represent is never answered with
                // success.
                refuse(::grpc::Status(::grpc::StatusCode::INVALID_ARGUMENT, "malformed request"));
                return;
            }
            auto self = ::std::static_pointer_cast<SkillExecutionGatewayReportStoppedSlot>(shared_from_this());
            // The continuation takes the task rather than its value: a servant that
            // fails without producing one leaves a cancelled task, whose value
            // continuation would never run and whose call would then never be
            // answered.
            servant_->reportStopped(arguments->sessionId, arguments->executionId)
                .then([weak = ::std::weak_ptr<SkillExecutionGatewayReportStoppedSlot>(self)](
                          ::async::task<::tl::expected<
                              void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                    ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>>
                              task) {
                    auto self = weak.lock();
                    if (!self || self->finishing_.load())
                        return;
                    try {
                        self->response_ = encodeSkillExecutionGatewayReportStoppedResponse(task.get());
                        if (!self->finishing_.exchange(true))
                            self->responder_.Finish(self->response_, ::grpc::Status::OK, self.get());
                    } catch (const ::async::task_canceled&) {
                        self->refuse(::grpc::Status(::grpc::StatusCode::CANCELLED, "servant task cancelled"));
                    } catch (...) {
                        self->refuse(
                            ::grpc::Status(::grpc::StatusCode::INTERNAL, "servant task or response encoding failed"));
                    }
                });
        } catch (...) {
            refuse(::grpc::Status(::grpc::StatusCode::INTERNAL, "servant invocation failed"));
        }
    }

    void refuse(const ::grpc::Status& status) {
        if (!finishing_.exchange(true))
            responder_.FinishWithError(status, this);
    }

    void peer_cancelled() {
        // Done already proves peer termination. No new Finish is needed.
        if (!finishing_.exchange(true))
            responded_.store(true);
        conclude();
    }
    void conclude() {
        if (ended_.load() && responded_.load() && !released_.exchange(true)) {
            if (admitted_.load())
                runtime_->end_server_unary();
            runtime_->release_handler(this);
        }
    }
    class Done final : public CompletionHandler {
       public:
        Done(::std::weak_ptr<SkillExecutionGatewayReportStoppedSlot> slot, ::std::shared_ptr<RemoteRuntime> runtime)
            : slot_(::std::move(slot)), runtime_(::std::move(runtime)) {
        }
        void complete(bool) override {
            if (auto slot = slot_.lock()) {
                slot->ended_.store(true);
                if (slot->context_.IsCancelled()) {
                    slot->cancelled_.store(true);
                    if (slot->answering_.load())
                        slot->peer_cancelled();
                }
                slot->conclude();
            }
            runtime_->release_handler(this);
        }

       private:
        ::std::weak_ptr<SkillExecutionGatewayReportStoppedSlot> slot_;
        ::std::shared_ptr<RemoteRuntime> runtime_;
    };

    ::std::shared_ptr<SkillExecutionGatewayGrpcServantInvoker> service_;
    ::std::shared_ptr<::rosa::behavior::detail::SkillExecutionGateway> servant_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    ::std::shared_ptr<Done> done_;
    ::std::atomic<bool> answering_{false}, ended_{false}, responded_{false}, cancelled_{false}, released_{false};
    ::std::atomic<bool> finishing_{false}, admitted_{false};
    ::grpc::ServerContext context_;
    ::rosa::behavior::grpc::SkillExecutionGatewayReportStoppedRequest request_;
    ::rosa::behavior::grpc::SkillExecutionGatewayReportStoppedResponse response_;
    ::grpc::ServerAsyncResponseWriter<::rosa::behavior::grpc::SkillExecutionGatewayReportStoppedResponse> responder_;
};

// One unary call, from the moment its slot is armed to the moment it is
// answered.
//
// The queue thread only decodes and hands the call on; the servant runs on
// the caller's executor, and the answer is encoded by the continuation of
// the Domain task, so nothing on this path waits for it.
class SkillExecutionGatewayGrpcServantInvoker::SkillExecutionGatewayStartChildSlot final : public CompletionHandler {
   public:
    SkillExecutionGatewayStartChildSlot(::std::shared_ptr<SkillExecutionGatewayGrpcServantInvoker> service,
                                        ::std::shared_ptr<::rosa::behavior::detail::SkillExecutionGateway> servant,
                                        ::std::shared_ptr<RemoteRuntime> runtime)
        : service_(service), servant_(::std::move(servant)), runtime_(::std::move(runtime)), responder_(&context_) {
    }

    void arm() {
        auto self = ::std::static_pointer_cast<SkillExecutionGatewayStartChildSlot>(shared_from_this());
        done_ = ::std::make_shared<Done>(self, runtime_);
        runtime_->retain_handler(done_);
        context_.AsyncNotifyWhenDone(done_.get());
        service_->RequestStartChild(&context_, &request_, &responder_, runtime_->server_queue(),
                                    runtime_->server_queue(), this);
    }

    void complete(bool ok) override {
        if (!answering_.load()) {
            if (!ok) {
                // The server is shutting down, so the slot stays empty.
                runtime_->release_handler(done_.get());
                runtime_->release_handler(this);
                return;
            }
            admitted_.store(runtime_->begin_server_unary());
            answering_.store(true);
            if (!runtime_->stopping())
                service_->arm_startChild();
            if (cancelled_.load()) {
                peer_cancelled();
                return;
            }
            if (!admitted_.load()) {
                refuse(::grpc::Status(
                    runtime_->stopping() ? ::grpc::StatusCode::CANCELLED : ::grpc::StatusCode::RESOURCE_EXHAUSTED,
                    "unary admission rejected"));
                return;
            }
            auto self = ::std::static_pointer_cast<SkillExecutionGatewayStartChildSlot>(shared_from_this());
            if (!runtime_->post([self] { self->dispatch(); }))
                refuse(::grpc::Status(::grpc::StatusCode::UNAVAILABLE, "executor rejected request"));
            return;
        }
        responded_.store(true);
        conclude();
    }

   private:
    void dispatch() {
        if (finishing_.load())
            return;
        if (runtime_->stopping()) {
            refuse(::grpc::Status(::grpc::StatusCode::CANCELLED, "runtime stopping"));
            return;
        }
        try {
            auto arguments = decodeSkillExecutionGatewayStartChildRequest(request_);
            if (!arguments) {
                // A request the Domain cannot represent is never answered with
                // success.
                refuse(::grpc::Status(::grpc::StatusCode::INVALID_ARGUMENT, "malformed request"));
                return;
            }
            auto self = ::std::static_pointer_cast<SkillExecutionGatewayStartChildSlot>(shared_from_this());
            // The continuation takes the task rather than its value: a servant that
            // fails without producing one leaves a cancelled task, whose value
            // continuation would never run and whose call would then never be
            // answered.
            servant_
                ->startChild(arguments->sessionId, arguments->parentExecutionId, arguments->skillRef,
                             arguments->instruction)
                .then([weak = ::std::weak_ptr<SkillExecutionGatewayStartChildSlot>(self)](
                          ::async::task<::tl::expected<
                              ::rosa::behavior::SkillExecution,
                              ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                              ::rosa::behavior::StartChildSkillError, ::rosa::TransportError>>>
                              task) {
                    auto self = weak.lock();
                    if (!self || self->finishing_.load())
                        return;
                    try {
                        self->response_ = encodeSkillExecutionGatewayStartChildResponse(task.get());
                        if (!self->finishing_.exchange(true))
                            self->responder_.Finish(self->response_, ::grpc::Status::OK, self.get());
                    } catch (const ::async::task_canceled&) {
                        self->refuse(::grpc::Status(::grpc::StatusCode::CANCELLED, "servant task cancelled"));
                    } catch (...) {
                        self->refuse(
                            ::grpc::Status(::grpc::StatusCode::INTERNAL, "servant task or response encoding failed"));
                    }
                });
        } catch (...) {
            refuse(::grpc::Status(::grpc::StatusCode::INTERNAL, "servant invocation failed"));
        }
    }

    void refuse(const ::grpc::Status& status) {
        if (!finishing_.exchange(true))
            responder_.FinishWithError(status, this);
    }

    void peer_cancelled() {
        // Done already proves peer termination. No new Finish is needed.
        if (!finishing_.exchange(true))
            responded_.store(true);
        conclude();
    }
    void conclude() {
        if (ended_.load() && responded_.load() && !released_.exchange(true)) {
            if (admitted_.load())
                runtime_->end_server_unary();
            runtime_->release_handler(this);
        }
    }
    class Done final : public CompletionHandler {
       public:
        Done(::std::weak_ptr<SkillExecutionGatewayStartChildSlot> slot, ::std::shared_ptr<RemoteRuntime> runtime)
            : slot_(::std::move(slot)), runtime_(::std::move(runtime)) {
        }
        void complete(bool) override {
            if (auto slot = slot_.lock()) {
                slot->ended_.store(true);
                if (slot->context_.IsCancelled()) {
                    slot->cancelled_.store(true);
                    if (slot->answering_.load())
                        slot->peer_cancelled();
                }
                slot->conclude();
            }
            runtime_->release_handler(this);
        }

       private:
        ::std::weak_ptr<SkillExecutionGatewayStartChildSlot> slot_;
        ::std::shared_ptr<RemoteRuntime> runtime_;
    };

    ::std::shared_ptr<SkillExecutionGatewayGrpcServantInvoker> service_;
    ::std::shared_ptr<::rosa::behavior::detail::SkillExecutionGateway> servant_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    ::std::shared_ptr<Done> done_;
    ::std::atomic<bool> answering_{false}, ended_{false}, responded_{false}, cancelled_{false}, released_{false};
    ::std::atomic<bool> finishing_{false}, admitted_{false};
    ::grpc::ServerContext context_;
    ::rosa::behavior::grpc::SkillExecutionGatewayStartChildRequest request_;
    ::rosa::behavior::grpc::SkillExecutionGatewayStartChildResponse response_;
    ::grpc::ServerAsyncResponseWriter<::rosa::behavior::grpc::SkillExecutionGatewayStartChildResponse> responder_;
};

// One unary call, from the moment its slot is armed to the moment it is
// answered.
//
// The queue thread only decodes and hands the call on; the servant runs on
// the caller's executor, and the answer is encoded by the continuation of
// the Domain task, so nothing on this path waits for it.
class SkillExecutionGatewayGrpcServantInvoker::SkillExecutionGatewayPauseChildSlot final : public CompletionHandler {
   public:
    SkillExecutionGatewayPauseChildSlot(::std::shared_ptr<SkillExecutionGatewayGrpcServantInvoker> service,
                                        ::std::shared_ptr<::rosa::behavior::detail::SkillExecutionGateway> servant,
                                        ::std::shared_ptr<RemoteRuntime> runtime)
        : service_(service), servant_(::std::move(servant)), runtime_(::std::move(runtime)), responder_(&context_) {
    }

    void arm() {
        auto self = ::std::static_pointer_cast<SkillExecutionGatewayPauseChildSlot>(shared_from_this());
        done_ = ::std::make_shared<Done>(self, runtime_);
        runtime_->retain_handler(done_);
        context_.AsyncNotifyWhenDone(done_.get());
        service_->RequestPauseChild(&context_, &request_, &responder_, runtime_->server_queue(),
                                    runtime_->server_queue(), this);
    }

    void complete(bool ok) override {
        if (!answering_.load()) {
            if (!ok) {
                // The server is shutting down, so the slot stays empty.
                runtime_->release_handler(done_.get());
                runtime_->release_handler(this);
                return;
            }
            admitted_.store(runtime_->begin_server_unary());
            answering_.store(true);
            if (!runtime_->stopping())
                service_->arm_pauseChild();
            if (cancelled_.load()) {
                peer_cancelled();
                return;
            }
            if (!admitted_.load()) {
                refuse(::grpc::Status(
                    runtime_->stopping() ? ::grpc::StatusCode::CANCELLED : ::grpc::StatusCode::RESOURCE_EXHAUSTED,
                    "unary admission rejected"));
                return;
            }
            auto self = ::std::static_pointer_cast<SkillExecutionGatewayPauseChildSlot>(shared_from_this());
            if (!runtime_->post([self] { self->dispatch(); }))
                refuse(::grpc::Status(::grpc::StatusCode::UNAVAILABLE, "executor rejected request"));
            return;
        }
        responded_.store(true);
        conclude();
    }

   private:
    void dispatch() {
        if (finishing_.load())
            return;
        if (runtime_->stopping()) {
            refuse(::grpc::Status(::grpc::StatusCode::CANCELLED, "runtime stopping"));
            return;
        }
        try {
            auto arguments = decodeSkillExecutionGatewayPauseChildRequest(request_);
            if (!arguments) {
                // A request the Domain cannot represent is never answered with
                // success.
                refuse(::grpc::Status(::grpc::StatusCode::INVALID_ARGUMENT, "malformed request"));
                return;
            }
            auto self = ::std::static_pointer_cast<SkillExecutionGatewayPauseChildSlot>(shared_from_this());
            // The continuation takes the task rather than its value: a servant that
            // fails without producing one leaves a cancelled task, whose value
            // continuation would never run and whose call would then never be
            // answered.
            servant_->pauseChild(arguments->sessionId, arguments->parentExecutionId, arguments->childExecutionId)
                .then([weak = ::std::weak_ptr<SkillExecutionGatewayPauseChildSlot>(self)](
                          ::async::task<
                              ::tl::expected<void, ::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError,
                                                                   ::rosa::behavior::detail::SkillHostSessionError,
                                                                   ::rosa::TransportError>>>
                              task) {
                    auto self = weak.lock();
                    if (!self || self->finishing_.load())
                        return;
                    try {
                        self->response_ = encodeSkillExecutionGatewayPauseChildResponse(task.get());
                        if (!self->finishing_.exchange(true))
                            self->responder_.Finish(self->response_, ::grpc::Status::OK, self.get());
                    } catch (const ::async::task_canceled&) {
                        self->refuse(::grpc::Status(::grpc::StatusCode::CANCELLED, "servant task cancelled"));
                    } catch (...) {
                        self->refuse(
                            ::grpc::Status(::grpc::StatusCode::INTERNAL, "servant task or response encoding failed"));
                    }
                });
        } catch (...) {
            refuse(::grpc::Status(::grpc::StatusCode::INTERNAL, "servant invocation failed"));
        }
    }

    void refuse(const ::grpc::Status& status) {
        if (!finishing_.exchange(true))
            responder_.FinishWithError(status, this);
    }

    void peer_cancelled() {
        // Done already proves peer termination. No new Finish is needed.
        if (!finishing_.exchange(true))
            responded_.store(true);
        conclude();
    }
    void conclude() {
        if (ended_.load() && responded_.load() && !released_.exchange(true)) {
            if (admitted_.load())
                runtime_->end_server_unary();
            runtime_->release_handler(this);
        }
    }
    class Done final : public CompletionHandler {
       public:
        Done(::std::weak_ptr<SkillExecutionGatewayPauseChildSlot> slot, ::std::shared_ptr<RemoteRuntime> runtime)
            : slot_(::std::move(slot)), runtime_(::std::move(runtime)) {
        }
        void complete(bool) override {
            if (auto slot = slot_.lock()) {
                slot->ended_.store(true);
                if (slot->context_.IsCancelled()) {
                    slot->cancelled_.store(true);
                    if (slot->answering_.load())
                        slot->peer_cancelled();
                }
                slot->conclude();
            }
            runtime_->release_handler(this);
        }

       private:
        ::std::weak_ptr<SkillExecutionGatewayPauseChildSlot> slot_;
        ::std::shared_ptr<RemoteRuntime> runtime_;
    };

    ::std::shared_ptr<SkillExecutionGatewayGrpcServantInvoker> service_;
    ::std::shared_ptr<::rosa::behavior::detail::SkillExecutionGateway> servant_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    ::std::shared_ptr<Done> done_;
    ::std::atomic<bool> answering_{false}, ended_{false}, responded_{false}, cancelled_{false}, released_{false};
    ::std::atomic<bool> finishing_{false}, admitted_{false};
    ::grpc::ServerContext context_;
    ::rosa::behavior::grpc::SkillExecutionGatewayPauseChildRequest request_;
    ::rosa::behavior::grpc::SkillExecutionGatewayPauseChildResponse response_;
    ::grpc::ServerAsyncResponseWriter<::rosa::behavior::grpc::SkillExecutionGatewayPauseChildResponse> responder_;
};

// One unary call, from the moment its slot is armed to the moment it is
// answered.
//
// The queue thread only decodes and hands the call on; the servant runs on
// the caller's executor, and the answer is encoded by the continuation of
// the Domain task, so nothing on this path waits for it.
class SkillExecutionGatewayGrpcServantInvoker::SkillExecutionGatewayResumeChildSlot final : public CompletionHandler {
   public:
    SkillExecutionGatewayResumeChildSlot(::std::shared_ptr<SkillExecutionGatewayGrpcServantInvoker> service,
                                         ::std::shared_ptr<::rosa::behavior::detail::SkillExecutionGateway> servant,
                                         ::std::shared_ptr<RemoteRuntime> runtime)
        : service_(service), servant_(::std::move(servant)), runtime_(::std::move(runtime)), responder_(&context_) {
    }

    void arm() {
        auto self = ::std::static_pointer_cast<SkillExecutionGatewayResumeChildSlot>(shared_from_this());
        done_ = ::std::make_shared<Done>(self, runtime_);
        runtime_->retain_handler(done_);
        context_.AsyncNotifyWhenDone(done_.get());
        service_->RequestResumeChild(&context_, &request_, &responder_, runtime_->server_queue(),
                                     runtime_->server_queue(), this);
    }

    void complete(bool ok) override {
        if (!answering_.load()) {
            if (!ok) {
                // The server is shutting down, so the slot stays empty.
                runtime_->release_handler(done_.get());
                runtime_->release_handler(this);
                return;
            }
            admitted_.store(runtime_->begin_server_unary());
            answering_.store(true);
            if (!runtime_->stopping())
                service_->arm_resumeChild();
            if (cancelled_.load()) {
                peer_cancelled();
                return;
            }
            if (!admitted_.load()) {
                refuse(::grpc::Status(
                    runtime_->stopping() ? ::grpc::StatusCode::CANCELLED : ::grpc::StatusCode::RESOURCE_EXHAUSTED,
                    "unary admission rejected"));
                return;
            }
            auto self = ::std::static_pointer_cast<SkillExecutionGatewayResumeChildSlot>(shared_from_this());
            if (!runtime_->post([self] { self->dispatch(); }))
                refuse(::grpc::Status(::grpc::StatusCode::UNAVAILABLE, "executor rejected request"));
            return;
        }
        responded_.store(true);
        conclude();
    }

   private:
    void dispatch() {
        if (finishing_.load())
            return;
        if (runtime_->stopping()) {
            refuse(::grpc::Status(::grpc::StatusCode::CANCELLED, "runtime stopping"));
            return;
        }
        try {
            auto arguments = decodeSkillExecutionGatewayResumeChildRequest(request_);
            if (!arguments) {
                // A request the Domain cannot represent is never answered with
                // success.
                refuse(::grpc::Status(::grpc::StatusCode::INVALID_ARGUMENT, "malformed request"));
                return;
            }
            auto self = ::std::static_pointer_cast<SkillExecutionGatewayResumeChildSlot>(shared_from_this());
            // The continuation takes the task rather than its value: a servant that
            // fails without producing one leaves a cancelled task, whose value
            // continuation would never run and whose call would then never be
            // answered.
            servant_->resumeChild(arguments->sessionId, arguments->parentExecutionId, arguments->childExecutionId)
                .then([weak = ::std::weak_ptr<SkillExecutionGatewayResumeChildSlot>(self)](
                          ::async::task<
                              ::tl::expected<void, ::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError,
                                                                   ::rosa::behavior::detail::SkillHostSessionError,
                                                                   ::rosa::TransportError>>>
                              task) {
                    auto self = weak.lock();
                    if (!self || self->finishing_.load())
                        return;
                    try {
                        self->response_ = encodeSkillExecutionGatewayResumeChildResponse(task.get());
                        if (!self->finishing_.exchange(true))
                            self->responder_.Finish(self->response_, ::grpc::Status::OK, self.get());
                    } catch (const ::async::task_canceled&) {
                        self->refuse(::grpc::Status(::grpc::StatusCode::CANCELLED, "servant task cancelled"));
                    } catch (...) {
                        self->refuse(
                            ::grpc::Status(::grpc::StatusCode::INTERNAL, "servant task or response encoding failed"));
                    }
                });
        } catch (...) {
            refuse(::grpc::Status(::grpc::StatusCode::INTERNAL, "servant invocation failed"));
        }
    }

    void refuse(const ::grpc::Status& status) {
        if (!finishing_.exchange(true))
            responder_.FinishWithError(status, this);
    }

    void peer_cancelled() {
        // Done already proves peer termination. No new Finish is needed.
        if (!finishing_.exchange(true))
            responded_.store(true);
        conclude();
    }
    void conclude() {
        if (ended_.load() && responded_.load() && !released_.exchange(true)) {
            if (admitted_.load())
                runtime_->end_server_unary();
            runtime_->release_handler(this);
        }
    }
    class Done final : public CompletionHandler {
       public:
        Done(::std::weak_ptr<SkillExecutionGatewayResumeChildSlot> slot, ::std::shared_ptr<RemoteRuntime> runtime)
            : slot_(::std::move(slot)), runtime_(::std::move(runtime)) {
        }
        void complete(bool) override {
            if (auto slot = slot_.lock()) {
                slot->ended_.store(true);
                if (slot->context_.IsCancelled()) {
                    slot->cancelled_.store(true);
                    if (slot->answering_.load())
                        slot->peer_cancelled();
                }
                slot->conclude();
            }
            runtime_->release_handler(this);
        }

       private:
        ::std::weak_ptr<SkillExecutionGatewayResumeChildSlot> slot_;
        ::std::shared_ptr<RemoteRuntime> runtime_;
    };

    ::std::shared_ptr<SkillExecutionGatewayGrpcServantInvoker> service_;
    ::std::shared_ptr<::rosa::behavior::detail::SkillExecutionGateway> servant_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    ::std::shared_ptr<Done> done_;
    ::std::atomic<bool> answering_{false}, ended_{false}, responded_{false}, cancelled_{false}, released_{false};
    ::std::atomic<bool> finishing_{false}, admitted_{false};
    ::grpc::ServerContext context_;
    ::rosa::behavior::grpc::SkillExecutionGatewayResumeChildRequest request_;
    ::rosa::behavior::grpc::SkillExecutionGatewayResumeChildResponse response_;
    ::grpc::ServerAsyncResponseWriter<::rosa::behavior::grpc::SkillExecutionGatewayResumeChildResponse> responder_;
};

// One unary call, from the moment its slot is armed to the moment it is
// answered.
//
// The queue thread only decodes and hands the call on; the servant runs on
// the caller's executor, and the answer is encoded by the continuation of
// the Domain task, so nothing on this path waits for it.
class SkillExecutionGatewayGrpcServantInvoker::SkillExecutionGatewayStopChildSlot final : public CompletionHandler {
   public:
    SkillExecutionGatewayStopChildSlot(::std::shared_ptr<SkillExecutionGatewayGrpcServantInvoker> service,
                                       ::std::shared_ptr<::rosa::behavior::detail::SkillExecutionGateway> servant,
                                       ::std::shared_ptr<RemoteRuntime> runtime)
        : service_(service), servant_(::std::move(servant)), runtime_(::std::move(runtime)), responder_(&context_) {
    }

    void arm() {
        auto self = ::std::static_pointer_cast<SkillExecutionGatewayStopChildSlot>(shared_from_this());
        done_ = ::std::make_shared<Done>(self, runtime_);
        runtime_->retain_handler(done_);
        context_.AsyncNotifyWhenDone(done_.get());
        service_->RequestStopChild(&context_, &request_, &responder_, runtime_->server_queue(),
                                   runtime_->server_queue(), this);
    }

    void complete(bool ok) override {
        if (!answering_.load()) {
            if (!ok) {
                // The server is shutting down, so the slot stays empty.
                runtime_->release_handler(done_.get());
                runtime_->release_handler(this);
                return;
            }
            admitted_.store(runtime_->begin_server_unary());
            answering_.store(true);
            if (!runtime_->stopping())
                service_->arm_stopChild();
            if (cancelled_.load()) {
                peer_cancelled();
                return;
            }
            if (!admitted_.load()) {
                refuse(::grpc::Status(
                    runtime_->stopping() ? ::grpc::StatusCode::CANCELLED : ::grpc::StatusCode::RESOURCE_EXHAUSTED,
                    "unary admission rejected"));
                return;
            }
            auto self = ::std::static_pointer_cast<SkillExecutionGatewayStopChildSlot>(shared_from_this());
            if (!runtime_->post([self] { self->dispatch(); }))
                refuse(::grpc::Status(::grpc::StatusCode::UNAVAILABLE, "executor rejected request"));
            return;
        }
        responded_.store(true);
        conclude();
    }

   private:
    void dispatch() {
        if (finishing_.load())
            return;
        if (runtime_->stopping()) {
            refuse(::grpc::Status(::grpc::StatusCode::CANCELLED, "runtime stopping"));
            return;
        }
        try {
            auto arguments = decodeSkillExecutionGatewayStopChildRequest(request_);
            if (!arguments) {
                // A request the Domain cannot represent is never answered with
                // success.
                refuse(::grpc::Status(::grpc::StatusCode::INVALID_ARGUMENT, "malformed request"));
                return;
            }
            auto self = ::std::static_pointer_cast<SkillExecutionGatewayStopChildSlot>(shared_from_this());
            // The continuation takes the task rather than its value: a servant that
            // fails without producing one leaves a cancelled task, whose value
            // continuation would never run and whose call would then never be
            // answered.
            servant_->stopChild(arguments->sessionId, arguments->parentExecutionId, arguments->childExecutionId)
                .then([weak = ::std::weak_ptr<SkillExecutionGatewayStopChildSlot>(self)](
                          ::async::task<
                              ::tl::expected<void, ::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError,
                                                                   ::rosa::behavior::detail::SkillHostSessionError,
                                                                   ::rosa::TransportError>>>
                              task) {
                    auto self = weak.lock();
                    if (!self || self->finishing_.load())
                        return;
                    try {
                        self->response_ = encodeSkillExecutionGatewayStopChildResponse(task.get());
                        if (!self->finishing_.exchange(true))
                            self->responder_.Finish(self->response_, ::grpc::Status::OK, self.get());
                    } catch (const ::async::task_canceled&) {
                        self->refuse(::grpc::Status(::grpc::StatusCode::CANCELLED, "servant task cancelled"));
                    } catch (...) {
                        self->refuse(
                            ::grpc::Status(::grpc::StatusCode::INTERNAL, "servant task or response encoding failed"));
                    }
                });
        } catch (...) {
            refuse(::grpc::Status(::grpc::StatusCode::INTERNAL, "servant invocation failed"));
        }
    }

    void refuse(const ::grpc::Status& status) {
        if (!finishing_.exchange(true))
            responder_.FinishWithError(status, this);
    }

    void peer_cancelled() {
        // Done already proves peer termination. No new Finish is needed.
        if (!finishing_.exchange(true))
            responded_.store(true);
        conclude();
    }
    void conclude() {
        if (ended_.load() && responded_.load() && !released_.exchange(true)) {
            if (admitted_.load())
                runtime_->end_server_unary();
            runtime_->release_handler(this);
        }
    }
    class Done final : public CompletionHandler {
       public:
        Done(::std::weak_ptr<SkillExecutionGatewayStopChildSlot> slot, ::std::shared_ptr<RemoteRuntime> runtime)
            : slot_(::std::move(slot)), runtime_(::std::move(runtime)) {
        }
        void complete(bool) override {
            if (auto slot = slot_.lock()) {
                slot->ended_.store(true);
                if (slot->context_.IsCancelled()) {
                    slot->cancelled_.store(true);
                    if (slot->answering_.load())
                        slot->peer_cancelled();
                }
                slot->conclude();
            }
            runtime_->release_handler(this);
        }

       private:
        ::std::weak_ptr<SkillExecutionGatewayStopChildSlot> slot_;
        ::std::shared_ptr<RemoteRuntime> runtime_;
    };

    ::std::shared_ptr<SkillExecutionGatewayGrpcServantInvoker> service_;
    ::std::shared_ptr<::rosa::behavior::detail::SkillExecutionGateway> servant_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    ::std::shared_ptr<Done> done_;
    ::std::atomic<bool> answering_{false}, ended_{false}, responded_{false}, cancelled_{false}, released_{false};
    ::std::atomic<bool> finishing_{false}, admitted_{false};
    ::grpc::ServerContext context_;
    ::rosa::behavior::grpc::SkillExecutionGatewayStopChildRequest request_;
    ::rosa::behavior::grpc::SkillExecutionGatewayStopChildResponse response_;
    ::grpc::ServerAsyncResponseWriter<::rosa::behavior::grpc::SkillExecutionGatewayStopChildResponse> responder_;
};

// One server-stream call, from the moment its slot is armed until its
// writer is finished.
//
// A slot is one call and nothing else: it owns the context, the request
// and the writer of that call alone, so the next call -- which is
// another slot, armed the moment this one is accepted -- never shares
// them.  The Domain subscription is made when the call arrives and
// dropped when it ends, so a servant produces frames only while a client
// is listening.
class SkillExecutionGatewayGrpcServantInvoker::SkillExecutionGatewayObserveChildStatusSlot final
    : public CompletionHandler {
   public:
    SkillExecutionGatewayObserveChildStatusSlot(
        ::std::shared_ptr<SkillExecutionGatewayGrpcServantInvoker> service,
        ::std::shared_ptr<::rosa::behavior::detail::SkillExecutionGateway> servant,
        ::std::shared_ptr<RemoteRuntime> runtime)
        : service_(service), servant_(::std::move(servant)), runtime_(::std::move(runtime)), writer_(&context_) {
    }

    void arm() {
        // Registered while the slot is still empty: gRPC stores the tag on
        // the context and only reports the end of a call it was given one
        // for before the call started.
        auto self = ::std::static_pointer_cast<SkillExecutionGatewayObserveChildStatusSlot>(shared_from_this());
        done_ = ::std::make_shared<Done>(self, runtime_);
        runtime_->retain_handler(done_);
        context_.AsyncNotifyWhenDone(done_.get());
        {
            ::std::lock_guard<::std::mutex> lock(mutex_);
            ++ops_;
        }
        service_->RequestObserveChildStatus(&context_, &request_, &writer_, runtime_->server_queue(),
                                            runtime_->server_queue(), this);
    }

    void complete(bool ok) override {
        enum class Next {
            kNone,
            kAccept,
            kWrite,
            kConclude,
            kRelease
        };
        Next next = Next::kNone;
        {
            ::std::lock_guard<::std::mutex> lock(mutex_);
            // Every completion this slot is handed is one operation it
            // started and is no longer owed.
            --ops_;
            if (armed_) {
                if (!ok) {
                    // The server is shutting down, so the slot stays empty.
                    next = Next::kRelease;
                } else {
                    armed_ = false;
                    // This slot is the call now, so the member arms the
                    // next one straight away: a second call waits for a
                    // listener, not for this call to end.
                    next = Next::kAccept;
                }
            } else if (finishing_) {
                // The outstanding write was the end of the call, so there
                // is nothing left to send whichever way it went.
                finishing_ = false;
                writing_ = false;
                next = Next::kConclude;
            } else if (writing_) {
                if (ok) {
                    next = Next::kWrite;
                } else {
                    // The client is gone, so the call is over.
                    writing_ = false;
                    next = Next::kConclude;
                }
            }
        }
        switch (next) {
        case Next::kNone:
            maybe_release();
            return;
        case Next::kRelease:
            // The call never started, so there is no end notification to
            // wait for.
            runtime_->release_handler(done_.get());
            runtime_->release_handler(this);
            return;
        case Next::kAccept: {
            service_->arm_observeChildStatus();
            auto self = ::std::static_pointer_cast<SkillExecutionGatewayObserveChildStatusSlot>(shared_from_this());
            // Subscribing can deliver a callback before it returns, and a
            // callback posts a write, so it must not run on the thread driving
            // the queue.
            if (!runtime_->post([self] { self->subscribe(); }))
                finish_with(::grpc::Status(::grpc::StatusCode::UNAVAILABLE, "executor rejected subscription"));
            maybe_release();
            return;
        }
        case Next::kWrite:
            write_next();
            return;
        case Next::kConclude:
            conclude();
            maybe_release();
            return;
        }
    }

    // Subscribes to the Domain handle.  The callbacks hold a weak pointer, so
    // the subscription never keeps this operation alive on its own.
    void subscribe() {
        try {
            auto self = ::std::weak_ptr<SkillExecutionGatewayObserveChildStatusSlot>(
                ::std::static_pointer_cast<SkillExecutionGatewayObserveChildStatusSlot>(shared_from_this()));
            auto arguments = decodeSkillExecutionGatewayObserveChildStatusRequest(request_);
            if (!arguments) {
                finish_with(::grpc::Status(::grpc::StatusCode::INVALID_ARGUMENT, "malformed request"));
                return;
            }
            auto capability = servant_->observeChildStatus(arguments->sessionId, arguments->parentExecutionId,
                                                           arguments->childExecutionId);
            auto subscription = capability.observe(
                [self](const ::rosa::StateSnapshot<::rosa::behavior::SkillStatus,
                                                   ::rosa::Issue<::rosa::behavior::ChildSkillObservationError,
                                                                 ::rosa::behavior::detail::SkillHostSessionError,
                                                                 ::rosa::TransportError>>& snapshot) {
                    if (auto locked = self.lock())
                        locked->guardUser([&] { locked->pushSnapshot(snapshot); });
                },
                [self] {
                    if (auto locked = self.lock())
                        locked->completeStream();
                });
            {
                ::std::lock_guard<::std::mutex> lock(mutex_);
                if (!concluded_)
                    subscription_ = ::std::move(subscription);
            }
            subscription.cancel();
        } catch (...) {
            finish_with(::grpc::Status(::grpc::StatusCode::INTERNAL, "servant subscription failed"));
        }
    }
    template <typename Action>
    void guardUser(Action action) {
        try {
            action();
        } catch (...) {
            finish_with(::grpc::Status(::grpc::StatusCode::INTERNAL, "stream encoding failed"));
        }
    }
    template <typename Encode>
    void sendEncoded(Encode encode) {
        guardUser([&] { push(encode()); });
    }

    // A snapshot is either the current state or a stale one with its issue.
    void pushSnapshot(const ::rosa::StateSnapshot<::rosa::behavior::SkillStatus,
                                                  ::rosa::Issue<::rosa::behavior::ChildSkillObservationError,
                                                                ::rosa::behavior::detail::SkillHostSessionError,
                                                                ::rosa::TransportError>>& snapshot) {
        if (snapshot.isCurrent()) {
            push(encodeSkillExecutionGatewayObserveChildStatusNotificationCurrent(snapshot.current()));
            return;
        }
        if (snapshot.isUnavailable()) {
            push(encodeSkillExecutionGatewayObserveChildStatusNotificationUnavailable(
                snapshot.unavailableValue().issue));
            return;
        }
        const auto& stale = snapshot.staleValue();
        push(encodeSkillExecutionGatewayObserveChildStatusNotificationStale(stale.last(), stale.issue));
    }

   private:
    // Queues one notification and starts a write when none is outstanding.
    //
    // The queue is bounded, so a subscriber that falls further behind than
    // this cannot make the servant grow without bound.  What it holds back
    // is different for the two capabilities: a stream keeps what arrives
    // and reports the frames it had to drop, because every frame of a
    // stream is a frame of its own; a view keeps the newest observation and
    // lets the older ones go, because a view speaks only for the latest.
    void push(::rosa::behavior::grpc::SkillExecutionGatewayObserveChildStatusNotification notification) {
        bool start = false;
        {
            ::std::lock_guard<::std::mutex> lock(mutex_);
            if (finished_)
                return;
            if (pending_.size() >= kPendingLimit) {
                finished_ = true;
                status_ = ::grpc::Status(::grpc::StatusCode::RESOURCE_EXHAUSTED, "state transition buffer exhausted");
            } else
                pending_.push_back(::std::move(notification));
            if (!writing_) {
                writing_ = true;
                start = true;
            }
        }
        if (start)
            write_next();
    }

    // How many frames may wait for the writer before the rest are dropped
    // and reported as a gap.
    static constexpr ::std::size_t kPendingLimit = 256;

    // Ends the call with a status other than OK.  A stream that failed has
    // no frame to say so, so the call itself is what carries the failure.
    void finish_with(::grpc::Status status) {
        bool start = false;
        {
            ::std::lock_guard<::std::mutex> lock(mutex_);
            if (finished_)
                return;
            finished_ = true;
            status_ = ::std::move(status);
            if (!writing_) {
                writing_ = true;
                start = true;
            }
        }
        if (start)
            write_next();
    }

    // Records that the Domain stream completed.
    void completeStream() {
        bool start = false;
        {
            ::std::lock_guard<::std::mutex> lock(mutex_);
            if (finished_)
                return;
            finished_ = true;
            if (!writing_) {
                writing_ = true;
                start = true;
            }
        }
        if (start)
            write_next();
    }

    // Writes the next queued notification, or finishes once the queue drains.
    // The caller has already claimed the write slot.
    void write_next() {
        ::rosa::behavior::grpc::SkillExecutionGatewayObserveChildStatusNotification next;
        bool write = false;
        bool finish = false;
        {
            ::std::lock_guard<::std::mutex> lock(mutex_);
            if (!pending_.empty()) {
                next = ::std::move(pending_.front());
                pending_.pop_front();
                ++ops_;
                write = true;
            } else if (finished_) {
                // The finish is started here; the slot is concluded once
                // it completes.  This write is still outstanding, so the
                // slot is not free for another one until it completes.
                writing_ = true;
                finishing_ = true;
                ++ops_;
                finish = true;
            } else {
                // Nothing to send yet, so the slot is free again.
                writing_ = false;
            }
        }
        if (finish) {
            writer_.Finish(status_, this);
            return;
        }
        if (write) {
            outgoing_ = ::std::move(next);
            writer_.Write(outgoing_, this);
        }
    }

    // Ends the call and the Domain subscription with it, so a servant that
    // keeps producing stops producing for a call that is over.  The call can
    // end on either the writer's completion or the end notification, so this
    // is the one place that runs once.
    void conclude() {
        ::rosa::Subscription retired;
        {
            ::std::lock_guard<::std::mutex> lock(mutex_);
            if (concluded_)
                return;
            concluded_ = true;
            retired = ::std::move(subscription_);
        }
        retired.cancel();
    }

    // Drops the slot once the call has nothing left outstanding.  Both
    // halves are needed: the last operation to complete may be a write that
    // is still in the queue when the end notification arrives, and the
    // context this slot owns is the call's until the call is over.
    void maybe_release() {
        bool done = false;
        {
            ::std::lock_guard<::std::mutex> lock(mutex_);
            done = concluded_ && ended_ && ops_ == 0;
            if (done)
                concluded_ = false;
        }
        if (done)
            runtime_->release_handler(this);
    }

    // Told by the end notification that gRPC has nothing left to report.
    void ended() {
        {
            ::std::lock_guard<::std::mutex> lock(mutex_);
            ended_ = true;
        }
    }

    // Told when the call ends, whichever way it ends.  It holds the slot
    // weakly, so it never keeps a finished call alive.
    class Done final : public CompletionHandler {
       public:
        Done(::std::weak_ptr<SkillExecutionGatewayObserveChildStatusSlot> slot,
             ::std::shared_ptr<RemoteRuntime> runtime)
            : slot_(::std::move(slot)), runtime_(::std::move(runtime)) {
        }

        void complete(bool ok) override {
            (void)ok;
            if (auto slot = slot_.lock()) {
                slot->conclude();
                slot->ended();
                slot->maybe_release();
            }
            runtime_->release_handler(this);
        }

       private:
        ::std::weak_ptr<SkillExecutionGatewayObserveChildStatusSlot> slot_;
        ::std::shared_ptr<RemoteRuntime> runtime_;
    };

    ::std::shared_ptr<SkillExecutionGatewayGrpcServantInvoker> service_;
    ::std::shared_ptr<::rosa::behavior::detail::SkillExecutionGateway> servant_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    ::grpc::ServerContext context_;
    ::rosa::behavior::grpc::SkillExecutionGatewayObserveChildStatusRequest request_;
    ::grpc::ServerAsyncWriter<::rosa::behavior::grpc::SkillExecutionGatewayObserveChildStatusNotification> writer_;
    ::std::shared_ptr<Done> done_;
    ::rosa::Subscription subscription_;
    ::std::mutex mutex_;
    ::std::deque<::rosa::behavior::grpc::SkillExecutionGatewayObserveChildStatusNotification> pending_;
    ::rosa::behavior::grpc::SkillExecutionGatewayObserveChildStatusNotification outgoing_;
    bool armed_ = true;
    bool writing_ = false;
    bool finished_ = false;
    bool finishing_ = false;
    bool concluded_ = false;
    bool ended_ = false;
    /// gRPC operations this slot started and has not been told about.
    ::std::size_t ops_ = 0;
    ::grpc::Status status_ = ::grpc::Status::OK;
};

SkillExecutionGatewayGrpcServantInvoker::SkillExecutionGatewayGrpcServantInvoker(
    ::std::shared_ptr<::rosa::behavior::detail::SkillExecutionGateway> servant, ::grpc::ServerBuilder& builder,
    ::std::shared_ptr<RemoteRuntime> runtime)
    : servant_(::std::move(servant)), runtime_(::std::move(runtime)) {
    if (runtime_->server_queue() == nullptr) {
        throw ::std::invalid_argument("a servant invoker needs a runtime with a server completion queue");
    }
    // gRPC does not own the services registered with a builder, so registering
    // here is what ties this object's life to the caller's.
    builder.RegisterService(this);
}

// The slots hold the servant and the runtime, so they hold this object too:
// the destructor runs once the last of them is gone.
SkillExecutionGatewayGrpcServantInvoker::~SkillExecutionGatewayGrpcServantInvoker() = default;

// Arms one slot per member.  A `Request*` slot is armed on the server
// the service is attached to, and attaching happens when the server is
// built, so this runs once the server is running.
void SkillExecutionGatewayGrpcServantInvoker::start() {
    arm_reportProgress();
    arm_reportCheckpoint();
    arm_reportPaused();
    arm_reportResumeIntervention();
    arm_clearResumeIntervention();
    arm_reportSucceeded();
    arm_reportFailed();
    arm_reportStopped();
    arm_startChild();
    arm_pauseChild();
    arm_resumeChild();
    arm_stopChild();
    arm_observeChildStatus();
}

// Arms one slot for the next call.  Every completion arms the next, so
// there is always one waiting.
void SkillExecutionGatewayGrpcServantInvoker::arm_reportProgress() {
    // A slot armed after the queues shut down would never complete, and
    // the operation holding it would never be released.
    if (runtime_->stopping())
        return;
    auto operation =
        ::std::make_shared<SkillExecutionGatewayReportProgressSlot>(shared_from_this(), servant_, runtime_);
    runtime_->retain_handler(operation);
    operation->arm();
}

// Arms one slot for the next call.  Every completion arms the next, so
// there is always one waiting.
void SkillExecutionGatewayGrpcServantInvoker::arm_reportCheckpoint() {
    // A slot armed after the queues shut down would never complete, and
    // the operation holding it would never be released.
    if (runtime_->stopping())
        return;
    auto operation =
        ::std::make_shared<SkillExecutionGatewayReportCheckpointSlot>(shared_from_this(), servant_, runtime_);
    runtime_->retain_handler(operation);
    operation->arm();
}

// Arms one slot for the next call.  Every completion arms the next, so
// there is always one waiting.
void SkillExecutionGatewayGrpcServantInvoker::arm_reportPaused() {
    // A slot armed after the queues shut down would never complete, and
    // the operation holding it would never be released.
    if (runtime_->stopping())
        return;
    auto operation = ::std::make_shared<SkillExecutionGatewayReportPausedSlot>(shared_from_this(), servant_, runtime_);
    runtime_->retain_handler(operation);
    operation->arm();
}

// Arms one slot for the next call.  Every completion arms the next, so
// there is always one waiting.
void SkillExecutionGatewayGrpcServantInvoker::arm_reportResumeIntervention() {
    // A slot armed after the queues shut down would never complete, and
    // the operation holding it would never be released.
    if (runtime_->stopping())
        return;
    auto operation =
        ::std::make_shared<SkillExecutionGatewayReportResumeInterventionSlot>(shared_from_this(), servant_, runtime_);
    runtime_->retain_handler(operation);
    operation->arm();
}

// Arms one slot for the next call.  Every completion arms the next, so
// there is always one waiting.
void SkillExecutionGatewayGrpcServantInvoker::arm_clearResumeIntervention() {
    // A slot armed after the queues shut down would never complete, and
    // the operation holding it would never be released.
    if (runtime_->stopping())
        return;
    auto operation =
        ::std::make_shared<SkillExecutionGatewayClearResumeInterventionSlot>(shared_from_this(), servant_, runtime_);
    runtime_->retain_handler(operation);
    operation->arm();
}

// Arms one slot for the next call.  Every completion arms the next, so
// there is always one waiting.
void SkillExecutionGatewayGrpcServantInvoker::arm_reportSucceeded() {
    // A slot armed after the queues shut down would never complete, and
    // the operation holding it would never be released.
    if (runtime_->stopping())
        return;
    auto operation =
        ::std::make_shared<SkillExecutionGatewayReportSucceededSlot>(shared_from_this(), servant_, runtime_);
    runtime_->retain_handler(operation);
    operation->arm();
}

// Arms one slot for the next call.  Every completion arms the next, so
// there is always one waiting.
void SkillExecutionGatewayGrpcServantInvoker::arm_reportFailed() {
    // A slot armed after the queues shut down would never complete, and
    // the operation holding it would never be released.
    if (runtime_->stopping())
        return;
    auto operation = ::std::make_shared<SkillExecutionGatewayReportFailedSlot>(shared_from_this(), servant_, runtime_);
    runtime_->retain_handler(operation);
    operation->arm();
}

// Arms one slot for the next call.  Every completion arms the next, so
// there is always one waiting.
void SkillExecutionGatewayGrpcServantInvoker::arm_reportStopped() {
    // A slot armed after the queues shut down would never complete, and
    // the operation holding it would never be released.
    if (runtime_->stopping())
        return;
    auto operation = ::std::make_shared<SkillExecutionGatewayReportStoppedSlot>(shared_from_this(), servant_, runtime_);
    runtime_->retain_handler(operation);
    operation->arm();
}

// Arms one slot for the next call.  Every completion arms the next, so
// there is always one waiting.
void SkillExecutionGatewayGrpcServantInvoker::arm_startChild() {
    // A slot armed after the queues shut down would never complete, and
    // the operation holding it would never be released.
    if (runtime_->stopping())
        return;
    auto operation = ::std::make_shared<SkillExecutionGatewayStartChildSlot>(shared_from_this(), servant_, runtime_);
    runtime_->retain_handler(operation);
    operation->arm();
}

// Arms one slot for the next call.  Every completion arms the next, so
// there is always one waiting.
void SkillExecutionGatewayGrpcServantInvoker::arm_pauseChild() {
    // A slot armed after the queues shut down would never complete, and
    // the operation holding it would never be released.
    if (runtime_->stopping())
        return;
    auto operation = ::std::make_shared<SkillExecutionGatewayPauseChildSlot>(shared_from_this(), servant_, runtime_);
    runtime_->retain_handler(operation);
    operation->arm();
}

// Arms one slot for the next call.  Every completion arms the next, so
// there is always one waiting.
void SkillExecutionGatewayGrpcServantInvoker::arm_resumeChild() {
    // A slot armed after the queues shut down would never complete, and
    // the operation holding it would never be released.
    if (runtime_->stopping())
        return;
    auto operation = ::std::make_shared<SkillExecutionGatewayResumeChildSlot>(shared_from_this(), servant_, runtime_);
    runtime_->retain_handler(operation);
    operation->arm();
}

// Arms one slot for the next call.  Every completion arms the next, so
// there is always one waiting.
void SkillExecutionGatewayGrpcServantInvoker::arm_stopChild() {
    // A slot armed after the queues shut down would never complete, and
    // the operation holding it would never be released.
    if (runtime_->stopping())
        return;
    auto operation = ::std::make_shared<SkillExecutionGatewayStopChildSlot>(shared_from_this(), servant_, runtime_);
    runtime_->retain_handler(operation);
    operation->arm();
}

// Arms one slot for the next call.  A member keeps one listener
// outstanding, so a call is accepted while the one before it is still
// being served.
void SkillExecutionGatewayGrpcServantInvoker::arm_observeChildStatus() {
    // A slot armed after the queues shut down would never complete, and
    // the operation holding it would never be released.
    if (runtime_->stopping())
        return;
    auto operation =
        ::std::make_shared<SkillExecutionGatewayObserveChildStatusSlot>(shared_from_this(), servant_, runtime_);
    runtime_->retain_handler(operation);
    operation->arm();
}
} // namespace rosa::behavior::detail
