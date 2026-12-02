// ts2x-generated: DO NOT EDIT.
#include "rosa/hardware/detail/ChassisGrpcServantInvoker.h"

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
class ChassisGrpcServantInvoker::ChassisGetDeviceInfoSlot final : public CompletionHandler {
   public:
    ChassisGetDeviceInfoSlot(::std::shared_ptr<ChassisGrpcServantInvoker> service,
                             ::std::shared_ptr<::rosa::hardware::Chassis> servant,
                             ::std::shared_ptr<RemoteRuntime> runtime)
        : service_(service), servant_(::std::move(servant)), runtime_(::std::move(runtime)), responder_(&context_) {
    }

    void arm() {
        auto self = ::std::static_pointer_cast<ChassisGetDeviceInfoSlot>(shared_from_this());
        done_ = ::std::make_shared<Done>(self, runtime_);
        runtime_->retain_handler(done_);
        context_.AsyncNotifyWhenDone(done_.get());
        service_->RequestGetDeviceInfo(&context_, &request_, &responder_, runtime_->server_queue(),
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
                service_->arm_getDeviceInfo();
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
            auto self = ::std::static_pointer_cast<ChassisGetDeviceInfoSlot>(shared_from_this());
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
            auto arguments = decodeChassisGetDeviceInfoRequest(request_);
            if (!arguments) {
                // A request the Domain cannot represent is never answered with
                // success.
                refuse(::grpc::Status(::grpc::StatusCode::INVALID_ARGUMENT, "malformed request"));
                return;
            }
            auto self = ::std::static_pointer_cast<ChassisGetDeviceInfoSlot>(shared_from_this());
            // The continuation takes the task rather than its value: a servant that
            // fails without producing one leaves a cancelled task, whose value
            // continuation would never run and whose call would then never be
            // answered.
            servant_->getDeviceInfo().then(
                [weak = ::std::weak_ptr<ChassisGetDeviceInfoSlot>(self)](
                    ::async::task<
                        ::tl::expected<::rosa::hardware::ChassisDeviceInfo, ::rosa::Failure<::rosa::TransportError>>>
                        task) {
                    auto self = weak.lock();
                    if (!self || self->finishing_.load())
                        return;
                    try {
                        self->response_ = encodeChassisGetDeviceInfoResponse(task.get());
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
        Done(::std::weak_ptr<ChassisGetDeviceInfoSlot> slot, ::std::shared_ptr<RemoteRuntime> runtime)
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
        ::std::weak_ptr<ChassisGetDeviceInfoSlot> slot_;
        ::std::shared_ptr<RemoteRuntime> runtime_;
    };

    ::std::shared_ptr<ChassisGrpcServantInvoker> service_;
    ::std::shared_ptr<::rosa::hardware::Chassis> servant_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    ::std::shared_ptr<Done> done_;
    ::std::atomic<bool> answering_{false}, ended_{false}, responded_{false}, cancelled_{false}, released_{false};
    ::std::atomic<bool> finishing_{false}, admitted_{false};
    ::grpc::ServerContext context_;
    ::rosa::hardware::grpc::ChassisGetDeviceInfoRequest request_;
    ::rosa::hardware::grpc::ChassisGetDeviceInfoResponse response_;
    ::grpc::ServerAsyncResponseWriter<::rosa::hardware::grpc::ChassisGetDeviceInfoResponse> responder_;
};

// One unary call, from the moment its slot is armed to the moment it is
// answered.
//
// The queue thread only decodes and hands the call on; the servant runs on
// the caller's executor, and the answer is encoded by the continuation of
// the Domain task, so nothing on this path waits for it.
class ChassisGrpcServantInvoker::ChassisDriveSlot final : public CompletionHandler {
   public:
    ChassisDriveSlot(::std::shared_ptr<ChassisGrpcServantInvoker> service,
                     ::std::shared_ptr<::rosa::hardware::Chassis> servant, ::std::shared_ptr<RemoteRuntime> runtime)
        : service_(service), servant_(::std::move(servant)), runtime_(::std::move(runtime)), responder_(&context_) {
    }

    void arm() {
        auto self = ::std::static_pointer_cast<ChassisDriveSlot>(shared_from_this());
        done_ = ::std::make_shared<Done>(self, runtime_);
        runtime_->retain_handler(done_);
        context_.AsyncNotifyWhenDone(done_.get());
        service_->RequestDrive(&context_, &request_, &responder_, runtime_->server_queue(), runtime_->server_queue(),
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
                service_->arm_drive();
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
            auto self = ::std::static_pointer_cast<ChassisDriveSlot>(shared_from_this());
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
            auto arguments = decodeChassisDriveRequest(request_);
            if (!arguments) {
                // A request the Domain cannot represent is never answered with
                // success.
                refuse(::grpc::Status(::grpc::StatusCode::INVALID_ARGUMENT, "malformed request"));
                return;
            }
            auto self = ::std::static_pointer_cast<ChassisDriveSlot>(shared_from_this());
            // The continuation takes the task rather than its value: a servant that
            // fails without producing one leaves a cancelled task, whose value
            // continuation would never run and whose call would then never be
            // answered.
            servant_->drive(arguments->velocity, arguments->watchdogTimeout)
                .then(
                    [weak = ::std::weak_ptr<ChassisDriveSlot>(self)](
                        ::async::task<
                            ::tl::expected<void, ::rosa::Failure<::rosa::hardware::DriveError, ::rosa::TransportError>>>
                            task) {
                        auto self = weak.lock();
                        if (!self || self->finishing_.load())
                            return;
                        try {
                            self->response_ = encodeChassisDriveResponse(task.get());
                            if (!self->finishing_.exchange(true))
                                self->responder_.Finish(self->response_, ::grpc::Status::OK, self.get());
                        } catch (const ::async::task_canceled&) {
                            self->refuse(::grpc::Status(::grpc::StatusCode::CANCELLED, "servant task cancelled"));
                        } catch (...) {
                            self->refuse(::grpc::Status(::grpc::StatusCode::INTERNAL,
                                                        "servant task or response encoding failed"));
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
        Done(::std::weak_ptr<ChassisDriveSlot> slot, ::std::shared_ptr<RemoteRuntime> runtime)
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
        ::std::weak_ptr<ChassisDriveSlot> slot_;
        ::std::shared_ptr<RemoteRuntime> runtime_;
    };

    ::std::shared_ptr<ChassisGrpcServantInvoker> service_;
    ::std::shared_ptr<::rosa::hardware::Chassis> servant_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    ::std::shared_ptr<Done> done_;
    ::std::atomic<bool> answering_{false}, ended_{false}, responded_{false}, cancelled_{false}, released_{false};
    ::std::atomic<bool> finishing_{false}, admitted_{false};
    ::grpc::ServerContext context_;
    ::rosa::hardware::grpc::ChassisDriveRequest request_;
    ::rosa::hardware::grpc::ChassisDriveResponse response_;
    ::grpc::ServerAsyncResponseWriter<::rosa::hardware::grpc::ChassisDriveResponse> responder_;
};

// One unary call, from the moment its slot is armed to the moment it is
// answered.
//
// The queue thread only decodes and hands the call on; the servant runs on
// the caller's executor, and the answer is encoded by the continuation of
// the Domain task, so nothing on this path waits for it.
class ChassisGrpcServantInvoker::ChassisStopSlot final : public CompletionHandler {
   public:
    ChassisStopSlot(::std::shared_ptr<ChassisGrpcServantInvoker> service,
                    ::std::shared_ptr<::rosa::hardware::Chassis> servant, ::std::shared_ptr<RemoteRuntime> runtime)
        : service_(service), servant_(::std::move(servant)), runtime_(::std::move(runtime)), responder_(&context_) {
    }

    void arm() {
        auto self = ::std::static_pointer_cast<ChassisStopSlot>(shared_from_this());
        done_ = ::std::make_shared<Done>(self, runtime_);
        runtime_->retain_handler(done_);
        context_.AsyncNotifyWhenDone(done_.get());
        service_->RequestStop(&context_, &request_, &responder_, runtime_->server_queue(), runtime_->server_queue(),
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
                service_->arm_stop();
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
            auto self = ::std::static_pointer_cast<ChassisStopSlot>(shared_from_this());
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
            auto arguments = decodeChassisStopRequest(request_);
            if (!arguments) {
                // A request the Domain cannot represent is never answered with
                // success.
                refuse(::grpc::Status(::grpc::StatusCode::INVALID_ARGUMENT, "malformed request"));
                return;
            }
            auto self = ::std::static_pointer_cast<ChassisStopSlot>(shared_from_this());
            // The continuation takes the task rather than its value: a servant that
            // fails without producing one leaves a cancelled task, whose value
            // continuation would never run and whose call would then never be
            // answered.
            servant_->stop().then(
                [weak = ::std::weak_ptr<ChassisStopSlot>(self)](
                    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>> task) {
                    auto self = weak.lock();
                    if (!self || self->finishing_.load())
                        return;
                    try {
                        self->response_ = encodeChassisStopResponse(task.get());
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
        Done(::std::weak_ptr<ChassisStopSlot> slot, ::std::shared_ptr<RemoteRuntime> runtime)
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
        ::std::weak_ptr<ChassisStopSlot> slot_;
        ::std::shared_ptr<RemoteRuntime> runtime_;
    };

    ::std::shared_ptr<ChassisGrpcServantInvoker> service_;
    ::std::shared_ptr<::rosa::hardware::Chassis> servant_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    ::std::shared_ptr<Done> done_;
    ::std::atomic<bool> answering_{false}, ended_{false}, responded_{false}, cancelled_{false}, released_{false};
    ::std::atomic<bool> finishing_{false}, admitted_{false};
    ::grpc::ServerContext context_;
    ::rosa::hardware::grpc::ChassisStopRequest request_;
    ::rosa::hardware::grpc::ChassisStopResponse response_;
    ::grpc::ServerAsyncResponseWriter<::rosa::hardware::grpc::ChassisStopResponse> responder_;
};

// One unary call, from the moment its slot is armed to the moment it is
// answered.
//
// The queue thread only decodes and hands the call on; the servant runs on
// the caller's executor, and the answer is encoded by the continuation of
// the Domain task, so nothing on this path waits for it.
class ChassisGrpcServantInvoker::ChassisEnterFreeDriveSlot final : public CompletionHandler {
   public:
    ChassisEnterFreeDriveSlot(::std::shared_ptr<ChassisGrpcServantInvoker> service,
                              ::std::shared_ptr<::rosa::hardware::Chassis> servant,
                              ::std::shared_ptr<RemoteRuntime> runtime)
        : service_(service), servant_(::std::move(servant)), runtime_(::std::move(runtime)), responder_(&context_) {
    }

    void arm() {
        auto self = ::std::static_pointer_cast<ChassisEnterFreeDriveSlot>(shared_from_this());
        done_ = ::std::make_shared<Done>(self, runtime_);
        runtime_->retain_handler(done_);
        context_.AsyncNotifyWhenDone(done_.get());
        service_->RequestEnterFreeDrive(&context_, &request_, &responder_, runtime_->server_queue(),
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
                service_->arm_enterFreeDrive();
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
            auto self = ::std::static_pointer_cast<ChassisEnterFreeDriveSlot>(shared_from_this());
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
            auto arguments = decodeChassisEnterFreeDriveRequest(request_);
            if (!arguments) {
                // A request the Domain cannot represent is never answered with
                // success.
                refuse(::grpc::Status(::grpc::StatusCode::INVALID_ARGUMENT, "malformed request"));
                return;
            }
            auto self = ::std::static_pointer_cast<ChassisEnterFreeDriveSlot>(shared_from_this());
            // The continuation takes the task rather than its value: a servant that
            // fails without producing one leaves a cancelled task, whose value
            // continuation would never run and whose call would then never be
            // answered.
            servant_->enterFreeDrive().then(
                [weak = ::std::weak_ptr<ChassisEnterFreeDriveSlot>(self)](
                    ::async::task<
                        ::tl::expected<void, ::rosa::Failure<::rosa::hardware::FreeDriveError, ::rosa::TransportError>>>
                        task) {
                    auto self = weak.lock();
                    if (!self || self->finishing_.load())
                        return;
                    try {
                        self->response_ = encodeChassisEnterFreeDriveResponse(task.get());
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
        Done(::std::weak_ptr<ChassisEnterFreeDriveSlot> slot, ::std::shared_ptr<RemoteRuntime> runtime)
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
        ::std::weak_ptr<ChassisEnterFreeDriveSlot> slot_;
        ::std::shared_ptr<RemoteRuntime> runtime_;
    };

    ::std::shared_ptr<ChassisGrpcServantInvoker> service_;
    ::std::shared_ptr<::rosa::hardware::Chassis> servant_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    ::std::shared_ptr<Done> done_;
    ::std::atomic<bool> answering_{false}, ended_{false}, responded_{false}, cancelled_{false}, released_{false};
    ::std::atomic<bool> finishing_{false}, admitted_{false};
    ::grpc::ServerContext context_;
    ::rosa::hardware::grpc::ChassisEnterFreeDriveRequest request_;
    ::rosa::hardware::grpc::ChassisEnterFreeDriveResponse response_;
    ::grpc::ServerAsyncResponseWriter<::rosa::hardware::grpc::ChassisEnterFreeDriveResponse> responder_;
};

// One unary call, from the moment its slot is armed to the moment it is
// answered.
//
// The queue thread only decodes and hands the call on; the servant runs on
// the caller's executor, and the answer is encoded by the continuation of
// the Domain task, so nothing on this path waits for it.
class ChassisGrpcServantInvoker::ChassisParkSlot final : public CompletionHandler {
   public:
    ChassisParkSlot(::std::shared_ptr<ChassisGrpcServantInvoker> service,
                    ::std::shared_ptr<::rosa::hardware::Chassis> servant, ::std::shared_ptr<RemoteRuntime> runtime)
        : service_(service), servant_(::std::move(servant)), runtime_(::std::move(runtime)), responder_(&context_) {
    }

    void arm() {
        auto self = ::std::static_pointer_cast<ChassisParkSlot>(shared_from_this());
        done_ = ::std::make_shared<Done>(self, runtime_);
        runtime_->retain_handler(done_);
        context_.AsyncNotifyWhenDone(done_.get());
        service_->RequestPark(&context_, &request_, &responder_, runtime_->server_queue(), runtime_->server_queue(),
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
                service_->arm_park();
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
            auto self = ::std::static_pointer_cast<ChassisParkSlot>(shared_from_this());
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
            auto arguments = decodeChassisParkRequest(request_);
            if (!arguments) {
                // A request the Domain cannot represent is never answered with
                // success.
                refuse(::grpc::Status(::grpc::StatusCode::INVALID_ARGUMENT, "malformed request"));
                return;
            }
            auto self = ::std::static_pointer_cast<ChassisParkSlot>(shared_from_this());
            // The continuation takes the task rather than its value: a servant that
            // fails without producing one leaves a cancelled task, whose value
            // continuation would never run and whose call would then never be
            // answered.
            servant_->park().then(
                [weak = ::std::weak_ptr<ChassisParkSlot>(self)](
                    ::async::task<
                        ::tl::expected<void, ::rosa::Failure<::rosa::hardware::ParkError, ::rosa::TransportError>>>
                        task) {
                    auto self = weak.lock();
                    if (!self || self->finishing_.load())
                        return;
                    try {
                        self->response_ = encodeChassisParkResponse(task.get());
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
        Done(::std::weak_ptr<ChassisParkSlot> slot, ::std::shared_ptr<RemoteRuntime> runtime)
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
        ::std::weak_ptr<ChassisParkSlot> slot_;
        ::std::shared_ptr<RemoteRuntime> runtime_;
    };

    ::std::shared_ptr<ChassisGrpcServantInvoker> service_;
    ::std::shared_ptr<::rosa::hardware::Chassis> servant_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    ::std::shared_ptr<Done> done_;
    ::std::atomic<bool> answering_{false}, ended_{false}, responded_{false}, cancelled_{false}, released_{false};
    ::std::atomic<bool> finishing_{false}, admitted_{false};
    ::grpc::ServerContext context_;
    ::rosa::hardware::grpc::ChassisParkRequest request_;
    ::rosa::hardware::grpc::ChassisParkResponse response_;
    ::grpc::ServerAsyncResponseWriter<::rosa::hardware::grpc::ChassisParkResponse> responder_;
};

// One unary call, from the moment its slot is armed to the moment it is
// answered.
//
// The queue thread only decodes and hands the call on; the servant runs on
// the caller's executor, and the answer is encoded by the continuation of
// the Domain task, so nothing on this path waits for it.
class ChassisGrpcServantInvoker::ChassisEstopSlot final : public CompletionHandler {
   public:
    ChassisEstopSlot(::std::shared_ptr<ChassisGrpcServantInvoker> service,
                     ::std::shared_ptr<::rosa::hardware::Chassis> servant, ::std::shared_ptr<RemoteRuntime> runtime)
        : service_(service), servant_(::std::move(servant)), runtime_(::std::move(runtime)), responder_(&context_) {
    }

    void arm() {
        auto self = ::std::static_pointer_cast<ChassisEstopSlot>(shared_from_this());
        done_ = ::std::make_shared<Done>(self, runtime_);
        runtime_->retain_handler(done_);
        context_.AsyncNotifyWhenDone(done_.get());
        service_->RequestEstop(&context_, &request_, &responder_, runtime_->server_queue(), runtime_->server_queue(),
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
                service_->arm_estop();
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
            auto self = ::std::static_pointer_cast<ChassisEstopSlot>(shared_from_this());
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
            auto arguments = decodeChassisEstopRequest(request_);
            if (!arguments) {
                // A request the Domain cannot represent is never answered with
                // success.
                refuse(::grpc::Status(::grpc::StatusCode::INVALID_ARGUMENT, "malformed request"));
                return;
            }
            auto self = ::std::static_pointer_cast<ChassisEstopSlot>(shared_from_this());
            // The continuation takes the task rather than its value: a servant that
            // fails without producing one leaves a cancelled task, whose value
            // continuation would never run and whose call would then never be
            // answered.
            servant_->estop().then(
                [weak = ::std::weak_ptr<ChassisEstopSlot>(self)](
                    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>> task) {
                    auto self = weak.lock();
                    if (!self || self->finishing_.load())
                        return;
                    try {
                        self->response_ = encodeChassisEstopResponse(task.get());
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
        Done(::std::weak_ptr<ChassisEstopSlot> slot, ::std::shared_ptr<RemoteRuntime> runtime)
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
        ::std::weak_ptr<ChassisEstopSlot> slot_;
        ::std::shared_ptr<RemoteRuntime> runtime_;
    };

    ::std::shared_ptr<ChassisGrpcServantInvoker> service_;
    ::std::shared_ptr<::rosa::hardware::Chassis> servant_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    ::std::shared_ptr<Done> done_;
    ::std::atomic<bool> answering_{false}, ended_{false}, responded_{false}, cancelled_{false}, released_{false};
    ::std::atomic<bool> finishing_{false}, admitted_{false};
    ::grpc::ServerContext context_;
    ::rosa::hardware::grpc::ChassisEstopRequest request_;
    ::rosa::hardware::grpc::ChassisEstopResponse response_;
    ::grpc::ServerAsyncResponseWriter<::rosa::hardware::grpc::ChassisEstopResponse> responder_;
};

// One unary call, from the moment its slot is armed to the moment it is
// answered.
//
// The queue thread only decodes and hands the call on; the servant runs on
// the caller's executor, and the answer is encoded by the continuation of
// the Domain task, so nothing on this path waits for it.
class ChassisGrpcServantInvoker::ChassisResetEstopSlot final : public CompletionHandler {
   public:
    ChassisResetEstopSlot(::std::shared_ptr<ChassisGrpcServantInvoker> service,
                          ::std::shared_ptr<::rosa::hardware::Chassis> servant,
                          ::std::shared_ptr<RemoteRuntime> runtime)
        : service_(service), servant_(::std::move(servant)), runtime_(::std::move(runtime)), responder_(&context_) {
    }

    void arm() {
        auto self = ::std::static_pointer_cast<ChassisResetEstopSlot>(shared_from_this());
        done_ = ::std::make_shared<Done>(self, runtime_);
        runtime_->retain_handler(done_);
        context_.AsyncNotifyWhenDone(done_.get());
        service_->RequestResetEstop(&context_, &request_, &responder_, runtime_->server_queue(),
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
                service_->arm_resetEstop();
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
            auto self = ::std::static_pointer_cast<ChassisResetEstopSlot>(shared_from_this());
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
            auto arguments = decodeChassisResetEstopRequest(request_);
            if (!arguments) {
                // A request the Domain cannot represent is never answered with
                // success.
                refuse(::grpc::Status(::grpc::StatusCode::INVALID_ARGUMENT, "malformed request"));
                return;
            }
            auto self = ::std::static_pointer_cast<ChassisResetEstopSlot>(shared_from_this());
            // The continuation takes the task rather than its value: a servant that
            // fails without producing one leaves a cancelled task, whose value
            // continuation would never run and whose call would then never be
            // answered.
            servant_->resetEstop().then(
                [weak = ::std::weak_ptr<ChassisResetEstopSlot>(self)](
                    ::async::task<::tl::expected<
                        void, ::rosa::Failure<::rosa::hardware::ResetEstopError, ::rosa::TransportError>>>
                        task) {
                    auto self = weak.lock();
                    if (!self || self->finishing_.load())
                        return;
                    try {
                        self->response_ = encodeChassisResetEstopResponse(task.get());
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
        Done(::std::weak_ptr<ChassisResetEstopSlot> slot, ::std::shared_ptr<RemoteRuntime> runtime)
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
        ::std::weak_ptr<ChassisResetEstopSlot> slot_;
        ::std::shared_ptr<RemoteRuntime> runtime_;
    };

    ::std::shared_ptr<ChassisGrpcServantInvoker> service_;
    ::std::shared_ptr<::rosa::hardware::Chassis> servant_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    ::std::shared_ptr<Done> done_;
    ::std::atomic<bool> answering_{false}, ended_{false}, responded_{false}, cancelled_{false}, released_{false};
    ::std::atomic<bool> finishing_{false}, admitted_{false};
    ::grpc::ServerContext context_;
    ::rosa::hardware::grpc::ChassisResetEstopRequest request_;
    ::rosa::hardware::grpc::ChassisResetEstopResponse response_;
    ::grpc::ServerAsyncResponseWriter<::rosa::hardware::grpc::ChassisResetEstopResponse> responder_;
};

// One unary call, from the moment its slot is armed to the moment it is
// answered.
//
// The queue thread only decodes and hands the call on; the servant runs on
// the caller's executor, and the answer is encoded by the continuation of
// the Domain task, so nothing on this path waits for it.
class ChassisGrpcServantInvoker::ChassisResetOdometrySlot final : public CompletionHandler {
   public:
    ChassisResetOdometrySlot(::std::shared_ptr<ChassisGrpcServantInvoker> service,
                             ::std::shared_ptr<::rosa::hardware::Chassis> servant,
                             ::std::shared_ptr<RemoteRuntime> runtime)
        : service_(service), servant_(::std::move(servant)), runtime_(::std::move(runtime)), responder_(&context_) {
    }

    void arm() {
        auto self = ::std::static_pointer_cast<ChassisResetOdometrySlot>(shared_from_this());
        done_ = ::std::make_shared<Done>(self, runtime_);
        runtime_->retain_handler(done_);
        context_.AsyncNotifyWhenDone(done_.get());
        service_->RequestResetOdometry(&context_, &request_, &responder_, runtime_->server_queue(),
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
                service_->arm_resetOdometry();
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
            auto self = ::std::static_pointer_cast<ChassisResetOdometrySlot>(shared_from_this());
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
            auto arguments = decodeChassisResetOdometryRequest(request_);
            if (!arguments) {
                // A request the Domain cannot represent is never answered with
                // success.
                refuse(::grpc::Status(::grpc::StatusCode::INVALID_ARGUMENT, "malformed request"));
                return;
            }
            auto self = ::std::static_pointer_cast<ChassisResetOdometrySlot>(shared_from_this());
            // The continuation takes the task rather than its value: a servant that
            // fails without producing one leaves a cancelled task, whose value
            // continuation would never run and whose call would then never be
            // answered.
            servant_->resetOdometry(arguments->newPose)
                .then([weak = ::std::weak_ptr<ChassisResetOdometrySlot>(self)](
                          ::async::task<::tl::expected<
                              void, ::rosa::Failure<::rosa::hardware::ResetOdometryError, ::rosa::TransportError>>>
                              task) {
                    auto self = weak.lock();
                    if (!self || self->finishing_.load())
                        return;
                    try {
                        self->response_ = encodeChassisResetOdometryResponse(task.get());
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
        Done(::std::weak_ptr<ChassisResetOdometrySlot> slot, ::std::shared_ptr<RemoteRuntime> runtime)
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
        ::std::weak_ptr<ChassisResetOdometrySlot> slot_;
        ::std::shared_ptr<RemoteRuntime> runtime_;
    };

    ::std::shared_ptr<ChassisGrpcServantInvoker> service_;
    ::std::shared_ptr<::rosa::hardware::Chassis> servant_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    ::std::shared_ptr<Done> done_;
    ::std::atomic<bool> answering_{false}, ended_{false}, responded_{false}, cancelled_{false}, released_{false};
    ::std::atomic<bool> finishing_{false}, admitted_{false};
    ::grpc::ServerContext context_;
    ::rosa::hardware::grpc::ChassisResetOdometryRequest request_;
    ::rosa::hardware::grpc::ChassisResetOdometryResponse response_;
    ::grpc::ServerAsyncResponseWriter<::rosa::hardware::grpc::ChassisResetOdometryResponse> responder_;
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
class ChassisGrpcServantInvoker::ChassisObserveStatusSlot final : public CompletionHandler {
   public:
    ChassisObserveStatusSlot(::std::shared_ptr<ChassisGrpcServantInvoker> service,
                             ::std::shared_ptr<::rosa::hardware::Chassis> servant,
                             ::std::shared_ptr<RemoteRuntime> runtime)
        : service_(service), servant_(::std::move(servant)), runtime_(::std::move(runtime)), writer_(&context_) {
    }

    void arm() {
        // Registered while the slot is still empty: gRPC stores the tag on
        // the context and only reports the end of a call it was given one
        // for before the call started.
        auto self = ::std::static_pointer_cast<ChassisObserveStatusSlot>(shared_from_this());
        done_ = ::std::make_shared<Done>(self, runtime_);
        runtime_->retain_handler(done_);
        context_.AsyncNotifyWhenDone(done_.get());
        {
            ::std::lock_guard<::std::mutex> lock(mutex_);
            ++ops_;
        }
        service_->RequestObserveStatus(&context_, &request_, &writer_, runtime_->server_queue(),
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
            service_->arm_observeStatus();
            auto self = ::std::static_pointer_cast<ChassisObserveStatusSlot>(shared_from_this());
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
            auto self = ::std::weak_ptr<ChassisObserveStatusSlot>(
                ::std::static_pointer_cast<ChassisObserveStatusSlot>(shared_from_this()));
            auto arguments = decodeChassisObserveStatusRequest(request_);
            if (!arguments) {
                finish_with(::grpc::Status(::grpc::StatusCode::INVALID_ARGUMENT, "malformed request"));
                return;
            }
            auto capability = servant_->observeStatus();
            auto subscription = capability.observe(
                [self](const ::rosa::StateSnapshot<::rosa::hardware::ChassisStatus,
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
    void pushSnapshot(
        const ::rosa::StateSnapshot<::rosa::hardware::ChassisStatus, ::rosa::Issue<::rosa::TransportError>>& snapshot) {
        if (snapshot.isCurrent()) {
            push(encodeChassisObserveStatusNotificationCurrent(snapshot.current()));
            return;
        }
        if (snapshot.isUnavailable()) {
            push(encodeChassisObserveStatusNotificationUnavailable(snapshot.unavailableValue().issue));
            return;
        }
        const auto& stale = snapshot.staleValue();
        push(encodeChassisObserveStatusNotificationStale(stale.last(), stale.issue));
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
    void push(::rosa::hardware::grpc::ChassisObserveStatusNotification notification) {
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
        ::rosa::hardware::grpc::ChassisObserveStatusNotification next;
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
        Done(::std::weak_ptr<ChassisObserveStatusSlot> slot, ::std::shared_ptr<RemoteRuntime> runtime)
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
        ::std::weak_ptr<ChassisObserveStatusSlot> slot_;
        ::std::shared_ptr<RemoteRuntime> runtime_;
    };

    ::std::shared_ptr<ChassisGrpcServantInvoker> service_;
    ::std::shared_ptr<::rosa::hardware::Chassis> servant_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    ::grpc::ServerContext context_;
    ::rosa::hardware::grpc::ChassisObserveStatusRequest request_;
    ::grpc::ServerAsyncWriter<::rosa::hardware::grpc::ChassisObserveStatusNotification> writer_;
    ::std::shared_ptr<Done> done_;
    ::rosa::Subscription subscription_;
    ::std::mutex mutex_;
    ::std::deque<::rosa::hardware::grpc::ChassisObserveStatusNotification> pending_;
    ::rosa::hardware::grpc::ChassisObserveStatusNotification outgoing_;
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
class ChassisGrpcServantInvoker::ChassisObserveOdometrySlot final : public CompletionHandler {
   public:
    ChassisObserveOdometrySlot(::std::shared_ptr<ChassisGrpcServantInvoker> service,
                               ::std::shared_ptr<::rosa::hardware::Chassis> servant,
                               ::std::shared_ptr<RemoteRuntime> runtime)
        : service_(service), servant_(::std::move(servant)), runtime_(::std::move(runtime)), writer_(&context_) {
    }

    void arm() {
        // Registered while the slot is still empty: gRPC stores the tag on
        // the context and only reports the end of a call it was given one
        // for before the call started.
        auto self = ::std::static_pointer_cast<ChassisObserveOdometrySlot>(shared_from_this());
        done_ = ::std::make_shared<Done>(self, runtime_);
        runtime_->retain_handler(done_);
        context_.AsyncNotifyWhenDone(done_.get());
        {
            ::std::lock_guard<::std::mutex> lock(mutex_);
            ++ops_;
        }
        service_->RequestObserveOdometry(&context_, &request_, &writer_, runtime_->server_queue(),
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
            service_->arm_observeOdometry();
            auto self = ::std::static_pointer_cast<ChassisObserveOdometrySlot>(shared_from_this());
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
            auto self = ::std::weak_ptr<ChassisObserveOdometrySlot>(
                ::std::static_pointer_cast<ChassisObserveOdometrySlot>(shared_from_this()));
            auto arguments = decodeChassisObserveOdometryRequest(request_);
            if (!arguments) {
                finish_with(::grpc::Status(::grpc::StatusCode::INVALID_ARGUMENT, "malformed request"));
                return;
            }
            auto capability = servant_->observeOdometry();
            auto subscription = capability.observe(
                [self](const ::rosa::StateSnapshot<::rosa::hardware::Odometry, ::rosa::Issue<::rosa::TransportError>>&
                           snapshot) {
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
    void pushSnapshot(
        const ::rosa::StateSnapshot<::rosa::hardware::Odometry, ::rosa::Issue<::rosa::TransportError>>& snapshot) {
        if (snapshot.isCurrent()) {
            push(encodeChassisObserveOdometryNotificationCurrent(snapshot.current()));
            return;
        }
        if (snapshot.isUnavailable()) {
            push(encodeChassisObserveOdometryNotificationUnavailable(snapshot.unavailableValue().issue));
            return;
        }
        const auto& stale = snapshot.staleValue();
        push(encodeChassisObserveOdometryNotificationStale(stale.last(), stale.issue));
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
    void push(::rosa::hardware::grpc::ChassisObserveOdometryNotification notification) {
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
        ::rosa::hardware::grpc::ChassisObserveOdometryNotification next;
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
        Done(::std::weak_ptr<ChassisObserveOdometrySlot> slot, ::std::shared_ptr<RemoteRuntime> runtime)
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
        ::std::weak_ptr<ChassisObserveOdometrySlot> slot_;
        ::std::shared_ptr<RemoteRuntime> runtime_;
    };

    ::std::shared_ptr<ChassisGrpcServantInvoker> service_;
    ::std::shared_ptr<::rosa::hardware::Chassis> servant_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    ::grpc::ServerContext context_;
    ::rosa::hardware::grpc::ChassisObserveOdometryRequest request_;
    ::grpc::ServerAsyncWriter<::rosa::hardware::grpc::ChassisObserveOdometryNotification> writer_;
    ::std::shared_ptr<Done> done_;
    ::rosa::Subscription subscription_;
    ::std::mutex mutex_;
    ::std::deque<::rosa::hardware::grpc::ChassisObserveOdometryNotification> pending_;
    ::rosa::hardware::grpc::ChassisObserveOdometryNotification outgoing_;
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

ChassisGrpcServantInvoker::ChassisGrpcServantInvoker(::std::shared_ptr<::rosa::hardware::Chassis> servant,
                                                     ::grpc::ServerBuilder& builder,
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
ChassisGrpcServantInvoker::~ChassisGrpcServantInvoker() = default;

// Arms one slot per member.  A `Request*` slot is armed on the server
// the service is attached to, and attaching happens when the server is
// built, so this runs once the server is running.
void ChassisGrpcServantInvoker::start() {
    arm_getDeviceInfo();
    arm_drive();
    arm_stop();
    arm_enterFreeDrive();
    arm_park();
    arm_estop();
    arm_resetEstop();
    arm_resetOdometry();
    arm_observeStatus();
    arm_observeOdometry();
}

// Arms one slot for the next call.  Every completion arms the next, so
// there is always one waiting.
void ChassisGrpcServantInvoker::arm_getDeviceInfo() {
    // A slot armed after the queues shut down would never complete, and
    // the operation holding it would never be released.
    if (runtime_->stopping())
        return;
    auto operation = ::std::make_shared<ChassisGetDeviceInfoSlot>(shared_from_this(), servant_, runtime_);
    runtime_->retain_handler(operation);
    operation->arm();
}

// Arms one slot for the next call.  Every completion arms the next, so
// there is always one waiting.
void ChassisGrpcServantInvoker::arm_drive() {
    // A slot armed after the queues shut down would never complete, and
    // the operation holding it would never be released.
    if (runtime_->stopping())
        return;
    auto operation = ::std::make_shared<ChassisDriveSlot>(shared_from_this(), servant_, runtime_);
    runtime_->retain_handler(operation);
    operation->arm();
}

// Arms one slot for the next call.  Every completion arms the next, so
// there is always one waiting.
void ChassisGrpcServantInvoker::arm_stop() {
    // A slot armed after the queues shut down would never complete, and
    // the operation holding it would never be released.
    if (runtime_->stopping())
        return;
    auto operation = ::std::make_shared<ChassisStopSlot>(shared_from_this(), servant_, runtime_);
    runtime_->retain_handler(operation);
    operation->arm();
}

// Arms one slot for the next call.  Every completion arms the next, so
// there is always one waiting.
void ChassisGrpcServantInvoker::arm_enterFreeDrive() {
    // A slot armed after the queues shut down would never complete, and
    // the operation holding it would never be released.
    if (runtime_->stopping())
        return;
    auto operation = ::std::make_shared<ChassisEnterFreeDriveSlot>(shared_from_this(), servant_, runtime_);
    runtime_->retain_handler(operation);
    operation->arm();
}

// Arms one slot for the next call.  Every completion arms the next, so
// there is always one waiting.
void ChassisGrpcServantInvoker::arm_park() {
    // A slot armed after the queues shut down would never complete, and
    // the operation holding it would never be released.
    if (runtime_->stopping())
        return;
    auto operation = ::std::make_shared<ChassisParkSlot>(shared_from_this(), servant_, runtime_);
    runtime_->retain_handler(operation);
    operation->arm();
}

// Arms one slot for the next call.  Every completion arms the next, so
// there is always one waiting.
void ChassisGrpcServantInvoker::arm_estop() {
    // A slot armed after the queues shut down would never complete, and
    // the operation holding it would never be released.
    if (runtime_->stopping())
        return;
    auto operation = ::std::make_shared<ChassisEstopSlot>(shared_from_this(), servant_, runtime_);
    runtime_->retain_handler(operation);
    operation->arm();
}

// Arms one slot for the next call.  Every completion arms the next, so
// there is always one waiting.
void ChassisGrpcServantInvoker::arm_resetEstop() {
    // A slot armed after the queues shut down would never complete, and
    // the operation holding it would never be released.
    if (runtime_->stopping())
        return;
    auto operation = ::std::make_shared<ChassisResetEstopSlot>(shared_from_this(), servant_, runtime_);
    runtime_->retain_handler(operation);
    operation->arm();
}

// Arms one slot for the next call.  Every completion arms the next, so
// there is always one waiting.
void ChassisGrpcServantInvoker::arm_resetOdometry() {
    // A slot armed after the queues shut down would never complete, and
    // the operation holding it would never be released.
    if (runtime_->stopping())
        return;
    auto operation = ::std::make_shared<ChassisResetOdometrySlot>(shared_from_this(), servant_, runtime_);
    runtime_->retain_handler(operation);
    operation->arm();
}

// Arms one slot for the next call.  A member keeps one listener
// outstanding, so a call is accepted while the one before it is still
// being served.
void ChassisGrpcServantInvoker::arm_observeStatus() {
    // A slot armed after the queues shut down would never complete, and
    // the operation holding it would never be released.
    if (runtime_->stopping())
        return;
    auto operation = ::std::make_shared<ChassisObserveStatusSlot>(shared_from_this(), servant_, runtime_);
    runtime_->retain_handler(operation);
    operation->arm();
}

// Arms one slot for the next call.  A member keeps one listener
// outstanding, so a call is accepted while the one before it is still
// being served.
void ChassisGrpcServantInvoker::arm_observeOdometry() {
    // A slot armed after the queues shut down would never complete, and
    // the operation holding it would never be released.
    if (runtime_->stopping())
        return;
    auto operation = ::std::make_shared<ChassisObserveOdometrySlot>(shared_from_this(), servant_, runtime_);
    runtime_->retain_handler(operation);
    operation->arm();
}
} // namespace rosa::hardware::detail
