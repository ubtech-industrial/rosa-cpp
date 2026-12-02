// ts2x-generated: DO NOT EDIT.
#pragma once

#include <grpcpp/grpcpp.h>

#include <memory>
#include <utility>

#include "rosa/behavior/SkillCatalog.h"
#include "rosa/behavior/detail/BehaviorRemoteRuntime.h"

namespace rosa::behavior::detail {

class SkillCatalogGrpcClient;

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
class SkillCatalogGrpcProxy final : public ::rosa::behavior::SkillCatalog {
   public:
    SkillCatalogGrpcProxy(::std::shared_ptr<::grpc::Channel> channel, ::std::shared_ptr<RemoteRuntime> runtime);
    SkillCatalogGrpcProxy(const SkillCatalogGrpcProxy&) = delete;
    SkillCatalogGrpcProxy& operator=(const SkillCatalogGrpcProxy&) = delete;
    SkillCatalogGrpcProxy(SkillCatalogGrpcProxy&&) = delete;
    SkillCatalogGrpcProxy& operator=(SkillCatalogGrpcProxy&&) = delete;
    ~SkillCatalogGrpcProxy() override;

    ::async::task<::tl::expected<::std::vector<::rosa::behavior::QualifiedSkillMetadata>,
                                 ::rosa::Failure<::rosa::TransportError>>>
    listSkills(::tl::optional<::std::unordered_set<::std::string>> tags) const override;

    ::async::task<::tl::expected<::std::vector<::rosa::behavior::QualifiedSkillMetadata>,
                                 ::rosa::Failure<::rosa::TransportError>>>
    listSkillVersions(::rosa::behavior::SkillKey skillKey) const override;

    ::async::task<::tl::expected<::tl::optional<::rosa::behavior::QualifiedSkillMetadata>,
                                 ::rosa::Failure<::rosa::TransportError>>>
    getSkill(::rosa::behavior::SkillRef skillRef) const override;

   private:
    friend class SkillCatalogGrpcClient;
    SkillCatalogGrpcProxy(::std::shared_ptr<::grpc::Channel> channel, ::std::shared_ptr<RemoteRuntime> runtime,
                          ::std::shared_ptr<ClientResources> calls);

    // One shared state per capability, each of which owns the Domain handle
    // a subscriber holds and the connection that feeds it.
    struct Impl;
    ::std::unique_ptr<Impl> impl_;
};

// Owns calls and capability sources while borrowing host resources. Retained proxies remain safe after close.
class SkillCatalogGrpcClient final {
   public:
    SkillCatalogGrpcClient(::std::shared_ptr<::grpc::Channel> channel, ::std::shared_ptr<RemoteRuntime> runtime)
        : calls_(::std::make_shared<ClientResources>(runtime->max_client_unary())),
          proxy_(new SkillCatalogGrpcProxy(::std::move(channel), ::std::move(runtime), calls_)) {
    }
    ~SkillCatalogGrpcClient() {
        close();
    }
    SkillCatalogGrpcClient(const SkillCatalogGrpcClient&) = delete;
    SkillCatalogGrpcClient& operator=(const SkillCatalogGrpcClient&) = delete;
    ::std::shared_ptr<SkillCatalogGrpcProxy> proxy() const {
        return proxy_;
    }
    void close() noexcept {
        calls_->close();
    }

   private:
    ::std::shared_ptr<ClientResources> calls_;
    ::std::shared_ptr<SkillCatalogGrpcProxy> proxy_;
};

} // namespace rosa::behavior::detail
