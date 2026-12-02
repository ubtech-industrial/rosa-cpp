#pragma once

#include <grpcpp/grpcpp.h>
#include <rosa/context/detail/GrpcDynamicPort.h>
#include <rosa/context/detail/ServiceHosting.h>
#include <rosa/detail/CallbackTask.h>

#include <atomic>
#include <condition_variable>
#include <functional>
#include <memory>
#include <mutex>
#include <queue>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "rosa/detail/GrpcCallTrace.h"

namespace rosa::detail {

template <typename Service, typename ServantInvoker, typename Runtime>
class GrpcServiceHost final : public HostedService {
   public:
    GrpcServiceHost(::std::shared_ptr<Service> implementation, ::std::string serviceFqn,
                    ::rosa::service::EndpointScope scope)
        : implementation_(::std::move(implementation)), serviceFqn_(::std::move(serviceFqn)), scope_(scope) {
    }

    ~GrpcServiceHost() override {
        stop();
    }

    ::tl::expected<::rosa::service::Endpoint, RegisterFailure> start(const ::std::string& advertiseIp) override {
        auto executor = [this](::std::function<void()> job) {
            if (!businessAdmission_.load()) {
                // The transport is listening but this service has not finished
                // onActivate. Reject without executing or queueing business work.
                return false;
            }
            {
                ::std::lock_guard<::std::mutex> lock(jobsMutex_);
                if (jobsStopping_)
                    return false;
                jobs_.push(::std::move(job));
            }
            jobsWakeup_.notify_one();
            return true;
        };
        auto callbacks = [executor](::std::shared_ptr<::rosa::detail::CallbackTask> task) {
            executor([task = ::std::move(task)] { task->run(); });
        };
        int boundPort = 0;
        for (int attempt = 0; attempt < kGrpcDynamicPortAttempts; ++attempt) {
            ::grpc::ServerBuilder builder;
            // 相机 captureFrames 一次回传多路整帧（1280x720 RGB 单帧 2.76 MB，
            // 双目 5.5 MB），超过 gRPC 默认 4 MB 上限。所有 ROSA 服务共用这个
            // host，抬高上限对非相机接口没有副作用。
            builder.SetMaxReceiveMessageSize(16 * 1024 * 1024);
            auto traceAddress = traceGrpcServer(builder);
            if (!addGrpcDynamicListeningPort(builder, boundPort)) {
                return ::tl::make_unexpected(RegisterFailure(
                    RegisterError::kUnavailable, 0, "ROSA_GRPC_RESERVED_PORTS invalid or excludes all dynamic ports"));
            }
            queue_ = builder.AddCompletionQueue();
            runtime_ = ::std::make_shared<Runtime>(nullptr, queue_.get(), executor, callbacks);
            invoker_ = ::std::make_shared<ServantInvoker>(implementation_, builder, runtime_);
            server_ = builder.BuildAndStart();
            if (server_ && boundPort > 0) {
                *traceAddress = advertiseIp + ":" + ::std::to_string(boundPort);
                break;
            }
            runtime_->stop();
            if (server_) {
                server_->Shutdown();
            }
            queue_->Shutdown();
            // No RPCs have been requested and no event thread is running yet.
            void* tag = nullptr;
            bool ok = false;
            while (queue_->Next(&tag, &ok)) {
                runtime_->complete(tag, ok);
            }
            invoker_.reset();
            runtime_.reset();
            server_.reset();
            queue_.reset();
            boundPort = 0;
        }
        if (!server_) {
            return ::tl::make_unexpected(RegisterFailure(RegisterError::kUnavailable, 0, "service listener failed"));
        }
        constexpr ::std::size_t kServiceWorkers = 4;
        workers_.reserve(kServiceWorkers);
        for (::std::size_t index = 0; index < kServiceWorkers; ++index)
            workers_.emplace_back([this] { runJobs(); });
        invoker_->start();
        eventThread_ = ::std::thread([this] {
            void* tag = nullptr;
            bool ok = false;
            while (queue_->Next(&tag, &ok)) {
                runtime_->complete(tag, ok);
            }
        });

        ::rosa::service::Endpoint endpoint;
        endpoint.id = "grpc";
        endpoint.scope = scope_;
        endpoint.kind = ::rosa::service::EndpointKind::kGrpc;
        endpoint.grpc = ::rosa::service::GrpcLocator{advertiseIp, static_cast<uint32_t>(boundPort), serviceFqn_};
        return endpoint;
    }

    ::tl::expected<void, RegisterFailure> openBusinessAdmission() override {
        businessAdmission_.store(true);
        return {};
    }

    void stop() noexcept override {
        if (runtime_) {
            runtime_->stop();
        }
        if (server_) {
            server_->Shutdown();
        }
        if (queue_) {
            queue_->Shutdown();
        }
        if (eventThread_.joinable()) {
            eventThread_.join();
        }
        {
            ::std::lock_guard<::std::mutex> lock(jobsMutex_);
            jobsStopping_ = true;
        }
        jobsWakeup_.notify_all();
        for (auto& worker : workers_)
            if (worker.joinable())
                worker.join();
        workers_.clear();
        invoker_.reset();
        runtime_.reset();
        server_.reset();
        queue_.reset();
    }

   private:
    void runJobs() {
        while (true) {
            ::std::function<void()> job;
            {
                ::std::unique_lock<::std::mutex> lock(jobsMutex_);
                jobsWakeup_.wait(lock, [this] { return jobsStopping_ || !jobs_.empty(); });
                if (jobs_.empty()) {
                    return;
                }
                job = ::std::move(jobs_.front());
                jobs_.pop();
            }
            job();
        }
    }

    ::std::shared_ptr<Service> implementation_;
    ::std::string serviceFqn_;
    ::rosa::service::EndpointScope scope_;
    ::std::unique_ptr<::grpc::ServerCompletionQueue> queue_;
    ::std::shared_ptr<Runtime> runtime_;
    ::std::shared_ptr<ServantInvoker> invoker_;
    ::std::unique_ptr<::grpc::Server> server_;
    ::std::thread eventThread_;
    ::std::vector<::std::thread> workers_;
    ::std::mutex jobsMutex_;
    ::std::condition_variable jobsWakeup_;
    ::std::queue<::std::function<void()>> jobs_;
    bool jobsStopping_ = false;
    ::std::atomic<bool> businessAdmission_{false};
};

} // namespace rosa::detail
