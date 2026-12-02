// ts2x-generated: DO NOT EDIT.
#pragma once

#include <grpcpp/grpcpp.h>

#include <memory>
#include <utility>

#include "rosa/behavior/detail/BehaviorRemoteRuntime.h"
#include "rosa/behavior/detail/SkillHost.h"

namespace rosa::behavior::detail {

class SkillHostGrpcClient;

// The client half of a Remote binding.
//
// It implements the Domain interface over the channel it is given and
// the runtime whose event loop delivers its completions.  It creates no
// channel, starts no server and holds no thread: the connection, the
// queues and the executor belong to the caller, and so does driving them.
//
// A capability is opened by its first subscriber and cancelled by its
// last, so a proxy that is built and never subscribed to issues no RPC.
// Destruction cancels this proxy's unary calls. Capability
// handles independently retain their sources and active subscriptions.
class SkillHostGrpcProxy final : public ::rosa::behavior::detail::SkillHost {
   public:
    SkillHostGrpcProxy(::std::shared_ptr<::grpc::Channel> channel, ::std::shared_ptr<RemoteRuntime> runtime);
    SkillHostGrpcProxy(const SkillHostGrpcProxy&) = delete;
    SkillHostGrpcProxy& operator=(const SkillHostGrpcProxy&) = delete;
    SkillHostGrpcProxy(SkillHostGrpcProxy&&) = delete;
    SkillHostGrpcProxy& operator=(SkillHostGrpcProxy&&) = delete;
    ~SkillHostGrpcProxy() override;

    ::async::task<::tl::expected<
        void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                              ::rosa::behavior::detail::StartSkillExecutionError, ::rosa::TransportError>>>
    startExecution(::rosa::behavior::SkillHostSessionId sessionId, ::rosa::behavior::SkillExecution execution) override;

    ::async::task<
        ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::RestoreSkillExecutionError,
                                             ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>>
    restoreExecution(::rosa::behavior::SkillHostSessionId sessionId,
                     ::rosa::behavior::SkillExecution execution) override;

    ::async::task<
        ::tl::expected<::std::chrono::duration<int64_t, ::std::nano>,
                       ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                                       ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>>
    pauseExecution(::rosa::behavior::SkillHostSessionId sessionId,
                   ::rosa::behavior::SkillExecutionId executionId) override;

    ::async::task<
        ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                                             ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>>
    resumeExecution(::rosa::behavior::SkillHostSessionId sessionId,
                    ::rosa::behavior::SkillExecutionId executionId) override;

    ::async::task<
        ::tl::expected<::std::chrono::duration<int64_t, ::std::nano>,
                       ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                                       ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>>
    stopExecution(::rosa::behavior::SkillHostSessionId sessionId,
                  ::rosa::behavior::SkillExecutionId executionId) override;

    ::async::task<
        ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::ControlSkillExecutionError,
                                             ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>>
    notifyEStop(::rosa::behavior::SkillHostSessionId sessionId, ::rosa::behavior::SkillExecutionId executionId,
                ::rosa::behavior::EStopAction action) override;

   private:
    friend class SkillHostGrpcClient;
    SkillHostGrpcProxy(::std::shared_ptr<::grpc::Channel> channel, ::std::shared_ptr<RemoteRuntime> runtime,
                       ::std::shared_ptr<ClientResources> calls);

    // One shared state per capability, each of which owns the Domain handle
    // a subscriber holds and the connection that feeds it.
    struct Impl;
    ::std::unique_ptr<Impl> impl_;
};

// Owns calls and capability sources while borrowing host resources. Retained proxies remain safe after close.
class SkillHostGrpcClient final {
   public:
    SkillHostGrpcClient(::std::shared_ptr<::grpc::Channel> channel, ::std::shared_ptr<RemoteRuntime> runtime)
        : calls_(::std::make_shared<ClientResources>(runtime->max_client_unary())),
          proxy_(new SkillHostGrpcProxy(::std::move(channel), ::std::move(runtime), calls_)) {
    }
    ~SkillHostGrpcClient() {
        close();
    }
    SkillHostGrpcClient(const SkillHostGrpcClient&) = delete;
    SkillHostGrpcClient& operator=(const SkillHostGrpcClient&) = delete;
    ::std::shared_ptr<SkillHostGrpcProxy> proxy() const {
        return proxy_;
    }
    void close() noexcept {
        calls_->close();
    }

   private:
    ::std::shared_ptr<ClientResources> calls_;
    ::std::shared_ptr<SkillHostGrpcProxy> proxy_;
};

} // namespace rosa::behavior::detail
