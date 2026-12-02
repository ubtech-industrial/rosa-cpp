// ts2x-generated: DO NOT EDIT.
#include "rosa/behavior/detail/SkillRegistryGrpcProxy.h"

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
class SkillRegistryRegisterSkillsCall final : public CompletionHandler {
   public:
    SkillRegistryRegisterSkillsCall(const ::std::shared_ptr<::rosa::behavior::grpc::SkillRegistry::Stub>& stub,
                                    const ::std::shared_ptr<RemoteRuntime>& runtime,
                                    ::rosa::behavior::grpc::SkillRegistryRegisterSkillsRequest request,
                                    ::std::shared_ptr<ClientResources> calls)
        : stub_(stub), runtime_(runtime), calls_(::std::move(calls)), request_(::std::move(request)) {
    }

    ::async::task<::tl::expected<
        ::std::string, ::rosa::Failure<::rosa::behavior::detail::RegisterSkillsError, ::rosa::TransportError>>>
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
            event_.set(::tl::expected<::std::string, ::rosa::Failure<::rosa::behavior::detail::RegisterSkillsError,
                                                                     ::rosa::TransportError>>(
                ::tl::unexpected(
                    as_failure<::rosa::Failure<::rosa::behavior::detail::RegisterSkillsError, ::rosa::TransportError>>(
                        TransportFailure(
                            exhausted ? ::rosa::TransportError::kResourceExhausted : ::rosa::TransportError::kCancelled,
                            exhausted ? 8 : 1, exhausted ? "client unary capacity exceeded" : "client closed")))));
            return task;
        }
        runtime_->configure_unary(context_);
        reader_ = stub_->AsyncRegisterSkills(&context_, request_, runtime_->client_queue());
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
                auto decoded = decodeSkillRegistryRegisterSkillsResponse(response_);
                if (decoded) {
                    event_.set(::std::move(*decoded));
                } else {
                    event_.set(
                        ::tl::expected<::std::string, ::rosa::Failure<::rosa::behavior::detail::RegisterSkillsError,
                                                                      ::rosa::TransportError>>(
                            ::tl::unexpected(as_failure<::rosa::Failure<::rosa::behavior::detail::RegisterSkillsError,
                                                                        ::rosa::TransportError>>(decoded.error()))));
                }
            } else {
                event_.set(::tl::expected<::std::string, ::rosa::Failure<::rosa::behavior::detail::RegisterSkillsError,
                                                                         ::rosa::TransportError>>(
                    ::tl::unexpected(
                        as_failure<
                            ::rosa::Failure<::rosa::behavior::detail::RegisterSkillsError, ::rosa::TransportError>>(
                            map_transport_status(status_.error_code(), status_.error_message())))));
            }
        } catch (...) {
            event_.set_exception(::std::current_exception());
        }
    }

   private:
    ::std::shared_ptr<::rosa::behavior::grpc::SkillRegistry::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    // The event that completes the task `start` handed out.
    ::async::event_task<::tl::expected<
        ::std::string, ::rosa::Failure<::rosa::behavior::detail::RegisterSkillsError, ::rosa::TransportError>>>
        event_;
    ::std::shared_ptr<ClientResources> calls_;
    ::grpc::ClientContext context_;
    ::rosa::behavior::grpc::SkillRegistryRegisterSkillsRequest request_;
    ::rosa::behavior::grpc::SkillRegistryRegisterSkillsResponse response_;
    ::grpc::Status status_;
    ::std::unique_ptr<::grpc::ClientAsyncResponseReader<::rosa::behavior::grpc::SkillRegistryRegisterSkillsResponse>>
        reader_;
};

// One unary call.
//
// The Domain value is fulfilled from the call's own completion event, so
// the event is owned here rather than by the caller's stack.
class SkillRegistryResumeSessionCall final : public CompletionHandler {
   public:
    SkillRegistryResumeSessionCall(const ::std::shared_ptr<::rosa::behavior::grpc::SkillRegistry::Stub>& stub,
                                   const ::std::shared_ptr<RemoteRuntime>& runtime,
                                   ::rosa::behavior::grpc::SkillRegistryResumeSessionRequest request,
                                   ::std::shared_ptr<ClientResources> calls)
        : stub_(stub), runtime_(runtime), calls_(::std::move(calls)), request_(::std::move(request)) {
    }

    ::async::task<::tl::expected<
        ::std::string, ::rosa::Failure<::rosa::behavior::detail::ResumeSkillHostSessionError, ::rosa::TransportError>>>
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
                ::tl::expected<::std::string, ::rosa::Failure<::rosa::behavior::detail::ResumeSkillHostSessionError,
                                                              ::rosa::TransportError>>(
                    ::tl::unexpected(as_failure<::rosa::Failure<::rosa::behavior::detail::ResumeSkillHostSessionError,
                                                                ::rosa::TransportError>>(
                        TransportFailure(
                            exhausted ? ::rosa::TransportError::kResourceExhausted : ::rosa::TransportError::kCancelled,
                            exhausted ? 8 : 1, exhausted ? "client unary capacity exceeded" : "client closed")))));
            return task;
        }
        runtime_->configure_unary(context_);
        reader_ = stub_->AsyncResumeSession(&context_, request_, runtime_->client_queue());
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
                auto decoded = decodeSkillRegistryResumeSessionResponse(response_);
                if (decoded) {
                    event_.set(::std::move(*decoded));
                } else {
                    event_.set(::tl::expected<::std::string,
                                              ::rosa::Failure<::rosa::behavior::detail::ResumeSkillHostSessionError,
                                                              ::rosa::TransportError>>(
                        ::tl::unexpected(
                            as_failure<::rosa::Failure<::rosa::behavior::detail::ResumeSkillHostSessionError,
                                                       ::rosa::TransportError>>(decoded.error()))));
                }
            } else {
                event_.set(
                    ::tl::expected<::std::string, ::rosa::Failure<::rosa::behavior::detail::ResumeSkillHostSessionError,
                                                                  ::rosa::TransportError>>(
                        ::tl::unexpected(
                            as_failure<::rosa::Failure<::rosa::behavior::detail::ResumeSkillHostSessionError,
                                                       ::rosa::TransportError>>(
                                map_transport_status(status_.error_code(), status_.error_message())))));
            }
        } catch (...) {
            event_.set_exception(::std::current_exception());
        }
    }

   private:
    ::std::shared_ptr<::rosa::behavior::grpc::SkillRegistry::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    // The event that completes the task `start` handed out.
    ::async::event_task<::tl::expected<
        ::std::string, ::rosa::Failure<::rosa::behavior::detail::ResumeSkillHostSessionError, ::rosa::TransportError>>>
        event_;
    ::std::shared_ptr<ClientResources> calls_;
    ::grpc::ClientContext context_;
    ::rosa::behavior::grpc::SkillRegistryResumeSessionRequest request_;
    ::rosa::behavior::grpc::SkillRegistryResumeSessionResponse response_;
    ::grpc::Status status_;
    ::std::unique_ptr<::grpc::ClientAsyncResponseReader<::rosa::behavior::grpc::SkillRegistryResumeSessionResponse>>
        reader_;
};

// One unary call.
//
// The Domain value is fulfilled from the call's own completion event, so
// the event is owned here rather than by the caller's stack.
class SkillRegistryUnregisterSkillsCall final : public CompletionHandler {
   public:
    SkillRegistryUnregisterSkillsCall(const ::std::shared_ptr<::rosa::behavior::grpc::SkillRegistry::Stub>& stub,
                                      const ::std::shared_ptr<RemoteRuntime>& runtime,
                                      ::rosa::behavior::grpc::SkillRegistryUnregisterSkillsRequest request,
                                      ::std::shared_ptr<ClientResources> calls)
        : stub_(stub), runtime_(runtime), calls_(::std::move(calls)), request_(::std::move(request)) {
    }

    ::async::task<
        ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::UnregisterSkillsError, ::rosa::TransportError>>>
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
                       void, ::rosa::Failure<::rosa::behavior::detail::UnregisterSkillsError, ::rosa::TransportError>>(
                ::tl::unexpected(
                    as_failure<
                        ::rosa::Failure<::rosa::behavior::detail::UnregisterSkillsError, ::rosa::TransportError>>(
                        TransportFailure(
                            exhausted ? ::rosa::TransportError::kResourceExhausted : ::rosa::TransportError::kCancelled,
                            exhausted ? 8 : 1, exhausted ? "client unary capacity exceeded" : "client closed")))));
            return task;
        }
        runtime_->configure_unary(context_);
        reader_ = stub_->AsyncUnregisterSkills(&context_, request_, runtime_->client_queue());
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
                auto decoded = decodeSkillRegistryUnregisterSkillsResponse(response_);
                if (decoded) {
                    event_.set(::std::move(*decoded));
                } else {
                    event_.set(::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::UnregisterSkillsError,
                                                                    ::rosa::TransportError>>(
                        ::tl::unexpected(as_failure<::rosa::Failure<::rosa::behavior::detail::UnregisterSkillsError,
                                                                    ::rosa::TransportError>>(decoded.error()))));
                }
            } else {
                event_.set(
                    ::tl::expected<
                        void, ::rosa::Failure<::rosa::behavior::detail::UnregisterSkillsError, ::rosa::TransportError>>(
                        ::tl::unexpected(as_failure<::rosa::Failure<::rosa::behavior::detail::UnregisterSkillsError,
                                                                    ::rosa::TransportError>>(
                            map_transport_status(status_.error_code(), status_.error_message())))));
            }
        } catch (...) {
            event_.set_exception(::std::current_exception());
        }
    }

   private:
    ::std::shared_ptr<::rosa::behavior::grpc::SkillRegistry::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    // The event that completes the task `start` handed out.
    ::async::event_task<
        ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::UnregisterSkillsError, ::rosa::TransportError>>>
        event_;
    ::std::shared_ptr<ClientResources> calls_;
    ::grpc::ClientContext context_;
    ::rosa::behavior::grpc::SkillRegistryUnregisterSkillsRequest request_;
    ::rosa::behavior::grpc::SkillRegistryUnregisterSkillsResponse response_;
    ::grpc::Status status_;
    ::std::unique_ptr<::grpc::ClientAsyncResponseReader<::rosa::behavior::grpc::SkillRegistryUnregisterSkillsResponse>>
        reader_;
};

} // namespace

// Everything one proxy owns: the connection it was given, the stub built
// from it, the runtime its completions arrive on, and one shared state per
// capability.  Capability members are prefixed so that a capability cannot
// be named into a collision with the three fixed ones.
struct SkillRegistryGrpcProxy::Impl final {
    Impl(::std::shared_ptr<::grpc::Channel> channel, ::std::shared_ptr<RemoteRuntime> runtime,
         ::std::shared_ptr<ClientResources> calls)
        : channel_(::std::move(channel)),
          stub_(::rosa::behavior::grpc::SkillRegistry::NewStub(channel_)),
          runtime_(::std::move(runtime)),
          calls_(::std::move(calls)) {
        (void)stub_;
    }

    ::std::shared_ptr<::grpc::Channel> channel_;
    ::std::shared_ptr<::rosa::behavior::grpc::SkillRegistry::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    ::std::shared_ptr<ClientResources> calls_;
};

SkillRegistryGrpcProxy::SkillRegistryGrpcProxy(::std::shared_ptr<::grpc::Channel> channel,
                                               ::std::shared_ptr<RemoteRuntime> runtime)
    : SkillRegistryGrpcProxy(channel, runtime, ::std::make_shared<ClientResources>(runtime->max_client_unary())) {
}

SkillRegistryGrpcProxy::SkillRegistryGrpcProxy(::std::shared_ptr<::grpc::Channel> channel,
                                               ::std::shared_ptr<RemoteRuntime> runtime,
                                               ::std::shared_ptr<ClientResources> calls)
    : impl_(::std::make_unique<Impl>(::std::move(channel), ::std::move(runtime), ::std::move(calls))) {
    if (impl_->runtime_->client_queue() == nullptr) {
        throw ::std::invalid_argument("a proxy needs a runtime with a client completion queue");
    }
}

// The capabilities are owned by the shared states this drops, and each of
// those cancels its own connection on the way out.
SkillRegistryGrpcProxy::~SkillRegistryGrpcProxy() {
    impl_->calls_->close_unary();
}

::async::task<::tl::expected<::std::string,
                             ::rosa::Failure<::rosa::behavior::detail::RegisterSkillsError, ::rosa::TransportError>>>
SkillRegistryGrpcProxy::registerSkills(::std::vector<::rosa::behavior::QualifiedSkillMetadata> skills) {
    SkillRegistryRegisterSkillsRequestArguments arguments;
    arguments.skills = skills;
    auto call = ::std::make_shared<SkillRegistryRegisterSkillsCall>(
        impl_->stub_, impl_->runtime_, encodeSkillRegistryRegisterSkillsRequest(arguments), impl_->calls_);
    impl_->runtime_->retain_handler(call);
    return call->start();
}

::async::task<::tl::expected<
    ::std::string, ::rosa::Failure<::rosa::behavior::detail::ResumeSkillHostSessionError, ::rosa::TransportError>>>
SkillRegistryGrpcProxy::resumeSession(::rosa::behavior::SkillHostSessionId sessionId) {
    SkillRegistryResumeSessionRequestArguments arguments;
    arguments.sessionId = sessionId;
    auto call = ::std::make_shared<SkillRegistryResumeSessionCall>(
        impl_->stub_, impl_->runtime_, encodeSkillRegistryResumeSessionRequest(arguments), impl_->calls_);
    impl_->runtime_->retain_handler(call);
    return call->start();
}

::async::task<
    ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::UnregisterSkillsError, ::rosa::TransportError>>>
SkillRegistryGrpcProxy::unregisterSkills(::rosa::behavior::SkillHostSessionId sessionId) {
    SkillRegistryUnregisterSkillsRequestArguments arguments;
    arguments.sessionId = sessionId;
    auto call = ::std::make_shared<SkillRegistryUnregisterSkillsCall>(
        impl_->stub_, impl_->runtime_, encodeSkillRegistryUnregisterSkillsRequest(arguments), impl_->calls_);
    impl_->runtime_->retain_handler(call);
    return call->start();
}

} // namespace rosa::behavior::detail
