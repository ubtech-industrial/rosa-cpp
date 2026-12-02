// ts2x-generated: DO NOT EDIT.
#pragma once

#include <grpcpp/grpcpp.h>

#include <memory>
#include <utility>

#include "rosa/service/Discovery.h"
#include "rosa/service/detail/ServiceRemoteRuntime.h"

namespace rosa::service::detail {

class ServiceResolverGrpcClient;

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
class ServiceResolverGrpcProxy final : public ::rosa::service::ServiceResolver {
   public:
    ServiceResolverGrpcProxy(::std::shared_ptr<::grpc::Channel> channel, ::std::shared_ptr<RemoteRuntime> runtime);
    ServiceResolverGrpcProxy(const ServiceResolverGrpcProxy&) = delete;
    ServiceResolverGrpcProxy& operator=(const ServiceResolverGrpcProxy&) = delete;
    ServiceResolverGrpcProxy(ServiceResolverGrpcProxy&&) = delete;
    ServiceResolverGrpcProxy& operator=(ServiceResolverGrpcProxy&&) = delete;
    ~ServiceResolverGrpcProxy() override;

    ::async::task<::tl::expected<::std::vector<::rosa::service::ServiceDescriptor>,
                                 ::rosa::Failure<::rosa::service::ResolveError, ::rosa::TransportError>>>
    resolveServices(::rosa::service::ServiceKey key) override;

   private:
    friend class ServiceResolverGrpcClient;
    ServiceResolverGrpcProxy(::std::shared_ptr<::grpc::Channel> channel, ::std::shared_ptr<RemoteRuntime> runtime,
                             ::std::shared_ptr<ClientResources> calls);

    // One shared state per capability, each of which owns the Domain handle
    // a subscriber holds and the connection that feeds it.
    struct Impl;
    ::std::unique_ptr<Impl> impl_;
};

// Owns calls and capability sources while borrowing host resources. Retained proxies remain safe after close.
class ServiceResolverGrpcClient final {
   public:
    ServiceResolverGrpcClient(::std::shared_ptr<::grpc::Channel> channel, ::std::shared_ptr<RemoteRuntime> runtime)
        : calls_(::std::make_shared<ClientResources>(runtime->max_client_unary())),
          proxy_(new ServiceResolverGrpcProxy(::std::move(channel), ::std::move(runtime), calls_)) {
    }
    ~ServiceResolverGrpcClient() {
        close();
    }
    ServiceResolverGrpcClient(const ServiceResolverGrpcClient&) = delete;
    ServiceResolverGrpcClient& operator=(const ServiceResolverGrpcClient&) = delete;
    ::std::shared_ptr<ServiceResolverGrpcProxy> proxy() const {
        return proxy_;
    }
    void close() noexcept {
        calls_->close();
    }

   private:
    ::std::shared_ptr<ClientResources> calls_;
    ::std::shared_ptr<ServiceResolverGrpcProxy> proxy_;
};

} // namespace rosa::service::detail
