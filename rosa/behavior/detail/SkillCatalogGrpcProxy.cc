// ts2x-generated: DO NOT EDIT.
#include "rosa/behavior/detail/SkillCatalogGrpcProxy.h"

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
class SkillCatalogListSkillsCall final : public CompletionHandler {
   public:
    SkillCatalogListSkillsCall(const ::std::shared_ptr<::rosa::behavior::grpc::SkillCatalog::Stub>& stub,
                               const ::std::shared_ptr<RemoteRuntime>& runtime,
                               ::rosa::behavior::grpc::SkillCatalogListSkillsRequest request,
                               ::std::shared_ptr<ClientResources> calls)
        : stub_(stub), runtime_(runtime), calls_(::std::move(calls)), request_(::std::move(request)) {
    }

    ::async::task<::tl::expected<::std::vector<::rosa::behavior::QualifiedSkillMetadata>,
                                 ::rosa::Failure<::rosa::TransportError>>>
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
            event_.set(::tl::expected<::std::vector<::rosa::behavior::QualifiedSkillMetadata>,
                                      ::rosa::Failure<::rosa::TransportError>>(
                ::tl::unexpected(as_failure<::rosa::Failure<::rosa::TransportError>>(TransportFailure(
                    exhausted ? ::rosa::TransportError::kResourceExhausted : ::rosa::TransportError::kCancelled,
                    exhausted ? 8 : 1, exhausted ? "client unary capacity exceeded" : "client closed")))));
            return task;
        }
        runtime_->configure_unary(context_);
        reader_ = stub_->AsyncListSkills(&context_, request_, runtime_->client_queue());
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
                auto decoded = decodeSkillCatalogListSkillsResponse(response_);
                if (decoded) {
                    event_.set(::std::move(*decoded));
                } else {
                    event_.set(::tl::expected<::std::vector<::rosa::behavior::QualifiedSkillMetadata>,
                                              ::rosa::Failure<::rosa::TransportError>>(
                        ::tl::unexpected(as_failure<::rosa::Failure<::rosa::TransportError>>(decoded.error()))));
                }
            } else {
                event_.set(::tl::expected<::std::vector<::rosa::behavior::QualifiedSkillMetadata>,
                                          ::rosa::Failure<::rosa::TransportError>>(
                    ::tl::unexpected(as_failure<::rosa::Failure<::rosa::TransportError>>(
                        map_transport_status(status_.error_code(), status_.error_message())))));
            }
        } catch (...) {
            event_.set_exception(::std::current_exception());
        }
    }

   private:
    ::std::shared_ptr<::rosa::behavior::grpc::SkillCatalog::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    // The event that completes the task `start` handed out.
    ::async::event_task<::tl::expected<::std::vector<::rosa::behavior::QualifiedSkillMetadata>,
                                       ::rosa::Failure<::rosa::TransportError>>>
        event_;
    ::std::shared_ptr<ClientResources> calls_;
    ::grpc::ClientContext context_;
    ::rosa::behavior::grpc::SkillCatalogListSkillsRequest request_;
    ::rosa::behavior::grpc::SkillCatalogListSkillsResponse response_;
    ::grpc::Status status_;
    ::std::unique_ptr<::grpc::ClientAsyncResponseReader<::rosa::behavior::grpc::SkillCatalogListSkillsResponse>>
        reader_;
};

// One unary call.
//
// The Domain value is fulfilled from the call's own completion event, so
// the event is owned here rather than by the caller's stack.
class SkillCatalogListSkillVersionsCall final : public CompletionHandler {
   public:
    SkillCatalogListSkillVersionsCall(const ::std::shared_ptr<::rosa::behavior::grpc::SkillCatalog::Stub>& stub,
                                      const ::std::shared_ptr<RemoteRuntime>& runtime,
                                      ::rosa::behavior::grpc::SkillCatalogListSkillVersionsRequest request,
                                      ::std::shared_ptr<ClientResources> calls)
        : stub_(stub), runtime_(runtime), calls_(::std::move(calls)), request_(::std::move(request)) {
    }

    ::async::task<::tl::expected<::std::vector<::rosa::behavior::QualifiedSkillMetadata>,
                                 ::rosa::Failure<::rosa::TransportError>>>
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
            event_.set(::tl::expected<::std::vector<::rosa::behavior::QualifiedSkillMetadata>,
                                      ::rosa::Failure<::rosa::TransportError>>(
                ::tl::unexpected(as_failure<::rosa::Failure<::rosa::TransportError>>(TransportFailure(
                    exhausted ? ::rosa::TransportError::kResourceExhausted : ::rosa::TransportError::kCancelled,
                    exhausted ? 8 : 1, exhausted ? "client unary capacity exceeded" : "client closed")))));
            return task;
        }
        runtime_->configure_unary(context_);
        reader_ = stub_->AsyncListSkillVersions(&context_, request_, runtime_->client_queue());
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
                auto decoded = decodeSkillCatalogListSkillVersionsResponse(response_);
                if (decoded) {
                    event_.set(::std::move(*decoded));
                } else {
                    event_.set(::tl::expected<::std::vector<::rosa::behavior::QualifiedSkillMetadata>,
                                              ::rosa::Failure<::rosa::TransportError>>(
                        ::tl::unexpected(as_failure<::rosa::Failure<::rosa::TransportError>>(decoded.error()))));
                }
            } else {
                event_.set(::tl::expected<::std::vector<::rosa::behavior::QualifiedSkillMetadata>,
                                          ::rosa::Failure<::rosa::TransportError>>(
                    ::tl::unexpected(as_failure<::rosa::Failure<::rosa::TransportError>>(
                        map_transport_status(status_.error_code(), status_.error_message())))));
            }
        } catch (...) {
            event_.set_exception(::std::current_exception());
        }
    }

   private:
    ::std::shared_ptr<::rosa::behavior::grpc::SkillCatalog::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    // The event that completes the task `start` handed out.
    ::async::event_task<::tl::expected<::std::vector<::rosa::behavior::QualifiedSkillMetadata>,
                                       ::rosa::Failure<::rosa::TransportError>>>
        event_;
    ::std::shared_ptr<ClientResources> calls_;
    ::grpc::ClientContext context_;
    ::rosa::behavior::grpc::SkillCatalogListSkillVersionsRequest request_;
    ::rosa::behavior::grpc::SkillCatalogListSkillVersionsResponse response_;
    ::grpc::Status status_;
    ::std::unique_ptr<::grpc::ClientAsyncResponseReader<::rosa::behavior::grpc::SkillCatalogListSkillVersionsResponse>>
        reader_;
};

// One unary call.
//
// The Domain value is fulfilled from the call's own completion event, so
// the event is owned here rather than by the caller's stack.
class SkillCatalogGetSkillCall final : public CompletionHandler {
   public:
    SkillCatalogGetSkillCall(const ::std::shared_ptr<::rosa::behavior::grpc::SkillCatalog::Stub>& stub,
                             const ::std::shared_ptr<RemoteRuntime>& runtime,
                             ::rosa::behavior::grpc::SkillCatalogGetSkillRequest request,
                             ::std::shared_ptr<ClientResources> calls)
        : stub_(stub), runtime_(runtime), calls_(::std::move(calls)), request_(::std::move(request)) {
    }

    ::async::task<::tl::expected<::tl::optional<::rosa::behavior::QualifiedSkillMetadata>,
                                 ::rosa::Failure<::rosa::TransportError>>>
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
            event_.set(::tl::expected<::tl::optional<::rosa::behavior::QualifiedSkillMetadata>,
                                      ::rosa::Failure<::rosa::TransportError>>(
                ::tl::unexpected(as_failure<::rosa::Failure<::rosa::TransportError>>(TransportFailure(
                    exhausted ? ::rosa::TransportError::kResourceExhausted : ::rosa::TransportError::kCancelled,
                    exhausted ? 8 : 1, exhausted ? "client unary capacity exceeded" : "client closed")))));
            return task;
        }
        runtime_->configure_unary(context_);
        reader_ = stub_->AsyncGetSkill(&context_, request_, runtime_->client_queue());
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
                auto decoded = decodeSkillCatalogGetSkillResponse(response_);
                if (decoded) {
                    event_.set(::std::move(*decoded));
                } else {
                    event_.set(::tl::expected<::tl::optional<::rosa::behavior::QualifiedSkillMetadata>,
                                              ::rosa::Failure<::rosa::TransportError>>(
                        ::tl::unexpected(as_failure<::rosa::Failure<::rosa::TransportError>>(decoded.error()))));
                }
            } else {
                event_.set(::tl::expected<::tl::optional<::rosa::behavior::QualifiedSkillMetadata>,
                                          ::rosa::Failure<::rosa::TransportError>>(
                    ::tl::unexpected(as_failure<::rosa::Failure<::rosa::TransportError>>(
                        map_transport_status(status_.error_code(), status_.error_message())))));
            }
        } catch (...) {
            event_.set_exception(::std::current_exception());
        }
    }

   private:
    ::std::shared_ptr<::rosa::behavior::grpc::SkillCatalog::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    // The event that completes the task `start` handed out.
    ::async::event_task<::tl::expected<::tl::optional<::rosa::behavior::QualifiedSkillMetadata>,
                                       ::rosa::Failure<::rosa::TransportError>>>
        event_;
    ::std::shared_ptr<ClientResources> calls_;
    ::grpc::ClientContext context_;
    ::rosa::behavior::grpc::SkillCatalogGetSkillRequest request_;
    ::rosa::behavior::grpc::SkillCatalogGetSkillResponse response_;
    ::grpc::Status status_;
    ::std::unique_ptr<::grpc::ClientAsyncResponseReader<::rosa::behavior::grpc::SkillCatalogGetSkillResponse>> reader_;
};

} // namespace

// Everything one proxy owns: the connection it was given, the stub built
// from it, the runtime its completions arrive on, and one shared state per
// capability.  Capability members are prefixed so that a capability cannot
// be named into a collision with the three fixed ones.
struct SkillCatalogGrpcProxy::Impl final {
    Impl(::std::shared_ptr<::grpc::Channel> channel, ::std::shared_ptr<RemoteRuntime> runtime,
         ::std::shared_ptr<ClientResources> calls)
        : channel_(::std::move(channel)),
          stub_(::rosa::behavior::grpc::SkillCatalog::NewStub(channel_)),
          runtime_(::std::move(runtime)),
          calls_(::std::move(calls)) {
        (void)stub_;
    }

    ::std::shared_ptr<::grpc::Channel> channel_;
    ::std::shared_ptr<::rosa::behavior::grpc::SkillCatalog::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    ::std::shared_ptr<ClientResources> calls_;
};

SkillCatalogGrpcProxy::SkillCatalogGrpcProxy(::std::shared_ptr<::grpc::Channel> channel,
                                             ::std::shared_ptr<RemoteRuntime> runtime)
    : SkillCatalogGrpcProxy(channel, runtime, ::std::make_shared<ClientResources>(runtime->max_client_unary())) {
}

SkillCatalogGrpcProxy::SkillCatalogGrpcProxy(::std::shared_ptr<::grpc::Channel> channel,
                                             ::std::shared_ptr<RemoteRuntime> runtime,
                                             ::std::shared_ptr<ClientResources> calls)
    : impl_(::std::make_unique<Impl>(::std::move(channel), ::std::move(runtime), ::std::move(calls))) {
    if (impl_->runtime_->client_queue() == nullptr) {
        throw ::std::invalid_argument("a proxy needs a runtime with a client completion queue");
    }
}

// The capabilities are owned by the shared states this drops, and each of
// those cancels its own connection on the way out.
SkillCatalogGrpcProxy::~SkillCatalogGrpcProxy() {
    impl_->calls_->close_unary();
}

::async::task<
    ::tl::expected<::std::vector<::rosa::behavior::QualifiedSkillMetadata>, ::rosa::Failure<::rosa::TransportError>>>
SkillCatalogGrpcProxy::listSkills(::tl::optional<::std::unordered_set<::std::string>> tags) const {
    SkillCatalogListSkillsRequestArguments arguments;
    arguments.tags = tags;
    auto call = ::std::make_shared<SkillCatalogListSkillsCall>(
        impl_->stub_, impl_->runtime_, encodeSkillCatalogListSkillsRequest(arguments), impl_->calls_);
    impl_->runtime_->retain_handler(call);
    return call->start();
}

::async::task<
    ::tl::expected<::std::vector<::rosa::behavior::QualifiedSkillMetadata>, ::rosa::Failure<::rosa::TransportError>>>
SkillCatalogGrpcProxy::listSkillVersions(::rosa::behavior::SkillKey skillKey) const {
    SkillCatalogListSkillVersionsRequestArguments arguments;
    arguments.skillKey = skillKey;
    auto call = ::std::make_shared<SkillCatalogListSkillVersionsCall>(
        impl_->stub_, impl_->runtime_, encodeSkillCatalogListSkillVersionsRequest(arguments), impl_->calls_);
    impl_->runtime_->retain_handler(call);
    return call->start();
}

::async::task<
    ::tl::expected<::tl::optional<::rosa::behavior::QualifiedSkillMetadata>, ::rosa::Failure<::rosa::TransportError>>>
SkillCatalogGrpcProxy::getSkill(::rosa::behavior::SkillRef skillRef) const {
    SkillCatalogGetSkillRequestArguments arguments;
    arguments.skillRef = skillRef;
    auto call = ::std::make_shared<SkillCatalogGetSkillCall>(
        impl_->stub_, impl_->runtime_, encodeSkillCatalogGetSkillRequest(arguments), impl_->calls_);
    impl_->runtime_->retain_handler(call);
    return call->start();
}

} // namespace rosa::behavior::detail
