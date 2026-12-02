// ts2x-generated: DO NOT EDIT.
#include "rosa/service/detail/ServiceResolverGrpcServantInvoker.h"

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

#include "rosa/service/detail/ServiceCodec.h"
#include "rosa/service/grpc/service.grpc.pb.h"

namespace rosa::service::detail {

// One unary call, from the moment its slot is armed to the moment it is
// answered.
//
// The queue thread only decodes and hands the call on; the servant runs on
// the caller's executor, and the answer is encoded by the continuation of
// the Domain task, so nothing on this path waits for it.
class ServiceResolverGrpcServantInvoker::ServiceResolverResolveServicesSlot final : public CompletionHandler {
   public:
    ServiceResolverResolveServicesSlot(::std::shared_ptr<ServiceResolverGrpcServantInvoker> service,
                                       ::std::shared_ptr<::rosa::service::ServiceResolver> servant,
                                       ::std::shared_ptr<RemoteRuntime> runtime)
        : service_(service), servant_(::std::move(servant)), runtime_(::std::move(runtime)), responder_(&context_) {
    }

    void arm() {
        auto self = ::std::static_pointer_cast<ServiceResolverResolveServicesSlot>(shared_from_this());
        done_ = ::std::make_shared<Done>(self, runtime_);
        runtime_->retain_handler(done_);
        context_.AsyncNotifyWhenDone(done_.get());
        service_->RequestResolveServices(&context_, &request_, &responder_, runtime_->server_queue(),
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
                service_->arm_resolveServices();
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
            auto self = ::std::static_pointer_cast<ServiceResolverResolveServicesSlot>(shared_from_this());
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
            auto arguments = decodeServiceResolverResolveServicesRequest(request_);
            if (!arguments) {
                // A request the Domain cannot represent is never answered with
                // success.
                refuse(::grpc::Status(::grpc::StatusCode::INVALID_ARGUMENT, "malformed request"));
                return;
            }
            auto self = ::std::static_pointer_cast<ServiceResolverResolveServicesSlot>(shared_from_this());
            // The continuation takes the task rather than its value: a servant that
            // fails without producing one leaves a cancelled task, whose value
            // continuation would never run and whose call would then never be
            // answered.
            servant_->resolveServices(arguments->key)
                .then([weak = ::std::weak_ptr<ServiceResolverResolveServicesSlot>(self)](
                          ::async::task<
                              ::tl::expected<::std::vector<::rosa::service::ServiceDescriptor>,
                                             ::rosa::Failure<::rosa::service::ResolveError, ::rosa::TransportError>>>
                              task) {
                    auto self = weak.lock();
                    if (!self || self->finishing_.load())
                        return;
                    try {
                        self->response_ = encodeServiceResolverResolveServicesResponse(task.get());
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
        Done(::std::weak_ptr<ServiceResolverResolveServicesSlot> slot, ::std::shared_ptr<RemoteRuntime> runtime)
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
        ::std::weak_ptr<ServiceResolverResolveServicesSlot> slot_;
        ::std::shared_ptr<RemoteRuntime> runtime_;
    };

    ::std::shared_ptr<ServiceResolverGrpcServantInvoker> service_;
    ::std::shared_ptr<::rosa::service::ServiceResolver> servant_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    ::std::shared_ptr<Done> done_;
    ::std::atomic<bool> answering_{false}, ended_{false}, responded_{false}, cancelled_{false}, released_{false};
    ::std::atomic<bool> finishing_{false}, admitted_{false};
    ::grpc::ServerContext context_;
    ::rosa::service::grpc::ServiceResolverResolveServicesRequest request_;
    ::rosa::service::grpc::ServiceResolverResolveServicesResponse response_;
    ::grpc::ServerAsyncResponseWriter<::rosa::service::grpc::ServiceResolverResolveServicesResponse> responder_;
};

ServiceResolverGrpcServantInvoker::ServiceResolverGrpcServantInvoker(
    ::std::shared_ptr<::rosa::service::ServiceResolver> servant, ::grpc::ServerBuilder& builder,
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
ServiceResolverGrpcServantInvoker::~ServiceResolverGrpcServantInvoker() = default;

// Arms one slot per member.  A `Request*` slot is armed on the server
// the service is attached to, and attaching happens when the server is
// built, so this runs once the server is running.
void ServiceResolverGrpcServantInvoker::start() {
    arm_resolveServices();
}

// Arms one slot for the next call.  Every completion arms the next, so
// there is always one waiting.
void ServiceResolverGrpcServantInvoker::arm_resolveServices() {
    // A slot armed after the queues shut down would never complete, and
    // the operation holding it would never be released.
    if (runtime_->stopping())
        return;
    auto operation = ::std::make_shared<ServiceResolverResolveServicesSlot>(shared_from_this(), servant_, runtime_);
    runtime_->retain_handler(operation);
    operation->arm();
}
} // namespace rosa::service::detail
