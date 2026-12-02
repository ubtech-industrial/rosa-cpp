// ts2x-generated: DO NOT EDIT.
#include "rosa/hardware/detail/JointControlServiceGrpcServantInvoker.h"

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

#include "rosa/hardware/detail/HardwareCodec.h"
#include "rosa/hardware/grpc/hardware.grpc.pb.h"

namespace rosa::hardware::detail {

// One unary call, from the moment its slot is armed to the moment it is
// answered.
//
// The queue thread only decodes and hands the call on; the servant runs on
// the caller's executor, and the answer is encoded by the continuation of
// the Domain task, so nothing on this path waits for it.
class JointControlServiceGrpcServantInvoker::JointControlServiceGetJointIdsSlot final : public CompletionHandler {
   public:
    JointControlServiceGetJointIdsSlot(::std::shared_ptr<JointControlServiceGrpcServantInvoker> service,
                                       ::std::shared_ptr<::rosa::hardware::JointControlService> servant,
                                       ::std::shared_ptr<RemoteRuntime> runtime)
        : service_(service), servant_(::std::move(servant)), runtime_(::std::move(runtime)), responder_(&context_) {
    }

    void arm() {
        auto self = ::std::static_pointer_cast<JointControlServiceGetJointIdsSlot>(shared_from_this());
        done_ = ::std::make_shared<Done>(self, runtime_);
        runtime_->retain_handler(done_);
        context_.AsyncNotifyWhenDone(done_.get());
        service_->RequestGetJointIds(&context_, &request_, &responder_, runtime_->server_queue(),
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
                service_->arm_getJointIds();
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
            auto self = ::std::static_pointer_cast<JointControlServiceGetJointIdsSlot>(shared_from_this());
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
            auto arguments = decodeJointControlServiceGetJointIdsRequest(request_);
            if (!arguments) {
                // A request the Domain cannot represent is never answered with
                // success.
                refuse(::grpc::Status(::grpc::StatusCode::INVALID_ARGUMENT, "malformed request"));
                return;
            }
            auto self = ::std::static_pointer_cast<JointControlServiceGetJointIdsSlot>(shared_from_this());
            // The continuation takes the task rather than its value: a servant that
            // fails without producing one leaves a cancelled task, whose value
            // continuation would never run and whose call would then never be
            // answered.
            servant_->getJointIds().then(
                [weak = ::std::weak_ptr<JointControlServiceGetJointIdsSlot>(self)](
                    ::async::task<::tl::expected<::std::vector<::std::string>, ::rosa::Failure<::rosa::TransportError>>>
                        task) {
                    auto self = weak.lock();
                    if (!self || self->finishing_.load())
                        return;
                    try {
                        self->response_ = encodeJointControlServiceGetJointIdsResponse(task.get());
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
        Done(::std::weak_ptr<JointControlServiceGetJointIdsSlot> slot, ::std::shared_ptr<RemoteRuntime> runtime)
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
        ::std::weak_ptr<JointControlServiceGetJointIdsSlot> slot_;
        ::std::shared_ptr<RemoteRuntime> runtime_;
    };

    ::std::shared_ptr<JointControlServiceGrpcServantInvoker> service_;
    ::std::shared_ptr<::rosa::hardware::JointControlService> servant_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    ::std::shared_ptr<Done> done_;
    ::std::atomic<bool> answering_{false}, ended_{false}, responded_{false}, cancelled_{false}, released_{false};
    ::std::atomic<bool> finishing_{false}, admitted_{false};
    ::grpc::ServerContext context_;
    ::rosa::hardware::grpc::JointControlServiceGetJointIdsRequest request_;
    ::rosa::hardware::grpc::JointControlServiceGetJointIdsResponse response_;
    ::grpc::ServerAsyncResponseWriter<::rosa::hardware::grpc::JointControlServiceGetJointIdsResponse> responder_;
};

// One unary call, from the moment its slot is armed to the moment it is
// answered.
//
// The queue thread only decodes and hands the call on; the servant runs on
// the caller's executor, and the answer is encoded by the continuation of
// the Domain task, so nothing on this path waits for it.
class JointControlServiceGrpcServantInvoker::JointControlServiceEnableSlot final : public CompletionHandler {
   public:
    JointControlServiceEnableSlot(::std::shared_ptr<JointControlServiceGrpcServantInvoker> service,
                                  ::std::shared_ptr<::rosa::hardware::JointControlService> servant,
                                  ::std::shared_ptr<RemoteRuntime> runtime)
        : service_(service), servant_(::std::move(servant)), runtime_(::std::move(runtime)), responder_(&context_) {
    }

    void arm() {
        auto self = ::std::static_pointer_cast<JointControlServiceEnableSlot>(shared_from_this());
        done_ = ::std::make_shared<Done>(self, runtime_);
        runtime_->retain_handler(done_);
        context_.AsyncNotifyWhenDone(done_.get());
        service_->RequestEnable(&context_, &request_, &responder_, runtime_->server_queue(), runtime_->server_queue(),
                                this);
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
                service_->arm_enable();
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
            auto self = ::std::static_pointer_cast<JointControlServiceEnableSlot>(shared_from_this());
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
            auto arguments = decodeJointControlServiceEnableRequest(request_);
            if (!arguments) {
                // A request the Domain cannot represent is never answered with
                // success.
                refuse(::grpc::Status(::grpc::StatusCode::INVALID_ARGUMENT, "malformed request"));
                return;
            }
            auto self = ::std::static_pointer_cast<JointControlServiceEnableSlot>(shared_from_this());
            // The continuation takes the task rather than its value: a servant that
            // fails without producing one leaves a cancelled task, whose value
            // continuation would never run and whose call would then never be
            // answered.
            servant_->enable(arguments->jointIds)
                .then([weak = ::std::weak_ptr<JointControlServiceEnableSlot>(self)](
                          ::async::task<::tl::expected<
                              void, ::rosa::Failure<::rosa::hardware::EnableJointError, ::rosa::TransportError>>>
                              task) {
                    auto self = weak.lock();
                    if (!self || self->finishing_.load())
                        return;
                    try {
                        self->response_ = encodeJointControlServiceEnableResponse(task.get());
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
        Done(::std::weak_ptr<JointControlServiceEnableSlot> slot, ::std::shared_ptr<RemoteRuntime> runtime)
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
        ::std::weak_ptr<JointControlServiceEnableSlot> slot_;
        ::std::shared_ptr<RemoteRuntime> runtime_;
    };

    ::std::shared_ptr<JointControlServiceGrpcServantInvoker> service_;
    ::std::shared_ptr<::rosa::hardware::JointControlService> servant_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    ::std::shared_ptr<Done> done_;
    ::std::atomic<bool> answering_{false}, ended_{false}, responded_{false}, cancelled_{false}, released_{false};
    ::std::atomic<bool> finishing_{false}, admitted_{false};
    ::grpc::ServerContext context_;
    ::rosa::hardware::grpc::JointControlServiceEnableRequest request_;
    ::rosa::hardware::grpc::JointControlServiceEnableResponse response_;
    ::grpc::ServerAsyncResponseWriter<::rosa::hardware::grpc::JointControlServiceEnableResponse> responder_;
};

// One unary call, from the moment its slot is armed to the moment it is
// answered.
//
// The queue thread only decodes and hands the call on; the servant runs on
// the caller's executor, and the answer is encoded by the continuation of
// the Domain task, so nothing on this path waits for it.
class JointControlServiceGrpcServantInvoker::JointControlServiceDisableSlot final : public CompletionHandler {
   public:
    JointControlServiceDisableSlot(::std::shared_ptr<JointControlServiceGrpcServantInvoker> service,
                                   ::std::shared_ptr<::rosa::hardware::JointControlService> servant,
                                   ::std::shared_ptr<RemoteRuntime> runtime)
        : service_(service), servant_(::std::move(servant)), runtime_(::std::move(runtime)), responder_(&context_) {
    }

    void arm() {
        auto self = ::std::static_pointer_cast<JointControlServiceDisableSlot>(shared_from_this());
        done_ = ::std::make_shared<Done>(self, runtime_);
        runtime_->retain_handler(done_);
        context_.AsyncNotifyWhenDone(done_.get());
        service_->RequestDisable(&context_, &request_, &responder_, runtime_->server_queue(), runtime_->server_queue(),
                                 this);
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
                service_->arm_disable();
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
            auto self = ::std::static_pointer_cast<JointControlServiceDisableSlot>(shared_from_this());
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
            auto arguments = decodeJointControlServiceDisableRequest(request_);
            if (!arguments) {
                // A request the Domain cannot represent is never answered with
                // success.
                refuse(::grpc::Status(::grpc::StatusCode::INVALID_ARGUMENT, "malformed request"));
                return;
            }
            auto self = ::std::static_pointer_cast<JointControlServiceDisableSlot>(shared_from_this());
            // The continuation takes the task rather than its value: a servant that
            // fails without producing one leaves a cancelled task, whose value
            // continuation would never run and whose call would then never be
            // answered.
            servant_->disable(arguments->jointIds)
                .then([weak = ::std::weak_ptr<JointControlServiceDisableSlot>(self)](
                          ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>> task) {
                    auto self = weak.lock();
                    if (!self || self->finishing_.load())
                        return;
                    try {
                        self->response_ = encodeJointControlServiceDisableResponse(task.get());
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
        Done(::std::weak_ptr<JointControlServiceDisableSlot> slot, ::std::shared_ptr<RemoteRuntime> runtime)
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
        ::std::weak_ptr<JointControlServiceDisableSlot> slot_;
        ::std::shared_ptr<RemoteRuntime> runtime_;
    };

    ::std::shared_ptr<JointControlServiceGrpcServantInvoker> service_;
    ::std::shared_ptr<::rosa::hardware::JointControlService> servant_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    ::std::shared_ptr<Done> done_;
    ::std::atomic<bool> answering_{false}, ended_{false}, responded_{false}, cancelled_{false}, released_{false};
    ::std::atomic<bool> finishing_{false}, admitted_{false};
    ::grpc::ServerContext context_;
    ::rosa::hardware::grpc::JointControlServiceDisableRequest request_;
    ::rosa::hardware::grpc::JointControlServiceDisableResponse response_;
    ::grpc::ServerAsyncResponseWriter<::rosa::hardware::grpc::JointControlServiceDisableResponse> responder_;
};

// One unary call, from the moment its slot is armed to the moment it is
// answered.
//
// The queue thread only decodes and hands the call on; the servant runs on
// the caller's executor, and the answer is encoded by the continuation of
// the Domain task, so nothing on this path waits for it.
class JointControlServiceGrpcServantInvoker::JointControlServiceSetTargetsSlot final : public CompletionHandler {
   public:
    JointControlServiceSetTargetsSlot(::std::shared_ptr<JointControlServiceGrpcServantInvoker> service,
                                      ::std::shared_ptr<::rosa::hardware::JointControlService> servant,
                                      ::std::shared_ptr<RemoteRuntime> runtime)
        : service_(service), servant_(::std::move(servant)), runtime_(::std::move(runtime)), responder_(&context_) {
    }

    void arm() {
        auto self = ::std::static_pointer_cast<JointControlServiceSetTargetsSlot>(shared_from_this());
        done_ = ::std::make_shared<Done>(self, runtime_);
        runtime_->retain_handler(done_);
        context_.AsyncNotifyWhenDone(done_.get());
        service_->RequestSetTargets(&context_, &request_, &responder_, runtime_->server_queue(),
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
                service_->arm_setTargets();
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
            auto self = ::std::static_pointer_cast<JointControlServiceSetTargetsSlot>(shared_from_this());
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
            auto arguments = decodeJointControlServiceSetTargetsRequest(request_);
            if (!arguments) {
                // A request the Domain cannot represent is never answered with
                // success.
                refuse(::grpc::Status(::grpc::StatusCode::INVALID_ARGUMENT, "malformed request"));
                return;
            }
            auto self = ::std::static_pointer_cast<JointControlServiceSetTargetsSlot>(shared_from_this());
            // The continuation takes the task rather than its value: a servant that
            // fails without producing one leaves a cancelled task, whose value
            // continuation would never run and whose call would then never be
            // answered.
            servant_->setTargets(arguments->targets)
                .then([weak = ::std::weak_ptr<JointControlServiceSetTargetsSlot>(self)](
                          ::async::task<::tl::expected<
                              void, ::rosa::Failure<::rosa::hardware::SetJointTargetError, ::rosa::TransportError>>>
                              task) {
                    auto self = weak.lock();
                    if (!self || self->finishing_.load())
                        return;
                    try {
                        self->response_ = encodeJointControlServiceSetTargetsResponse(task.get());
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
        Done(::std::weak_ptr<JointControlServiceSetTargetsSlot> slot, ::std::shared_ptr<RemoteRuntime> runtime)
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
        ::std::weak_ptr<JointControlServiceSetTargetsSlot> slot_;
        ::std::shared_ptr<RemoteRuntime> runtime_;
    };

    ::std::shared_ptr<JointControlServiceGrpcServantInvoker> service_;
    ::std::shared_ptr<::rosa::hardware::JointControlService> servant_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    ::std::shared_ptr<Done> done_;
    ::std::atomic<bool> answering_{false}, ended_{false}, responded_{false}, cancelled_{false}, released_{false};
    ::std::atomic<bool> finishing_{false}, admitted_{false};
    ::grpc::ServerContext context_;
    ::rosa::hardware::grpc::JointControlServiceSetTargetsRequest request_;
    ::rosa::hardware::grpc::JointControlServiceSetTargetsResponse response_;
    ::grpc::ServerAsyncResponseWriter<::rosa::hardware::grpc::JointControlServiceSetTargetsResponse> responder_;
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
class JointControlServiceGrpcServantInvoker::JointControlServiceObserveStatusesSlot final : public CompletionHandler {
   public:
    JointControlServiceObserveStatusesSlot(::std::shared_ptr<JointControlServiceGrpcServantInvoker> service,
                                           ::std::shared_ptr<::rosa::hardware::JointControlService> servant,
                                           ::std::shared_ptr<RemoteRuntime> runtime)
        : service_(service), servant_(::std::move(servant)), runtime_(::std::move(runtime)), writer_(&context_) {
    }

    void arm() {
        // Registered while the slot is still empty: gRPC stores the tag on
        // the context and only reports the end of a call it was given one
        // for before the call started.
        auto self = ::std::static_pointer_cast<JointControlServiceObserveStatusesSlot>(shared_from_this());
        done_ = ::std::make_shared<Done>(self, runtime_);
        runtime_->retain_handler(done_);
        context_.AsyncNotifyWhenDone(done_.get());
        {
            ::std::lock_guard<::std::mutex> lock(mutex_);
            ++ops_;
        }
        service_->RequestObserveStatuses(&context_, &request_, &writer_, runtime_->server_queue(),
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
            service_->arm_observeStatuses();
            auto self = ::std::static_pointer_cast<JointControlServiceObserveStatusesSlot>(shared_from_this());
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
            auto self = ::std::weak_ptr<JointControlServiceObserveStatusesSlot>(
                ::std::static_pointer_cast<JointControlServiceObserveStatusesSlot>(shared_from_this()));
            auto arguments = decodeJointControlServiceObserveStatusesRequest(request_);
            if (!arguments) {
                finish_with(::grpc::Status(::grpc::StatusCode::INVALID_ARGUMENT, "malformed request"));
                return;
            }
            auto capability = servant_->observeStatuses(arguments->jointIds);
            auto subscription = capability.observe(
                [self](const ::rosa::StateSnapshot<::rosa::hardware::JointStatusGroup,
                                                   ::rosa::Issue<::rosa::TransportError>>& snapshot) {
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
    void pushSnapshot(const ::rosa::StateSnapshot<::rosa::hardware::JointStatusGroup,
                                                  ::rosa::Issue<::rosa::TransportError>>& snapshot) {
        if (snapshot.isCurrent()) {
            push(encodeJointControlServiceObserveStatusesNotificationCurrent(snapshot.current()));
            return;
        }
        if (snapshot.isUnavailable()) {
            push(encodeJointControlServiceObserveStatusesNotificationUnavailable(snapshot.unavailableValue().issue));
            return;
        }
        const auto& stale = snapshot.staleValue();
        push(encodeJointControlServiceObserveStatusesNotificationStale(stale.last(), stale.issue));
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
    void push(::rosa::hardware::grpc::JointControlServiceObserveStatusesNotification notification) {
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
        ::rosa::hardware::grpc::JointControlServiceObserveStatusesNotification next;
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
        Done(::std::weak_ptr<JointControlServiceObserveStatusesSlot> slot, ::std::shared_ptr<RemoteRuntime> runtime)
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
        ::std::weak_ptr<JointControlServiceObserveStatusesSlot> slot_;
        ::std::shared_ptr<RemoteRuntime> runtime_;
    };

    ::std::shared_ptr<JointControlServiceGrpcServantInvoker> service_;
    ::std::shared_ptr<::rosa::hardware::JointControlService> servant_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    ::grpc::ServerContext context_;
    ::rosa::hardware::grpc::JointControlServiceObserveStatusesRequest request_;
    ::grpc::ServerAsyncWriter<::rosa::hardware::grpc::JointControlServiceObserveStatusesNotification> writer_;
    ::std::shared_ptr<Done> done_;
    ::rosa::Subscription subscription_;
    ::std::mutex mutex_;
    ::std::deque<::rosa::hardware::grpc::JointControlServiceObserveStatusesNotification> pending_;
    ::rosa::hardware::grpc::JointControlServiceObserveStatusesNotification outgoing_;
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

// One server-stream call, from the moment its slot is armed until its
// writer is finished.
//
// A slot is one call and nothing else: it owns the context, the request
// and the writer of that call alone, so the next call -- which is
// another slot, armed the moment this one is accepted -- never shares
// them.  The Domain subscription is made when the call arrives and
// dropped when it ends, so a servant produces frames only while a client
// is listening.
class JointControlServiceGrpcServantInvoker::JointControlServiceObserveStatesSlot final : public CompletionHandler {
   public:
    JointControlServiceObserveStatesSlot(::std::shared_ptr<JointControlServiceGrpcServantInvoker> service,
                                         ::std::shared_ptr<::rosa::hardware::JointControlService> servant,
                                         ::std::shared_ptr<RemoteRuntime> runtime)
        : service_(service), servant_(::std::move(servant)), runtime_(::std::move(runtime)), writer_(&context_) {
    }

    void arm() {
        // Registered while the slot is still empty: gRPC stores the tag on
        // the context and only reports the end of a call it was given one
        // for before the call started.
        auto self = ::std::static_pointer_cast<JointControlServiceObserveStatesSlot>(shared_from_this());
        done_ = ::std::make_shared<Done>(self, runtime_);
        runtime_->retain_handler(done_);
        context_.AsyncNotifyWhenDone(done_.get());
        {
            ::std::lock_guard<::std::mutex> lock(mutex_);
            ++ops_;
        }
        service_->RequestObserveStates(&context_, &request_, &writer_, runtime_->server_queue(),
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
            service_->arm_observeStates();
            auto self = ::std::static_pointer_cast<JointControlServiceObserveStatesSlot>(shared_from_this());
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
            auto self = ::std::weak_ptr<JointControlServiceObserveStatesSlot>(
                ::std::static_pointer_cast<JointControlServiceObserveStatesSlot>(shared_from_this()));
            auto arguments = decodeJointControlServiceObserveStatesRequest(request_);
            if (!arguments) {
                finish_with(::grpc::Status(::grpc::StatusCode::INVALID_ARGUMENT, "malformed request"));
                return;
            }
            auto capability = servant_->observeStates(arguments->jointIds);
            auto subscription = capability.observe(
                [self](const ::rosa::StateSnapshot<::rosa::hardware::JointStateGroup,
                                                   ::rosa::Issue<::rosa::TransportError>>& snapshot) {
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
    void pushSnapshot(const ::rosa::StateSnapshot<::rosa::hardware::JointStateGroup,
                                                  ::rosa::Issue<::rosa::TransportError>>& snapshot) {
        if (snapshot.isCurrent()) {
            push(encodeJointControlServiceObserveStatesNotificationCurrent(snapshot.current()));
            return;
        }
        if (snapshot.isUnavailable()) {
            push(encodeJointControlServiceObserveStatesNotificationUnavailable(snapshot.unavailableValue().issue));
            return;
        }
        const auto& stale = snapshot.staleValue();
        push(encodeJointControlServiceObserveStatesNotificationStale(stale.last(), stale.issue));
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
    void push(::rosa::hardware::grpc::JointControlServiceObserveStatesNotification notification) {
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
        ::rosa::hardware::grpc::JointControlServiceObserveStatesNotification next;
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
        Done(::std::weak_ptr<JointControlServiceObserveStatesSlot> slot, ::std::shared_ptr<RemoteRuntime> runtime)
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
        ::std::weak_ptr<JointControlServiceObserveStatesSlot> slot_;
        ::std::shared_ptr<RemoteRuntime> runtime_;
    };

    ::std::shared_ptr<JointControlServiceGrpcServantInvoker> service_;
    ::std::shared_ptr<::rosa::hardware::JointControlService> servant_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    ::grpc::ServerContext context_;
    ::rosa::hardware::grpc::JointControlServiceObserveStatesRequest request_;
    ::grpc::ServerAsyncWriter<::rosa::hardware::grpc::JointControlServiceObserveStatesNotification> writer_;
    ::std::shared_ptr<Done> done_;
    ::rosa::Subscription subscription_;
    ::std::mutex mutex_;
    ::std::deque<::rosa::hardware::grpc::JointControlServiceObserveStatesNotification> pending_;
    ::rosa::hardware::grpc::JointControlServiceObserveStatesNotification outgoing_;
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

JointControlServiceGrpcServantInvoker::JointControlServiceGrpcServantInvoker(
    ::std::shared_ptr<::rosa::hardware::JointControlService> servant, ::grpc::ServerBuilder& builder,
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
JointControlServiceGrpcServantInvoker::~JointControlServiceGrpcServantInvoker() = default;

// Arms one slot per member.  A `Request*` slot is armed on the server
// the service is attached to, and attaching happens when the server is
// built, so this runs once the server is running.
void JointControlServiceGrpcServantInvoker::start() {
    arm_getJointIds();
    arm_enable();
    arm_disable();
    arm_observeStatuses();
    arm_observeStates();
    arm_setTargets();
}

// Arms one slot for the next call.  Every completion arms the next, so
// there is always one waiting.
void JointControlServiceGrpcServantInvoker::arm_getJointIds() {
    // A slot armed after the queues shut down would never complete, and
    // the operation holding it would never be released.
    if (runtime_->stopping())
        return;
    auto operation = ::std::make_shared<JointControlServiceGetJointIdsSlot>(shared_from_this(), servant_, runtime_);
    runtime_->retain_handler(operation);
    operation->arm();
}

// Arms one slot for the next call.  Every completion arms the next, so
// there is always one waiting.
void JointControlServiceGrpcServantInvoker::arm_enable() {
    // A slot armed after the queues shut down would never complete, and
    // the operation holding it would never be released.
    if (runtime_->stopping())
        return;
    auto operation = ::std::make_shared<JointControlServiceEnableSlot>(shared_from_this(), servant_, runtime_);
    runtime_->retain_handler(operation);
    operation->arm();
}

// Arms one slot for the next call.  Every completion arms the next, so
// there is always one waiting.
void JointControlServiceGrpcServantInvoker::arm_disable() {
    // A slot armed after the queues shut down would never complete, and
    // the operation holding it would never be released.
    if (runtime_->stopping())
        return;
    auto operation = ::std::make_shared<JointControlServiceDisableSlot>(shared_from_this(), servant_, runtime_);
    runtime_->retain_handler(operation);
    operation->arm();
}

// Arms one slot for the next call.  A member keeps one listener
// outstanding, so a call is accepted while the one before it is still
// being served.
void JointControlServiceGrpcServantInvoker::arm_observeStatuses() {
    // A slot armed after the queues shut down would never complete, and
    // the operation holding it would never be released.
    if (runtime_->stopping())
        return;
    auto operation = ::std::make_shared<JointControlServiceObserveStatusesSlot>(shared_from_this(), servant_, runtime_);
    runtime_->retain_handler(operation);
    operation->arm();
}

// Arms one slot for the next call.  A member keeps one listener
// outstanding, so a call is accepted while the one before it is still
// being served.
void JointControlServiceGrpcServantInvoker::arm_observeStates() {
    // A slot armed after the queues shut down would never complete, and
    // the operation holding it would never be released.
    if (runtime_->stopping())
        return;
    auto operation = ::std::make_shared<JointControlServiceObserveStatesSlot>(shared_from_this(), servant_, runtime_);
    runtime_->retain_handler(operation);
    operation->arm();
}

// Arms one slot for the next call.  Every completion arms the next, so
// there is always one waiting.
void JointControlServiceGrpcServantInvoker::arm_setTargets() {
    // A slot armed after the queues shut down would never complete, and
    // the operation holding it would never be released.
    if (runtime_->stopping())
        return;
    auto operation = ::std::make_shared<JointControlServiceSetTargetsSlot>(shared_from_this(), servant_, runtime_);
    runtime_->retain_handler(operation);
    operation->arm();
}
} // namespace rosa::hardware::detail
