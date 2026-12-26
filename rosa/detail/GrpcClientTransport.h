// Hand-written transport ownership for the ROSA Gateway binding layer.
//
// Owns a worker pool and a rosa::remote::detail::TransportCore for generated
// Callback-based gRPC proxies.
#pragma once

#include <rosa/remote/detail/TransportCore.h>
#include <rosa/remote/detail/Workers.h>

#include <cstddef>
#include <functional>
#include <memory>
#include <mutex>
#include <thread>
#include <utility>

namespace rosa::detail {

// Owns a client worker pool so generated gRPC callback proxies never run
// user continuations or callbacks on gRPC transport threads.
class GrpcClientTransport final : public ::std::enable_shared_from_this<GrpcClientTransport> {
   public:
    GrpcClientTransport() : workers_(kWorkerThreads) {
    }
    ~GrpcClientTransport() {
        cancelCalls();
        workers_.stop();
    }
    GrpcClientTransport(const GrpcClientTransport&) = delete;
    GrpcClientTransport& operator=(const GrpcClientTransport&) = delete;

    // Creates a TransportCore backed by this transport's worker pool.
    // The returned shared_ptr retains this transport for as long as any proxy
    // or returned StateView / EventStream keeps the core alive.
    ::std::shared_ptr<::rosa::remote::detail::TransportCore> makeTransportCore() {
        struct Binding {
            ::std::shared_ptr<GrpcClientTransport> owner;
            ::rosa::remote::detail::TransportCore core;
            explicit Binding(::std::shared_ptr<GrpcClientTransport> transport)
                : owner(::std::move(transport)),
                  core([transport = owner.get()](
                           ::std::function<void()> job) { return transport->workers_.post(::std::move(job)); },
                       [transport = owner.get()](::std::shared_ptr<::rosa::remote::detail::CallbackTask> task) {
                           transport->workers_.post(::std::move(task));
                       }) {
            }
            ~Binding() {
                core.stop();
                core.wait_operations();
            }
        };
        auto binding = ::std::shared_ptr<Binding>(new Binding(shared_from_this()), [](Binding* value) {
            if (value->owner->workers_.isCurrent()) {
                // Destruction waits for operations and may join worker threads;
                // never run it on a worker thread.
                ::std::thread([value] { delete value; }).detach();
            } else {
                delete value;
            }
        });
        auto core = ::std::shared_ptr<::rosa::remote::detail::TransportCore>(binding, &binding->core);
        ::std::lock_guard<::std::mutex> lock(cancelMutex_);
        cancel_ = [weak = ::std::weak_ptr<::rosa::remote::detail::TransportCore>(core)] {
            if (auto owner = weak.lock()) {
                owner->stop();
            }
        };
        return core;
    }

    // Cancels active calls driven by this transport's core.
    void cancelCalls() noexcept {
        ::std::function<void()> cancel;
        {
            ::std::lock_guard<::std::mutex> lock(cancelMutex_);
            cancel = cancel_;
        }
        if (cancel) {
            cancel();
        }
    }

    // Enqueues one job; false means the transport is shutting down.
    bool post(::std::function<void()> job) noexcept {
        try {
            return workers_.post(::std::move(job));
        } catch (...) {
            return false;
        }
    }

   private:
    static constexpr ::std::size_t kWorkerThreads = 2;

    ::std::mutex cancelMutex_;
    ::std::function<void()> cancel_;
    ::rosa::remote::detail::Workers workers_;
};

} // namespace rosa::detail
