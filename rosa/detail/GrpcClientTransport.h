// Hand-written transport ownership for the ROSA Gateway binding layer.
//
// ts2x no longer emits this file: the generated `*RemoteRuntime` types only
// borrow a completion queue and an executor, and leave ownership of both to
// the host (see GENERATION_NOTES.md).  This is that owner for the client side.
// It drives exactly one runtime, because a completion queue may be claimed by
// at most one runtime (rosa/detail/CqOwnership.h).
#pragma once

#include <grpcpp/grpcpp.h>
#include <rosa/detail/CallbackTask.h>

#include <condition_variable>
#include <cstddef>
#include <deque>
#include <functional>
#include <memory>
#include <mutex>
#include <thread>
#include <utility>

namespace rosa::detail {

// Owns the client completion queue, the thread that drains it, and a small
// worker pool so generated code never has to run on the queue thread.
class GrpcClientTransport final : public ::std::enable_shared_from_this<GrpcClientTransport> {
   public:
    GrpcClientTransport();
    ~GrpcClientTransport();
    GrpcClientTransport(const GrpcClientTransport&) = delete;
    GrpcClientTransport& operator=(const GrpcClientTransport&) = delete;

    ::grpc::CompletionQueue* queue() noexcept {
        return &queue_;
    }

    // Binds one generated runtime to this transport's queue.  May be called
    // once: a queue belongs to a single runtime.
    template <typename Runtime>
    ::std::shared_ptr<Runtime> makeRuntime() {
        // Runtime borrows this CQ/executor. Alias a binding that retains their owner,
        // including when a returned StateView outlives its Gateway facade.
        struct Binding {
            ::std::shared_ptr<GrpcClientTransport> owner;
            Runtime runtime;
            explicit Binding(::std::shared_ptr<GrpcClientTransport> transport)
                : owner(::std::move(transport)),
                  runtime(
                      owner->queue(), nullptr,
                      [transport = owner.get()](::std::function<void()> job) {
                          return transport->post(::std::move(job));
                      },
                      [transport = owner.get()](::std::shared_ptr<::rosa::detail::CallbackTask> task) {
                          static_cast<void>(transport->post([task] { task->run(); }));
                      }) {
            }
        };
        auto binding = ::std::shared_ptr<Binding>(new Binding(shared_from_this()), [](Binding* value) {
            if (value->owner->onDriverThread()) {
                // Destruction joins the CQ and callback workers, so never run it on those threads.
                ::std::thread([value] { delete value; }).detach();
            } else {
                delete value;
            }
        });
        auto runtime = ::std::shared_ptr<Runtime>(binding, &binding->runtime);
        ::std::lock_guard<::std::mutex> lock(handlerMutex_);
        handler_ = [weak = ::std::weak_ptr<Runtime>(runtime)](void* tag, bool ok) {
            if (auto owner = weak.lock())
                owner->complete(tag, ok);
        };
        cancel_ = [weak = ::std::weak_ptr<Runtime>(runtime)] {
            if (auto owner = weak.lock())
                owner->stop();
        };
        return runtime;
    }

    // Cancels the calls this transport's runtime is driving, matching the
    // old generated transport's API.  The queue keeps running until the
    // cancelled operations report completion.
    void cancelCalls() noexcept {
        ::std::function<void()> cancel;
        {
            ::std::lock_guard<::std::mutex> lock(handlerMutex_);
            cancel = cancel_;
        }
        if (cancel)
            cancel();
    }

    // Enqueues one job; false means the transport is shutting down.
    bool post(::std::function<void()> job) noexcept;

   private:
    static constexpr ::std::size_t kWorkerThreads = 2;

    bool onDriverThread() const noexcept {
        const auto current = ::std::this_thread::get_id();
        if (queueThread_.get_id() == current)
            return true;
        for (const auto& worker : workers_)
            if (worker.get_id() == current)
                return true;
        return false;
    }
    void runJobs() noexcept;
    void drainQueue() noexcept;

    ::grpc::CompletionQueue queue_;
    ::std::thread queueThread_;

    ::std::mutex handlerMutex_;
    ::std::function<void(void*, bool)> handler_;
    ::std::function<void()> cancel_;

    ::std::mutex jobMutex_;
    ::std::condition_variable jobWake_;
    ::std::deque<::std::function<void()>> jobs_;
    bool stopping_ = false;
    ::std::thread workers_[kWorkerThreads];
};

inline GrpcClientTransport::GrpcClientTransport() {
    for (auto& worker : workers_)
        worker = ::std::thread([this] { runJobs(); });
    queueThread_ = ::std::thread([this] { drainQueue(); });
}

inline GrpcClientTransport::~GrpcClientTransport() {
    {
        ::std::lock_guard<::std::mutex> lock(jobMutex_);
        stopping_ = true;
    }
    jobWake_.notify_all();
    for (auto& worker : workers_) {
        if (worker.joinable())
            worker.join();
    }
    queue_.Shutdown();
    if (queueThread_.joinable())
        queueThread_.join();
}

inline bool GrpcClientTransport::post(::std::function<void()> job) noexcept {
    try {
        {
            ::std::lock_guard<::std::mutex> lock(jobMutex_);
            if (stopping_)
                return false;
            jobs_.push_back(::std::move(job));
        }
    } catch (...) {
        return false;
    }
    jobWake_.notify_one();
    return true;
}

inline void GrpcClientTransport::runJobs() noexcept {
    for (;;) {
        ::std::function<void()> job;
        {
            ::std::unique_lock<::std::mutex> lock(jobMutex_);
            jobWake_.wait(lock, [this] { return stopping_ || !jobs_.empty(); });
            if (jobs_.empty())
                return;
            job = ::std::move(jobs_.front());
            jobs_.pop_front();
        }
        try {
            job();
        } catch (...) {
            // A job's failure must not take down the pool.
        }
    }
}

inline void GrpcClientTransport::drainQueue() noexcept {
    void* tag = nullptr;
    bool ok = false;
    while (queue_.Next(&tag, &ok)) {
        ::std::function<void(void*, bool)> handler;
        {
            ::std::lock_guard<::std::mutex> lock(handlerMutex_);
            handler = handler_;
        }
        if (handler)
            handler(tag, ok);
    }
}

} // namespace rosa::detail
