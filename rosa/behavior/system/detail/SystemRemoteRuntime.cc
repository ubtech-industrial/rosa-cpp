// ts2x-generated: DO NOT EDIT.
#include "rosa/behavior/system/detail/SystemRemoteRuntime.h"

#include <grpc/support/time.h>

#include <cstdio>
#include <stdexcept>
#include <utility>

namespace rosa::behavior::system {
namespace detail {

RemoteRuntime::RemoteRuntime(::grpc::CompletionQueue* client_queue, ::grpc::ServerCompletionQueue* server_queue,
                             Executor executor, CallbackExecutor callbacks, Options options)
    : client_queue_(client_queue),
      server_queue_(server_queue),
      executor_(::std::move(executor)),
      callbacks_(::std::move(callbacks)),
      options_(::std::move(options)) {
    if (!executor_ || !callbacks_)
        throw ::std::invalid_argument("RemoteRuntime needs job and callback executors");
    if (options_.unaryTimeout && options_.unaryTimeout->count() <= 0)
        throw ::std::invalid_argument("unary timeout must be positive");
    if (options_.maxServerUnary == 0)
        throw ::std::invalid_argument("maxServerUnary must be positive");
    if (options_.maxClientStreams == 0)
        throw ::std::invalid_argument("maxClientStreams must be positive");
    if (options_.maxClientUnary == 0)
        throw ::std::invalid_argument("maxClientUnary must be positive");
    queue_owner_.claim(client_queue_, static_cast<::grpc::CompletionQueue*>(server_queue_));
}

void RemoteRuntime::stop() noexcept {
    stopping_.store(true, ::std::memory_order_release);
    for (;;) {
        ::std::shared_ptr<CompletionHandler> pending;
        {
            ::std::lock_guard<::std::mutex> lock(handlers_mutex_);
            for (auto& entry : handlers_)
                if (entry.second->mark_cancel_requested()) {
                    pending = entry.second;
                    break;
                }
        }
        if (!pending)
            return;
        pending->cancel();
    }
}

void RemoteRuntime::configure_unary(::grpc::ClientContext& context) const {
    if (options_.unaryTimeout)
        context.set_deadline(gpr_time_add(gpr_now(GPR_CLOCK_REALTIME),
                                          gpr_time_from_millis(options_.unaryTimeout->count(), GPR_TIMESPAN)));
}

RemoteRuntime::~RemoteRuntime() {
    // The host owns the queues and the server, so shutting them down is
    // its job; this only drops the references it was holding.
    stop();
    ::std::lock_guard<::std::mutex> lock(handlers_mutex_);
    handlers_.clear();
}

void RemoteRuntime::retain_handler(::std::shared_ptr<CompletionHandler> handler) {
    const auto retained = handler;
    {
        ::std::lock_guard<::std::mutex> lock(handlers_mutex_);
        handlers_[handler.get()] = ::std::move(handler);
    }
    if (stopping() && retained->mark_cancel_requested())
        retained->cancel();
}

void RemoteRuntime::release_handler(CompletionHandler* handler) {
    ::std::lock_guard<::std::mutex> lock(handlers_mutex_);
    handlers_.erase(handler);
}

void RemoteRuntime::post_callbacks(::std::shared_ptr<::rosa::detail::CallbackTask> task) noexcept {
    try {
        callbacks_(::std::move(task));
    } catch (...) {
        ::std::fputs("ts2x: callback executor violated its no-rejection contract\n", stderr);
        ::std::terminate();
    }
}

bool RemoteRuntime::post(::std::function<void()> job) noexcept {
    if (stopping())
        return false;
    // The registry holds a reference for the duration of the call, so a
    // handler that releases itself while running is still alive here.
    try {
        return executor_(::std::move(job));
    } catch (...) {
        return false;
    }
}

void RemoteRuntime::complete(void* tag, bool ok) {
    ::std::shared_ptr<CompletionHandler> handler;
    {
        ::std::lock_guard<::std::mutex> lock(handlers_mutex_);
        const auto found = handlers_.find(static_cast<CompletionHandler*>(tag));
        if (found == handlers_.end()) {
            ::std::fputs("ts2x: unowned completion tag\n", stderr);
            return;
        }
        handler = found->second;
    }
    handler->complete(ok);
}

} // namespace detail
} // namespace rosa::behavior::system
