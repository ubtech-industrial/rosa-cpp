// ts2x-generated: DO NOT EDIT.
#pragma once

#include <grpcpp/grpcpp.h>

#include <memory>
#include <utility>

#include "rosa/hardware/Joint.h"
#include "rosa/hardware/detail/HardwareRemoteRuntime.h"

namespace rosa::hardware::detail {

class JointControlServiceGrpcClient;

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
class JointControlServiceGrpcProxy final : public ::rosa::hardware::JointControlService {
   public:
    JointControlServiceGrpcProxy(::std::shared_ptr<::grpc::Channel> channel, ::std::shared_ptr<RemoteRuntime> runtime);
    JointControlServiceGrpcProxy(const JointControlServiceGrpcProxy&) = delete;
    JointControlServiceGrpcProxy& operator=(const JointControlServiceGrpcProxy&) = delete;
    JointControlServiceGrpcProxy(JointControlServiceGrpcProxy&&) = delete;
    JointControlServiceGrpcProxy& operator=(JointControlServiceGrpcProxy&&) = delete;
    ~JointControlServiceGrpcProxy() override;

    ::async::task<::tl::expected<::std::vector<::std::string>, ::rosa::Failure<::rosa::TransportError>>> getJointIds()
        override;

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::hardware::EnableJointError, ::rosa::TransportError>>>
    enable(::std::vector<::std::string> jointIds) override;

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>> disable(
        ::std::vector<::std::string> jointIds) override;

    ::rosa::StateView<::rosa::hardware::JointStatusGroup, ::rosa::Issue<::rosa::TransportError>> observeStatuses(
        ::std::vector<::std::string> jointIds) override;

    ::rosa::StateView<::rosa::hardware::JointStateGroup, ::rosa::Issue<::rosa::TransportError>> observeStates(
        ::std::vector<::std::string> jointIds) override;

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::hardware::SetJointTargetError, ::rosa::TransportError>>>
    setTargets(::std::vector<::rosa::hardware::JointTarget> targets) override;

   private:
    friend class JointControlServiceGrpcClient;
    JointControlServiceGrpcProxy(::std::shared_ptr<::grpc::Channel> channel, ::std::shared_ptr<RemoteRuntime> runtime,
                                 ::std::shared_ptr<ClientResources> calls);

    // One shared state per capability, each of which owns the Domain handle
    // a subscriber holds and the connection that feeds it.
    struct Impl;
    ::std::unique_ptr<Impl> impl_;
};

// Owns calls and capability sources while borrowing host resources. Retained proxies remain safe after close.
class JointControlServiceGrpcClient final {
   public:
    JointControlServiceGrpcClient(::std::shared_ptr<::grpc::Channel> channel, ::std::shared_ptr<RemoteRuntime> runtime)
        : calls_(::std::make_shared<ClientResources>(runtime->max_client_unary())),
          proxy_(new JointControlServiceGrpcProxy(::std::move(channel), ::std::move(runtime), calls_)) {
    }
    ~JointControlServiceGrpcClient() {
        close();
    }
    JointControlServiceGrpcClient(const JointControlServiceGrpcClient&) = delete;
    JointControlServiceGrpcClient& operator=(const JointControlServiceGrpcClient&) = delete;
    ::std::shared_ptr<JointControlServiceGrpcProxy> proxy() const {
        return proxy_;
    }
    void close() noexcept {
        calls_->close();
    }

   private:
    ::std::shared_ptr<ClientResources> calls_;
    ::std::shared_ptr<JointControlServiceGrpcProxy> proxy_;
};

} // namespace rosa::hardware::detail
