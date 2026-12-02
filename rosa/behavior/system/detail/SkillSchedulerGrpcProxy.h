// ts2x-generated: DO NOT EDIT.
#pragma once

#include <grpcpp/grpcpp.h>

#include <memory>
#include <utility>

#include "rosa/behavior/system/SkillScheduler.h"
#include "rosa/behavior/system/detail/SystemRemoteRuntime.h"

namespace rosa::behavior::system::detail {

class SkillSchedulerGrpcClient;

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
class SkillSchedulerGrpcProxy final : public ::rosa::behavior::system::SkillScheduler {
   public:
    SkillSchedulerGrpcProxy(::std::shared_ptr<::grpc::Channel> channel, ::std::shared_ptr<RemoteRuntime> runtime);
    SkillSchedulerGrpcProxy(const SkillSchedulerGrpcProxy&) = delete;
    SkillSchedulerGrpcProxy& operator=(const SkillSchedulerGrpcProxy&) = delete;
    SkillSchedulerGrpcProxy(SkillSchedulerGrpcProxy&&) = delete;
    SkillSchedulerGrpcProxy& operator=(SkillSchedulerGrpcProxy&&) = delete;
    ~SkillSchedulerGrpcProxy() override;

    ::async::task<::tl::expected<::rosa::behavior::SkillExecution,
                                 ::rosa::Failure<::rosa::behavior::system::StartSkillError, ::rosa::TransportError>>>
    startSkill(::rosa::behavior::SkillRef skillRef,
               ::tl::optional<::rosa::behavior::JsonDocument> instruction) override;

    ::async::task<::tl::expected<::rosa::behavior::SkillExecution,
                                 ::rosa::Failure<::rosa::behavior::system::RestoreSkillError, ::rosa::TransportError>>>
    restoreSkill(::rosa::behavior::SkillRef skillRef, ::tl::optional<::rosa::behavior::JsonDocument> instruction,
                 ::rosa::behavior::JsonDocument checkpoint) override;

    ::async::task<
        ::tl::expected<void, ::rosa::Failure<::rosa::behavior::system::SkillSchedulingError, ::rosa::TransportError>>>
    pauseSkill(::rosa::behavior::SkillExecutionId executionId) override;

    ::async::task<
        ::tl::expected<void, ::rosa::Failure<::rosa::behavior::system::SkillSchedulingError, ::rosa::TransportError>>>
    resumeSkill(::rosa::behavior::SkillExecutionId executionId) override;

    ::async::task<
        ::tl::expected<void, ::rosa::Failure<::rosa::behavior::system::SkillSchedulingError, ::rosa::TransportError>>>
    clearResumeIntervention(::rosa::behavior::SkillExecutionId executionId) override;

    ::async::task<
        ::tl::expected<void, ::rosa::Failure<::rosa::behavior::system::SkillSchedulingError, ::rosa::TransportError>>>
    stopSkill(::rosa::behavior::SkillExecutionId executionId) override;

    ::async::task<
        ::tl::expected<::std::vector<::rosa::behavior::SkillExecution>, ::rosa::Failure<::rosa::TransportError>>>
    listInFlightSkillExecutions() const override;

    ::async::task<
        ::tl::expected<::tl::optional<::rosa::behavior::SkillExecution>, ::rosa::Failure<::rosa::TransportError>>>
    getInFlightSkillExecution(::rosa::behavior::SkillExecutionId executionId) const override;

    ::rosa::StateView<::rosa::behavior::SkillStatus,
                      ::rosa::Issue<::rosa::behavior::system::SkillObservationError, ::rosa::TransportError>>
    observeSkillStatus(::rosa::behavior::SkillExecutionId executionId) const override;

    ::async::task<
        ::tl::expected<bool, ::rosa::Failure<::rosa::behavior::system::SkillObservationError, ::rosa::TransportError>>>
    queryResumeInterventionRequired(::rosa::behavior::SkillExecutionId executionId) const override;

   private:
    friend class SkillSchedulerGrpcClient;
    SkillSchedulerGrpcProxy(::std::shared_ptr<::grpc::Channel> channel, ::std::shared_ptr<RemoteRuntime> runtime,
                            ::std::shared_ptr<ClientResources> calls);

    // One shared state per capability, each of which owns the Domain handle
    // a subscriber holds and the connection that feeds it.
    struct Impl;
    ::std::unique_ptr<Impl> impl_;
};

// Owns calls and capability sources while borrowing host resources. Retained proxies remain safe after close.
class SkillSchedulerGrpcClient final {
   public:
    SkillSchedulerGrpcClient(::std::shared_ptr<::grpc::Channel> channel, ::std::shared_ptr<RemoteRuntime> runtime)
        : calls_(::std::make_shared<ClientResources>(runtime->max_client_unary())),
          proxy_(new SkillSchedulerGrpcProxy(::std::move(channel), ::std::move(runtime), calls_)) {
    }
    ~SkillSchedulerGrpcClient() {
        close();
    }
    SkillSchedulerGrpcClient(const SkillSchedulerGrpcClient&) = delete;
    SkillSchedulerGrpcClient& operator=(const SkillSchedulerGrpcClient&) = delete;
    ::std::shared_ptr<SkillSchedulerGrpcProxy> proxy() const {
        return proxy_;
    }
    void close() noexcept {
        calls_->close();
    }

   private:
    ::std::shared_ptr<ClientResources> calls_;
    ::std::shared_ptr<SkillSchedulerGrpcProxy> proxy_;
};

} // namespace rosa::behavior::system::detail
