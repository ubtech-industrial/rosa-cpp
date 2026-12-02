// ts2x-generated: DO NOT EDIT.
#pragma once

#include <grpcpp/grpcpp.h>

#include <memory>
#include <utility>

#include "rosa/behavior/detail/BehaviorRemoteRuntime.h"
#include "rosa/behavior/detail/SkillExecutionGateway.h"

namespace rosa::behavior::detail {

class SkillExecutionGatewayGrpcClient;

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
class SkillExecutionGatewayGrpcProxy final : public ::rosa::behavior::detail::SkillExecutionGateway {
   public:
    SkillExecutionGatewayGrpcProxy(::std::shared_ptr<::grpc::Channel> channel,
                                   ::std::shared_ptr<RemoteRuntime> runtime);
    SkillExecutionGatewayGrpcProxy(const SkillExecutionGatewayGrpcProxy&) = delete;
    SkillExecutionGatewayGrpcProxy& operator=(const SkillExecutionGatewayGrpcProxy&) = delete;
    SkillExecutionGatewayGrpcProxy(SkillExecutionGatewayGrpcProxy&&) = delete;
    SkillExecutionGatewayGrpcProxy& operator=(SkillExecutionGatewayGrpcProxy&&) = delete;
    ~SkillExecutionGatewayGrpcProxy() override;

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                       ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>>
    reportProgress(::rosa::behavior::SkillHostSessionId sessionId, ::rosa::behavior::SkillExecutionId executionId,
                   ::rosa::behavior::JsonDocument progress) override;

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                       ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>>
    reportCheckpoint(::rosa::behavior::SkillHostSessionId sessionId, ::rosa::behavior::SkillExecutionId executionId,
                     ::rosa::behavior::JsonDocument checkpoint) override;

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                       ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>>
    reportPaused(::rosa::behavior::SkillHostSessionId sessionId,
                 ::rosa::behavior::SkillExecutionId executionId) override;

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                       ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>>
    reportResumeIntervention(::rosa::behavior::SkillHostSessionId sessionId,
                             ::rosa::behavior::SkillExecutionId executionId) override;

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                       ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>>
    clearResumeIntervention(::rosa::behavior::SkillHostSessionId sessionId,
                            ::rosa::behavior::SkillExecutionId executionId) override;

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                       ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>>
    reportSucceeded(::rosa::behavior::SkillHostSessionId sessionId, ::rosa::behavior::SkillExecutionId executionId,
                    ::tl::optional<::rosa::behavior::JsonDocument> result) override;

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                       ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>>
    reportFailed(::rosa::behavior::SkillHostSessionId sessionId, ::rosa::behavior::SkillExecutionId executionId,
                 ::rosa::behavior::JsonDocument failure) override;

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                       ::rosa::behavior::SkillReportingError, ::rosa::TransportError>>>
    reportStopped(::rosa::behavior::SkillHostSessionId sessionId,
                  ::rosa::behavior::SkillExecutionId executionId) override;

    ::async::task<::tl::expected<::rosa::behavior::SkillExecution,
                                 ::rosa::Failure<::rosa::behavior::detail::SkillHostSessionError,
                                                 ::rosa::behavior::StartChildSkillError, ::rosa::TransportError>>>
    startChild(::rosa::behavior::SkillHostSessionId sessionId, ::rosa::behavior::SkillExecutionId parentExecutionId,
               ::rosa::behavior::SkillRef skillRef,
               ::tl::optional<::rosa::behavior::JsonDocument> instruction) override;

    ::async::task<
        ::tl::expected<void, ::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError,
                                             ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>>
    pauseChild(::rosa::behavior::SkillHostSessionId sessionId, ::rosa::behavior::SkillExecutionId parentExecutionId,
               ::rosa::behavior::SkillExecutionId childExecutionId) override;

    ::async::task<
        ::tl::expected<void, ::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError,
                                             ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>>
    resumeChild(::rosa::behavior::SkillHostSessionId sessionId, ::rosa::behavior::SkillExecutionId parentExecutionId,
                ::rosa::behavior::SkillExecutionId childExecutionId) override;

    ::async::task<
        ::tl::expected<void, ::rosa::Failure<::rosa::behavior::ChildSkillSchedulingError,
                                             ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>>
    stopChild(::rosa::behavior::SkillHostSessionId sessionId, ::rosa::behavior::SkillExecutionId parentExecutionId,
              ::rosa::behavior::SkillExecutionId childExecutionId) override;

    ::rosa::StateView<::rosa::behavior::SkillStatus,
                      ::rosa::Issue<::rosa::behavior::ChildSkillObservationError,
                                    ::rosa::behavior::detail::SkillHostSessionError, ::rosa::TransportError>>
    observeChildStatus(::rosa::behavior::SkillHostSessionId sessionId,
                       ::rosa::behavior::SkillExecutionId parentExecutionId,
                       ::rosa::behavior::SkillExecutionId childExecutionId) const override;

   private:
    friend class SkillExecutionGatewayGrpcClient;
    SkillExecutionGatewayGrpcProxy(::std::shared_ptr<::grpc::Channel> channel, ::std::shared_ptr<RemoteRuntime> runtime,
                                   ::std::shared_ptr<ClientResources> calls);

    // One shared state per capability, each of which owns the Domain handle
    // a subscriber holds and the connection that feeds it.
    struct Impl;
    ::std::unique_ptr<Impl> impl_;
};

// Owns calls and capability sources while borrowing host resources. Retained proxies remain safe after close.
class SkillExecutionGatewayGrpcClient final {
   public:
    SkillExecutionGatewayGrpcClient(::std::shared_ptr<::grpc::Channel> channel,
                                    ::std::shared_ptr<RemoteRuntime> runtime)
        : calls_(::std::make_shared<ClientResources>(runtime->max_client_unary())),
          proxy_(new SkillExecutionGatewayGrpcProxy(::std::move(channel), ::std::move(runtime), calls_)) {
    }
    ~SkillExecutionGatewayGrpcClient() {
        close();
    }
    SkillExecutionGatewayGrpcClient(const SkillExecutionGatewayGrpcClient&) = delete;
    SkillExecutionGatewayGrpcClient& operator=(const SkillExecutionGatewayGrpcClient&) = delete;
    ::std::shared_ptr<SkillExecutionGatewayGrpcProxy> proxy() const {
        return proxy_;
    }
    void close() noexcept {
        calls_->close();
    }

   private:
    ::std::shared_ptr<ClientResources> calls_;
    ::std::shared_ptr<SkillExecutionGatewayGrpcProxy> proxy_;
};

} // namespace rosa::behavior::detail
