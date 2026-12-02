// ts2x-generated: DO NOT EDIT.
#include "rosa/behavior/detail/WorkflowStoreGrpcProxy.h"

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
class WorkflowStoreCreateWorkflowCall final : public CompletionHandler {
   public:
    WorkflowStoreCreateWorkflowCall(const ::std::shared_ptr<::rosa::behavior::grpc::WorkflowStore::Stub>& stub,
                                    const ::std::shared_ptr<RemoteRuntime>& runtime,
                                    ::rosa::behavior::grpc::WorkflowStoreCreateWorkflowRequest request,
                                    ::std::shared_ptr<ClientResources> calls)
        : stub_(stub), runtime_(runtime), calls_(::std::move(calls)), request_(::std::move(request)) {
    }

    ::async::task<::tl::expected<::rosa::behavior::Workflow,
                                 ::rosa::Failure<::rosa::behavior::CreateWorkflowError, ::rosa::TransportError>>>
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
            event_.set(::tl::expected<::rosa::behavior::Workflow,
                                      ::rosa::Failure<::rosa::behavior::CreateWorkflowError, ::rosa::TransportError>>(
                ::tl::unexpected(
                    as_failure<::rosa::Failure<::rosa::behavior::CreateWorkflowError, ::rosa::TransportError>>(
                        TransportFailure(
                            exhausted ? ::rosa::TransportError::kResourceExhausted : ::rosa::TransportError::kCancelled,
                            exhausted ? 8 : 1, exhausted ? "client unary capacity exceeded" : "client closed")))));
            return task;
        }
        runtime_->configure_unary(context_);
        reader_ = stub_->AsyncCreateWorkflow(&context_, request_, runtime_->client_queue());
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
                auto decoded = decodeWorkflowStoreCreateWorkflowResponse(response_);
                if (decoded) {
                    event_.set(::std::move(*decoded));
                } else {
                    event_.set(::tl::expected<
                               ::rosa::behavior::Workflow,
                               ::rosa::Failure<::rosa::behavior::CreateWorkflowError, ::rosa::TransportError>>(
                        ::tl::unexpected(
                            as_failure<::rosa::Failure<::rosa::behavior::CreateWorkflowError, ::rosa::TransportError>>(
                                decoded.error()))));
                }
            } else {
                event_.set(
                    ::tl::expected<::rosa::behavior::Workflow,
                                   ::rosa::Failure<::rosa::behavior::CreateWorkflowError, ::rosa::TransportError>>(
                        ::tl::unexpected(
                            as_failure<::rosa::Failure<::rosa::behavior::CreateWorkflowError, ::rosa::TransportError>>(
                                map_transport_status(status_.error_code(), status_.error_message())))));
            }
        } catch (...) {
            event_.set_exception(::std::current_exception());
        }
    }

   private:
    ::std::shared_ptr<::rosa::behavior::grpc::WorkflowStore::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    // The event that completes the task `start` handed out.
    ::async::event_task<::tl::expected<::rosa::behavior::Workflow,
                                       ::rosa::Failure<::rosa::behavior::CreateWorkflowError, ::rosa::TransportError>>>
        event_;
    ::std::shared_ptr<ClientResources> calls_;
    ::grpc::ClientContext context_;
    ::rosa::behavior::grpc::WorkflowStoreCreateWorkflowRequest request_;
    ::rosa::behavior::grpc::WorkflowStoreCreateWorkflowResponse response_;
    ::grpc::Status status_;
    ::std::unique_ptr<::grpc::ClientAsyncResponseReader<::rosa::behavior::grpc::WorkflowStoreCreateWorkflowResponse>>
        reader_;
};

// One unary call.
//
// The Domain value is fulfilled from the call's own completion event, so
// the event is owned here rather than by the caller's stack.
class WorkflowStoreListWorkflowsCall final : public CompletionHandler {
   public:
    WorkflowStoreListWorkflowsCall(const ::std::shared_ptr<::rosa::behavior::grpc::WorkflowStore::Stub>& stub,
                                   const ::std::shared_ptr<RemoteRuntime>& runtime,
                                   ::rosa::behavior::grpc::WorkflowStoreListWorkflowsRequest request,
                                   ::std::shared_ptr<ClientResources> calls)
        : stub_(stub), runtime_(runtime), calls_(::std::move(calls)), request_(::std::move(request)) {
    }

    ::async::task<::tl::expected<::std::vector<::rosa::behavior::Workflow>, ::rosa::Failure<::rosa::TransportError>>>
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
                ::tl::expected<::std::vector<::rosa::behavior::Workflow>, ::rosa::Failure<::rosa::TransportError>>(
                    ::tl::unexpected(as_failure<::rosa::Failure<::rosa::TransportError>>(TransportFailure(
                        exhausted ? ::rosa::TransportError::kResourceExhausted : ::rosa::TransportError::kCancelled,
                        exhausted ? 8 : 1, exhausted ? "client unary capacity exceeded" : "client closed")))));
            return task;
        }
        runtime_->configure_unary(context_);
        reader_ = stub_->AsyncListWorkflows(&context_, request_, runtime_->client_queue());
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
                auto decoded = decodeWorkflowStoreListWorkflowsResponse(response_);
                if (decoded) {
                    event_.set(::std::move(*decoded));
                } else {
                    event_.set(::tl::expected<::std::vector<::rosa::behavior::Workflow>,
                                              ::rosa::Failure<::rosa::TransportError>>(
                        ::tl::unexpected(as_failure<::rosa::Failure<::rosa::TransportError>>(decoded.error()))));
                }
            } else {
                event_.set(
                    ::tl::expected<::std::vector<::rosa::behavior::Workflow>, ::rosa::Failure<::rosa::TransportError>>(
                        ::tl::unexpected(as_failure<::rosa::Failure<::rosa::TransportError>>(
                            map_transport_status(status_.error_code(), status_.error_message())))));
            }
        } catch (...) {
            event_.set_exception(::std::current_exception());
        }
    }

   private:
    ::std::shared_ptr<::rosa::behavior::grpc::WorkflowStore::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    // The event that completes the task `start` handed out.
    ::async::event_task<
        ::tl::expected<::std::vector<::rosa::behavior::Workflow>, ::rosa::Failure<::rosa::TransportError>>>
        event_;
    ::std::shared_ptr<ClientResources> calls_;
    ::grpc::ClientContext context_;
    ::rosa::behavior::grpc::WorkflowStoreListWorkflowsRequest request_;
    ::rosa::behavior::grpc::WorkflowStoreListWorkflowsResponse response_;
    ::grpc::Status status_;
    ::std::unique_ptr<::grpc::ClientAsyncResponseReader<::rosa::behavior::grpc::WorkflowStoreListWorkflowsResponse>>
        reader_;
};

// One unary call.
//
// The Domain value is fulfilled from the call's own completion event, so
// the event is owned here rather than by the caller's stack.
class WorkflowStoreGetWorkflowCall final : public CompletionHandler {
   public:
    WorkflowStoreGetWorkflowCall(const ::std::shared_ptr<::rosa::behavior::grpc::WorkflowStore::Stub>& stub,
                                 const ::std::shared_ptr<RemoteRuntime>& runtime,
                                 ::rosa::behavior::grpc::WorkflowStoreGetWorkflowRequest request,
                                 ::std::shared_ptr<ClientResources> calls)
        : stub_(stub), runtime_(runtime), calls_(::std::move(calls)), request_(::std::move(request)) {
    }

    ::async::task<::tl::expected<::tl::optional<::rosa::behavior::Workflow>, ::rosa::Failure<::rosa::TransportError>>>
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
                ::tl::expected<::tl::optional<::rosa::behavior::Workflow>, ::rosa::Failure<::rosa::TransportError>>(
                    ::tl::unexpected(as_failure<::rosa::Failure<::rosa::TransportError>>(TransportFailure(
                        exhausted ? ::rosa::TransportError::kResourceExhausted : ::rosa::TransportError::kCancelled,
                        exhausted ? 8 : 1, exhausted ? "client unary capacity exceeded" : "client closed")))));
            return task;
        }
        runtime_->configure_unary(context_);
        reader_ = stub_->AsyncGetWorkflow(&context_, request_, runtime_->client_queue());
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
                auto decoded = decodeWorkflowStoreGetWorkflowResponse(response_);
                if (decoded) {
                    event_.set(::std::move(*decoded));
                } else {
                    event_.set(::tl::expected<::tl::optional<::rosa::behavior::Workflow>,
                                              ::rosa::Failure<::rosa::TransportError>>(
                        ::tl::unexpected(as_failure<::rosa::Failure<::rosa::TransportError>>(decoded.error()))));
                }
            } else {
                event_.set(
                    ::tl::expected<::tl::optional<::rosa::behavior::Workflow>, ::rosa::Failure<::rosa::TransportError>>(
                        ::tl::unexpected(as_failure<::rosa::Failure<::rosa::TransportError>>(
                            map_transport_status(status_.error_code(), status_.error_message())))));
            }
        } catch (...) {
            event_.set_exception(::std::current_exception());
        }
    }

   private:
    ::std::shared_ptr<::rosa::behavior::grpc::WorkflowStore::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    // The event that completes the task `start` handed out.
    ::async::event_task<
        ::tl::expected<::tl::optional<::rosa::behavior::Workflow>, ::rosa::Failure<::rosa::TransportError>>>
        event_;
    ::std::shared_ptr<ClientResources> calls_;
    ::grpc::ClientContext context_;
    ::rosa::behavior::grpc::WorkflowStoreGetWorkflowRequest request_;
    ::rosa::behavior::grpc::WorkflowStoreGetWorkflowResponse response_;
    ::grpc::Status status_;
    ::std::unique_ptr<::grpc::ClientAsyncResponseReader<::rosa::behavior::grpc::WorkflowStoreGetWorkflowResponse>>
        reader_;
};

// One unary call.
//
// The Domain value is fulfilled from the call's own completion event, so
// the event is owned here rather than by the caller's stack.
class WorkflowStoreUpdateWorkflowCall final : public CompletionHandler {
   public:
    WorkflowStoreUpdateWorkflowCall(const ::std::shared_ptr<::rosa::behavior::grpc::WorkflowStore::Stub>& stub,
                                    const ::std::shared_ptr<RemoteRuntime>& runtime,
                                    ::rosa::behavior::grpc::WorkflowStoreUpdateWorkflowRequest request,
                                    ::std::shared_ptr<ClientResources> calls)
        : stub_(stub), runtime_(runtime), calls_(::std::move(calls)), request_(::std::move(request)) {
    }

    ::async::task<::tl::expected<::rosa::behavior::Workflow,
                                 ::rosa::Failure<::rosa::behavior::UpdateWorkflowError, ::rosa::TransportError>>>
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
            event_.set(::tl::expected<::rosa::behavior::Workflow,
                                      ::rosa::Failure<::rosa::behavior::UpdateWorkflowError, ::rosa::TransportError>>(
                ::tl::unexpected(
                    as_failure<::rosa::Failure<::rosa::behavior::UpdateWorkflowError, ::rosa::TransportError>>(
                        TransportFailure(
                            exhausted ? ::rosa::TransportError::kResourceExhausted : ::rosa::TransportError::kCancelled,
                            exhausted ? 8 : 1, exhausted ? "client unary capacity exceeded" : "client closed")))));
            return task;
        }
        runtime_->configure_unary(context_);
        reader_ = stub_->AsyncUpdateWorkflow(&context_, request_, runtime_->client_queue());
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
                auto decoded = decodeWorkflowStoreUpdateWorkflowResponse(response_);
                if (decoded) {
                    event_.set(::std::move(*decoded));
                } else {
                    event_.set(::tl::expected<
                               ::rosa::behavior::Workflow,
                               ::rosa::Failure<::rosa::behavior::UpdateWorkflowError, ::rosa::TransportError>>(
                        ::tl::unexpected(
                            as_failure<::rosa::Failure<::rosa::behavior::UpdateWorkflowError, ::rosa::TransportError>>(
                                decoded.error()))));
                }
            } else {
                event_.set(
                    ::tl::expected<::rosa::behavior::Workflow,
                                   ::rosa::Failure<::rosa::behavior::UpdateWorkflowError, ::rosa::TransportError>>(
                        ::tl::unexpected(
                            as_failure<::rosa::Failure<::rosa::behavior::UpdateWorkflowError, ::rosa::TransportError>>(
                                map_transport_status(status_.error_code(), status_.error_message())))));
            }
        } catch (...) {
            event_.set_exception(::std::current_exception());
        }
    }

   private:
    ::std::shared_ptr<::rosa::behavior::grpc::WorkflowStore::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    // The event that completes the task `start` handed out.
    ::async::event_task<::tl::expected<::rosa::behavior::Workflow,
                                       ::rosa::Failure<::rosa::behavior::UpdateWorkflowError, ::rosa::TransportError>>>
        event_;
    ::std::shared_ptr<ClientResources> calls_;
    ::grpc::ClientContext context_;
    ::rosa::behavior::grpc::WorkflowStoreUpdateWorkflowRequest request_;
    ::rosa::behavior::grpc::WorkflowStoreUpdateWorkflowResponse response_;
    ::grpc::Status status_;
    ::std::unique_ptr<::grpc::ClientAsyncResponseReader<::rosa::behavior::grpc::WorkflowStoreUpdateWorkflowResponse>>
        reader_;
};

// One unary call.
//
// The Domain value is fulfilled from the call's own completion event, so
// the event is owned here rather than by the caller's stack.
class WorkflowStoreDeleteWorkflowsCall final : public CompletionHandler {
   public:
    WorkflowStoreDeleteWorkflowsCall(const ::std::shared_ptr<::rosa::behavior::grpc::WorkflowStore::Stub>& stub,
                                     const ::std::shared_ptr<RemoteRuntime>& runtime,
                                     ::rosa::behavior::grpc::WorkflowStoreDeleteWorkflowsRequest request,
                                     ::std::shared_ptr<ClientResources> calls)
        : stub_(stub), runtime_(runtime), calls_(::std::move(calls)), request_(::std::move(request)) {
    }

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::behavior::DeleteWorkflowError, ::rosa::TransportError>>>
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
                ::tl::expected<void, ::rosa::Failure<::rosa::behavior::DeleteWorkflowError, ::rosa::TransportError>>(
                    ::tl::unexpected(
                        as_failure<::rosa::Failure<::rosa::behavior::DeleteWorkflowError, ::rosa::TransportError>>(
                            TransportFailure(exhausted ? ::rosa::TransportError::kResourceExhausted
                                                       : ::rosa::TransportError::kCancelled,
                                             exhausted ? 8 : 1,
                                             exhausted ? "client unary capacity exceeded" : "client closed")))));
            return task;
        }
        runtime_->configure_unary(context_);
        reader_ = stub_->AsyncDeleteWorkflows(&context_, request_, runtime_->client_queue());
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
                auto decoded = decodeWorkflowStoreDeleteWorkflowsResponse(response_);
                if (decoded) {
                    event_.set(::std::move(*decoded));
                } else {
                    event_.set(::tl::expected<
                               void, ::rosa::Failure<::rosa::behavior::DeleteWorkflowError, ::rosa::TransportError>>(
                        ::tl::unexpected(
                            as_failure<::rosa::Failure<::rosa::behavior::DeleteWorkflowError, ::rosa::TransportError>>(
                                decoded.error()))));
                }
            } else {
                event_.set(
                    ::tl::expected<void,
                                   ::rosa::Failure<::rosa::behavior::DeleteWorkflowError, ::rosa::TransportError>>(
                        ::tl::unexpected(
                            as_failure<::rosa::Failure<::rosa::behavior::DeleteWorkflowError, ::rosa::TransportError>>(
                                map_transport_status(status_.error_code(), status_.error_message())))));
            }
        } catch (...) {
            event_.set_exception(::std::current_exception());
        }
    }

   private:
    ::std::shared_ptr<::rosa::behavior::grpc::WorkflowStore::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    // The event that completes the task `start` handed out.
    ::async::event_task<
        ::tl::expected<void, ::rosa::Failure<::rosa::behavior::DeleteWorkflowError, ::rosa::TransportError>>>
        event_;
    ::std::shared_ptr<ClientResources> calls_;
    ::grpc::ClientContext context_;
    ::rosa::behavior::grpc::WorkflowStoreDeleteWorkflowsRequest request_;
    ::rosa::behavior::grpc::WorkflowStoreDeleteWorkflowsResponse response_;
    ::grpc::Status status_;
    ::std::unique_ptr<::grpc::ClientAsyncResponseReader<::rosa::behavior::grpc::WorkflowStoreDeleteWorkflowsResponse>>
        reader_;
};

class WorkflowStoreChangeEventsStreamConnection;

// One capability of one proxy.
//
// The Domain handle is created once and outlives every connection made
// through it, so a subscriber that arrives after the previous stream
// ended is served by a new one.  The connection itself is opened by the
// first subscriber and cancelled by the last, which is what makes an
// unwatched capability cost nothing.
class WorkflowStoreChangeEventsStream final : public ::std::enable_shared_from_this<WorkflowStoreChangeEventsStream>,
                                              public ClientResource {
   public:
    using decltype_issue = ::rosa::Issue<::rosa::TransportError>;
    WorkflowStoreChangeEventsStream(const ::std::shared_ptr<::rosa::behavior::grpc::WorkflowStore::Stub>& stub,
                                    const ::std::shared_ptr<RemoteRuntime>& runtime,
                                    const ::std::shared_ptr<ClientResources>& calls)
        : stub_(stub),
          runtime_(runtime),
          calls_(calls),
          request_(encodeWorkflowStoreChangeEventsRequest(WorkflowStoreChangeEventsRequestArguments())) {
    }

    // A handle that goes away takes its stream with it: a connection left
    // open would outlive the Domain handle it was feeding, and the
    // operation that reads it would still be holding a subscriber that is
    // gone.
    ~WorkflowStoreChangeEventsStream() {
        stop();
    }

    // Installs the observer that opens and closes the connection.  It is a
    // separate step because it needs a shared pointer to this state, which
    // a constructor does not have.
    void attach() {
        sink_.onSessionSubscribers([weak = ::std::weak_ptr<WorkflowStoreChangeEventsStream>(shared_from_this())](
                                       size_t count, uint64_t token) {
            if (auto self = weak.lock())
                self->onSubscribers(count, token);
        });
        calls_->add_resource(shared_from_this());
    }

    // The handle keeps this state alive: a capability a method
    // returned has no other owner once the call that built it returned,
    // and a handle whose state died under it would be a handle that
    // silently stopped delivering.
    ::rosa::EventStream<::rosa::behavior::WorkflowChangeEvent, ::rosa::Issue<::rosa::TransportError>> handle() {
        return sink_.stream(shared_from_this());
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
    // Reports a gap between frames, which is what a failure that followed
    // a delivered value leaves behind.
    void gap(uint64_t token) {
        sink_.discontinuity(token);
    }

    void emit(::rosa::behavior::WorkflowChangeEvent value, uint64_t token) {
        sink_.emit(::std::move(value), token);
    }

    void issue(const ::rosa::Issue<::rosa::TransportError>& issue, uint64_t token) {
        sink_.issue(issue, token);
    }

    // Whether `connection` is still the one this handle is fed from.  A
    // frame that arrives for a replaced connection is dropped rather than
    // delivered to the subscribers of its successor.
    bool isCurrent(const WorkflowStoreChangeEventsStreamConnection* connection) {
        ::std::lock_guard<::std::mutex> lock(mutex_);
        return connection_.get() == connection;
    }

    // Drops the connection a completed or cancelled stream leaves behind.
    void finish(const WorkflowStoreChangeEventsStreamConnection* connection) {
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
    ::std::shared_ptr<::rosa::behavior::grpc::WorkflowStore::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    ::std::shared_ptr<ClientResources> calls_;
    ::std::atomic<bool> closed_{false};
    ::rosa::behavior::grpc::WorkflowStoreChangeEventsRequest request_;
    ::rosa::detail::RemoteEventSource<::rosa::behavior::WorkflowChangeEvent, ::rosa::Issue<::rosa::TransportError>>
        sink_;
    ::std::mutex mutex_;
    ::std::shared_ptr<WorkflowStoreChangeEventsStreamConnection> connection_;
};

// One connection of one capability.
//
// It is registered with the runtime for as long as it is in flight, so a
// completion always finds it, and it only writes to the Domain handle
// while it is still the connection that handle is fed from.
class WorkflowStoreChangeEventsStreamConnection final
    : public CompletionHandler,
      public ::rosa::detail::RemoteDispatch<::rosa::behavior::grpc::WorkflowStoreChangeEventsNotification> {
   public:
    WorkflowStoreChangeEventsStreamConnection(
        const ::std::shared_ptr<WorkflowStoreChangeEventsStream>& owner,
        const ::std::shared_ptr<::rosa::behavior::grpc::WorkflowStore::Stub>& stub,
        const ::std::shared_ptr<RemoteRuntime>& runtime,
        ::rosa::behavior::grpc::WorkflowStoreChangeEventsRequest request, uint64_t token)
        : ::rosa::detail::RemoteDispatch<::rosa::behavior::grpc::WorkflowStoreChangeEventsNotification>(true),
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
        reader_ = stub_->PrepareAsyncChangeEvents(&context_, request_, runtime_->client_queue());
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
    void deliver(::rosa::behavior::grpc::WorkflowStoreChangeEventsNotification notification) override {
        // A frame this side cannot represent is a lost frame, not the end of
        // the stream: the frames after it are still readable, so only the loss
        // is reported.
        auto owner = owner_.lock();
        if (!owner || !owner->isCurrent(this) || owner->isClosing())
            return;
        if (is_WorkflowStoreChangeEventsNotification_gap(notification)) {
            owner->gap(token_);
            return;
        }
        auto decoded = decodeWorkflowStoreChangeEventsNotification(notification);
        if (!decoded) {
            owner->gap(token_);
            return;
        }
        if (decoded->has_value()) {
            delivered_ = true;
            owner->emit(::std::move(**decoded), token_);
            return;
        }
        owner->issue(decoded->error(), token_);
    }

    // Ends the logical stream.  A failure the transport reported is an issue
    // like any other, so the Domain reads why the stream ended rather than
    // only that it did.
    void schedule() noexcept override {
        auto self = ::std::static_pointer_cast<WorkflowStoreChangeEventsStreamConnection>(shared_from_this());
        runtime_->post_callbacks(::std::shared_ptr<::rosa::detail::CallbackTask>(self, self.get()));
    }
    void cancelTransport() noexcept override {
        context_.TryCancel();
    }
    void deliverGap() override {
        if (auto owner = owner_.lock())
            if (!owner->isClosing())
                owner->gap(token_);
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
                    if (delivered_)
                        owner->gap(token_);
                } else if (!owner->isClosing() && !status_.ok()) {
                    owner->transportFailure(map_transport_status(status_.error_code(), status_.error_message()),
                                            token_);
                    if (delivered_)
                        owner->gap(token_);
                }
            });
            owner->close(token_);
            owner->finish(this);
        }
    }

    ::std::weak_ptr<WorkflowStoreChangeEventsStream> owner_;
    ::std::shared_ptr<::rosa::behavior::grpc::WorkflowStore::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    Phase phase_ = Phase::kStarting;
    bool delivered_ = false;
    const uint64_t token_;
    ::grpc::ClientContext context_;
    ::rosa::behavior::grpc::WorkflowStoreChangeEventsRequest request_;
    ::rosa::behavior::grpc::WorkflowStoreChangeEventsNotification notification_;
    ::grpc::Status status_;
    ::std::unique_ptr<::grpc::ClientAsyncReader<::rosa::behavior::grpc::WorkflowStoreChangeEventsNotification>> reader_;
};

inline void WorkflowStoreChangeEventsStream::start(uint64_t token) {
    if (isClosing()) {
        close();
        return;
    }
    ::std::shared_ptr<WorkflowStoreChangeEventsStreamConnection> connection, retired;
    {
        ::std::lock_guard<::std::mutex> lock(mutex_);
        if (sink_.session() != token)
            return;
        if (connection_ && connection_->token() == token)
            return;
        retired = ::std::move(connection_);
        connection = ::std::make_shared<WorkflowStoreChangeEventsStreamConnection>(shared_from_this(), stub_, runtime_,
                                                                                   request_, token);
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

inline void WorkflowStoreChangeEventsStream::stop(uint64_t token) {
    ::std::shared_ptr<WorkflowStoreChangeEventsStreamConnection> retired;
    {
        ::std::lock_guard<::std::mutex> lock(mutex_);
        if (!connection_ || (token && connection_->token() != token))
            return;
        retired = ::std::move(connection_);
    }
    retired->cancel();
}

inline void WorkflowStoreChangeEventsStream::close() noexcept {
    closed_.store(true);
    ::std::shared_ptr<WorkflowStoreChangeEventsStreamConnection> active;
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
struct WorkflowStoreGrpcProxy::Impl final {
    Impl(::std::shared_ptr<::grpc::Channel> channel, ::std::shared_ptr<RemoteRuntime> runtime,
         ::std::shared_ptr<ClientResources> calls)
        : channel_(::std::move(channel)),
          stub_(::rosa::behavior::grpc::WorkflowStore::NewStub(channel_)),
          runtime_(::std::move(runtime)),
          calls_(::std::move(calls)) {
        capability_changeEvents_ = ::std::make_shared<WorkflowStoreChangeEventsStream>(stub_, runtime_, calls_);
        capability_changeEvents_->attach();
    }

    ::std::shared_ptr<::grpc::Channel> channel_;
    ::std::shared_ptr<::rosa::behavior::grpc::WorkflowStore::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    ::std::shared_ptr<WorkflowStoreChangeEventsStream> capability_changeEvents_;
    ::std::shared_ptr<ClientResources> calls_;
};

WorkflowStoreGrpcProxy::WorkflowStoreGrpcProxy(::std::shared_ptr<::grpc::Channel> channel,
                                               ::std::shared_ptr<RemoteRuntime> runtime)
    : WorkflowStoreGrpcProxy(channel, runtime, ::std::make_shared<ClientResources>(runtime->max_client_unary())) {
}

WorkflowStoreGrpcProxy::WorkflowStoreGrpcProxy(::std::shared_ptr<::grpc::Channel> channel,
                                               ::std::shared_ptr<RemoteRuntime> runtime,
                                               ::std::shared_ptr<ClientResources> calls)
    : impl_(::std::make_unique<Impl>(::std::move(channel), ::std::move(runtime), ::std::move(calls))) {
    if (impl_->runtime_->client_queue() == nullptr) {
        throw ::std::invalid_argument("a proxy needs a runtime with a client completion queue");
    }
}

// The capabilities are owned by the shared states this drops, and each of
// those cancels its own connection on the way out.
WorkflowStoreGrpcProxy::~WorkflowStoreGrpcProxy() {
    impl_->calls_->close_unary();
}

::async::task<::tl::expected<::rosa::behavior::Workflow,
                             ::rosa::Failure<::rosa::behavior::CreateWorkflowError, ::rosa::TransportError>>>
WorkflowStoreGrpcProxy::createWorkflow(::rosa::behavior::CreateWorkflowInput input) {
    WorkflowStoreCreateWorkflowRequestArguments arguments;
    arguments.input = input;
    auto call = ::std::make_shared<WorkflowStoreCreateWorkflowCall>(
        impl_->stub_, impl_->runtime_, encodeWorkflowStoreCreateWorkflowRequest(arguments), impl_->calls_);
    impl_->runtime_->retain_handler(call);
    return call->start();
}

::async::task<::tl::expected<::std::vector<::rosa::behavior::Workflow>, ::rosa::Failure<::rosa::TransportError>>>
WorkflowStoreGrpcProxy::listWorkflows() const {
    const WorkflowStoreListWorkflowsRequestArguments arguments;
    auto call = ::std::make_shared<WorkflowStoreListWorkflowsCall>(
        impl_->stub_, impl_->runtime_, encodeWorkflowStoreListWorkflowsRequest(arguments), impl_->calls_);
    impl_->runtime_->retain_handler(call);
    return call->start();
}

::async::task<::tl::expected<::tl::optional<::rosa::behavior::Workflow>, ::rosa::Failure<::rosa::TransportError>>>
WorkflowStoreGrpcProxy::getWorkflow(::rosa::behavior::WorkflowId workflowId) const {
    WorkflowStoreGetWorkflowRequestArguments arguments;
    arguments.workflowId = workflowId;
    auto call = ::std::make_shared<WorkflowStoreGetWorkflowCall>(
        impl_->stub_, impl_->runtime_, encodeWorkflowStoreGetWorkflowRequest(arguments), impl_->calls_);
    impl_->runtime_->retain_handler(call);
    return call->start();
}

::async::task<::tl::expected<::rosa::behavior::Workflow,
                             ::rosa::Failure<::rosa::behavior::UpdateWorkflowError, ::rosa::TransportError>>>
WorkflowStoreGrpcProxy::updateWorkflow(::rosa::behavior::WorkflowId workflowId,
                                       ::rosa::behavior::UpdateWorkflowInput input) {
    WorkflowStoreUpdateWorkflowRequestArguments arguments;
    arguments.workflowId = workflowId;
    arguments.input = input;
    auto call = ::std::make_shared<WorkflowStoreUpdateWorkflowCall>(
        impl_->stub_, impl_->runtime_, encodeWorkflowStoreUpdateWorkflowRequest(arguments), impl_->calls_);
    impl_->runtime_->retain_handler(call);
    return call->start();
}

::async::task<::tl::expected<void, ::rosa::Failure<::rosa::behavior::DeleteWorkflowError, ::rosa::TransportError>>>
WorkflowStoreGrpcProxy::deleteWorkflows(::std::unordered_set<::std::string> workflowIds) {
    WorkflowStoreDeleteWorkflowsRequestArguments arguments;
    arguments.workflowIds = workflowIds;
    auto call = ::std::make_shared<WorkflowStoreDeleteWorkflowsCall>(
        impl_->stub_, impl_->runtime_, encodeWorkflowStoreDeleteWorkflowsRequest(arguments), impl_->calls_);
    impl_->runtime_->retain_handler(call);
    return call->start();
}

::rosa::EventStream<::rosa::behavior::WorkflowChangeEvent, ::rosa::Issue<::rosa::TransportError>>
WorkflowStoreGrpcProxy::changeEvents() const {
    return impl_->capability_changeEvents_->handle();
}
} // namespace rosa::behavior::detail
