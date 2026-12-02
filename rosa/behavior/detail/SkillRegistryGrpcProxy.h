// ts2x-generated: DO NOT EDIT.
#pragma once

#include <grpcpp/grpcpp.h>

#include <memory>
#include <utility>

#include "rosa/behavior/detail/BehaviorRemoteRuntime.h"
#include "rosa/behavior/detail/SkillRegistry.h"

namespace rosa::behavior::detail {

class SkillRegistryGrpcClient;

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
class SkillRegistryGrpcProxy final : public ::rosa::behavior::detail::SkillRegistry {
   public:
    SkillRegistryGrpcProxy(::std::shared_ptr<::grpc::Channel> channel, ::std::shared_ptr<RemoteRuntime> runtime);
    SkillRegistryGrpcProxy(const SkillRegistryGrpcProxy&) = delete;
    SkillRegistryGrpcProxy& operator=(const SkillRegistryGrpcProxy&) = delete;
    SkillRegistryGrpcProxy(SkillRegistryGrpcProxy&&) = delete;
    SkillRegistryGrpcProxy& operator=(SkillRegistryGrpcProxy&&) = delete;
    ~SkillRegistryGrpcProxy() override;

    ::async::task<::tl::expected<
        ::std::string, ::rosa::Failure<::rosa::behavior::detail::RegisterSkillsError, ::rosa::TransportError>>>
    registerSkills(::std::vector<::rosa::behavior::QualifiedSkillMetadata> skills) override;

    ::async::task<::tl::expected<
        ::std::string, ::rosa::Failure<::rosa::behavior::detail::ResumeSkillHostSessionError, ::rosa::TransportError>>>
    resumeSession(::rosa::behavior::SkillHostSessionId sessionId) override;

    ::async::task<
        ::tl::expected<void, ::rosa::Failure<::rosa::behavior::detail::UnregisterSkillsError, ::rosa::TransportError>>>
    unregisterSkills(::rosa::behavior::SkillHostSessionId sessionId) override;

   private:
    friend class SkillRegistryGrpcClient;
    SkillRegistryGrpcProxy(::std::shared_ptr<::grpc::Channel> channel, ::std::shared_ptr<RemoteRuntime> runtime,
                           ::std::shared_ptr<ClientResources> calls);

    // One shared state per capability, each of which owns the Domain handle
    // a subscriber holds and the connection that feeds it.
    struct Impl;
    ::std::unique_ptr<Impl> impl_;
};

// Owns calls and capability sources while borrowing host resources. Retained proxies remain safe after close.
class SkillRegistryGrpcClient final {
   public:
    SkillRegistryGrpcClient(::std::shared_ptr<::grpc::Channel> channel, ::std::shared_ptr<RemoteRuntime> runtime)
        : calls_(::std::make_shared<ClientResources>(runtime->max_client_unary())),
          proxy_(new SkillRegistryGrpcProxy(::std::move(channel), ::std::move(runtime), calls_)) {
    }
    ~SkillRegistryGrpcClient() {
        close();
    }
    SkillRegistryGrpcClient(const SkillRegistryGrpcClient&) = delete;
    SkillRegistryGrpcClient& operator=(const SkillRegistryGrpcClient&) = delete;
    ::std::shared_ptr<SkillRegistryGrpcProxy> proxy() const {
        return proxy_;
    }
    void close() noexcept {
        calls_->close();
    }

   private:
    ::std::shared_ptr<ClientResources> calls_;
    ::std::shared_ptr<SkillRegistryGrpcProxy> proxy_;
};

} // namespace rosa::behavior::detail
