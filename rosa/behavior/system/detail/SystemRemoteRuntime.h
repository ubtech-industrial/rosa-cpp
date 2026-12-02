// ts2x-generated: DO NOT EDIT.
#pragma once

#include <grpcpp/grpcpp.h>
#include <rosa/detail/CallbackTask.h>
#include <rosa/detail/CqOwnership.h>
#include <stddef.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <functional>
#include <memory>
#include <mutex>
#include <tl/optional.hpp>
#include <unordered_map>
#include <vector>

namespace rosa::behavior::system {
namespace detail {

// One posted operation's completion.
//
// The tag handed to gRPC is the address of the object that owns the
// operation, and the runtime keeps that object alive until it reports
// completion, so a completion can never arrive at a freed handler.
class CompletionHandler : public ::std::enable_shared_from_this<CompletionHandler> {
   public:
    CompletionHandler() = default;
    CompletionHandler(const CompletionHandler&) = delete;
    CompletionHandler& operator=(const CompletionHandler&) = delete;
    virtual ~CompletionHandler() = default;

    // Runs on whichever thread read the event out of the queue, so an
    // implementation that blocks belongs on `post` instead.
    virtual void complete(bool ok) = 0;
    virtual void cancel() noexcept {
    }
    bool mark_cancel_requested() noexcept {
        return !cancel_requested_.exchange(true);
    }

   private:
    ::std::atomic<bool> cancel_requested_{false};
};

class ClientResource {
   public:
    virtual ~ClientResource() = default;
    virtual void close() noexcept = 0;
};

// Per-client resources; standalone proxy destruction closes only its unary calls.
class ClientResources final {
   public:
    enum class Admission {
        kAccepted,
        kClosed,
        kExhausted
    };
    explicit ClientResources(size_t limit) : limit_(limit) {
    }
    Admission add(const ::std::shared_ptr<CompletionHandler>& call) {
        ::std::lock_guard<::std::mutex> lock(mutex_);
        if (unary_closed_)
            return Admission::kClosed;
        if (calls_.size() >= limit_)
            return Admission::kExhausted;
        calls_.emplace(call.get(), call);
        return Admission::kAccepted;
    }
    void remove(CompletionHandler* call) {
        ::std::lock_guard<::std::mutex> lock(mutex_);
        calls_.erase(call);
    }
    bool closed() {
        ::std::lock_guard<::std::mutex> lock(mutex_);
        return closed_;
    }
    void add_resource(const ::std::shared_ptr<ClientResource>& resource) {
        bool stopped;
        {
            ::std::lock_guard<::std::mutex> lock(mutex_);
            stopped = closed_;
            if (!stopped) {
                resources_.erase(::std::remove_if(resources_.begin(), resources_.end(),
                                                  [](const auto& value) { return value.expired(); }),
                                 resources_.end());
                resources_.push_back(resource);
            }
        }
        if (stopped)
            resource->close();
    }
    void close_unary() noexcept {
        ::std::unordered_map<CompletionHandler*, ::std::shared_ptr<CompletionHandler>> retired;
        {
            ::std::lock_guard<::std::mutex> lock(mutex_);
            unary_closed_ = true;
            retired.swap(calls_);
        }
        for (auto& item : retired)
            item.second->cancel();
    }
    void close() noexcept {
        ::std::unordered_map<CompletionHandler*, ::std::shared_ptr<CompletionHandler>> retired;
        ::std::vector<::std::weak_ptr<ClientResource>> resources;
        {
            ::std::lock_guard<::std::mutex> lock(mutex_);
            closed_ = true;
            unary_closed_ = true;
            retired.swap(calls_);
            resources.swap(resources_);
        }
        for (auto& item : retired)
            item.second->cancel();
        for (auto& weak : resources)
            if (auto resource = weak.lock())
                resource->close();
    }

   private:
    ::std::mutex mutex_;
    ::std::unordered_map<CompletionHandler*, ::std::shared_ptr<CompletionHandler>> calls_;
    ::std::vector<::std::weak_ptr<ClientResource>> resources_;
    const size_t limit_;
    bool unary_closed_ = false;
    bool closed_ = false;
};

// Runs one job on the host's executor, and is the only thing the
// generated code is allowed to assume about threading.
using Executor = ::std::function<bool(::std::function<void()>)>;
// Guaranteed asynchronous delivery of a preallocated node, including shutdown.
// The host must retain and run every node off CQ threads, without rejection.
using CallbackExecutor = ::std::function<void(::std::shared_ptr<::rosa::detail::CallbackTask>)>;

// The registry a module's bindings share.
//
// It owns no queue and no thread.  The host constructs it around the
// queues and the executor it already manages, and its own event loop
// hands every event it reads to `complete`.
//
// Both halves of a binding post to the same runtime -- a proxy to the
// client queue, a servant invoker to a server queue -- so one loop per
// runtime is enough.  A queue must be driven by the runtime it was
// given to: a tag is only ever resolved against the registry that
// retained its handler.
//
// Shut down in the order the resources are held: drop the bindings, keep
// driving the queues until the operations they cancelled have reported
// completion, and only then shut the queues down and let the runtime go.
// A binding destroyed after its queue stopped being driven leaves an
// operation that can never report, and the transport it belongs to still
// expects it to.
class RemoteRuntime final {
   public:
    struct Options {
        ::tl::optional<::std::chrono::milliseconds> unaryTimeout;
        size_t maxServerUnary;
        size_t maxClientUnary;
        size_t maxClientStreams;
        Options(::tl::optional<::std::chrono::milliseconds> timeout = ::tl::nullopt, size_t serverLimit = 256,
                size_t clientLimit = 256, size_t streamLimit = 256)
            : unaryTimeout(timeout),
              maxServerUnary(serverLimit),
              maxClientUnary(clientLimit),
              maxClientStreams(streamLimit) {
        }
    };
    size_t max_client_unary() const noexcept {
        return options_.maxClientUnary;
    }
    bool begin_client_stream() noexcept {
        if (stopping())
            return false;
        size_t active = client_streams_.load();
        while (active < options_.maxClientStreams)
            if (client_streams_.compare_exchange_weak(active, active + 1))
                return true;
        return false;
    }
    void end_client_stream() noexcept {
        client_streams_.fetch_sub(1);
    }
    void post_callbacks(::std::shared_ptr<::rosa::detail::CallbackTask> task) noexcept;
    void configure_unary(::grpc::ClientContext& context) const;
    bool begin_server_unary() noexcept {
        if (stopping())
            return false;
        size_t active = server_unary_.load();
        while (active < options_.maxServerUnary) {
            if (server_unary_.compare_exchange_weak(active, active + 1))
                return true;
        }
        return false;
    }
    void end_server_unary() noexcept {
        server_unary_.fetch_sub(1);
    }
    size_t active_server_unary() const noexcept {
        return server_unary_.load();
    }
    // Either queue may be null: a client-only program has no server
    // queue, and a server-only program has no client queue.  A binding
    // that needs the queue its runtime lacks reports it at construction
    // rather than at the first call.
    RemoteRuntime(::grpc::CompletionQueue* client_queue, ::grpc::ServerCompletionQueue* server_queue, Executor executor,
                  CallbackExecutor callbacks, Options options = {});
    ~RemoteRuntime();
    RemoteRuntime(const RemoteRuntime&) = delete;
    RemoteRuntime& operator=(const RemoteRuntime&) = delete;

    ::grpc::CompletionQueue* client_queue() const noexcept {
        return client_queue_;
    }
    ::grpc::ServerCompletionQueue* server_queue() const noexcept {
        return server_queue_;
    }

    // Keeps `handler` alive until `release_handler` names it again.
    void retain_handler(::std::shared_ptr<CompletionHandler> handler);
    void release_handler(CompletionHandler* handler);
    size_t active_handlers() {
        ::std::lock_guard<::std::mutex> lock(handlers_mutex_);
        return handlers_.size();
    }

    // The executor returns false without accepting a job, or true and invokes
    // it exactly once, including during shutdown. It must not silently drop
    // accepted jobs. Throwing is rejection. Run jobs off the CQ thread so a
    // blocks cannot stall the thread driving the queue.
    bool post(::std::function<void()> job) noexcept;

    // Delivers one event the host read from one of this runtime's
    // queues. Unowned tags are diagnosed and never dereferenced or freed.
    // A queue may belong to only one runtime, across all modules.
    void complete(void* tag, bool ok);

    // Told by the host that no further work is coming.  A slot that
    // completes after this does not arm another one.
    void stop() noexcept;
    bool stopping() const noexcept {
        return stopping_.load(::std::memory_order_acquire);
    }

   private:
    ::grpc::CompletionQueue* client_queue_;
    ::grpc::ServerCompletionQueue* server_queue_;
    Executor executor_;
    CallbackExecutor callbacks_;
    const Options options_;
    ::ts2x::runtime::CompletionQueueOwner queue_owner_;
    ::std::mutex handlers_mutex_;
    ::std::unordered_map<CompletionHandler*, ::std::shared_ptr<CompletionHandler>> handlers_;
    ::std::atomic<bool> stopping_{false};
    ::std::atomic<size_t> server_unary_{0};
    ::std::atomic<size_t> client_streams_{0};
};

} // namespace detail
} // namespace rosa::behavior::system
