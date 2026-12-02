// ts2x-generated: DO NOT EDIT.
#pragma once

#include <grpcpp/grpcpp.h>

#include <memory>
#include <utility>

#include "rosa/service/detail/RegistrationService.h"
#include "rosa/service/detail/ServiceRemoteRuntime.h"

namespace rosa::service::detail {

class RegistrationServiceGrpcClient;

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
class RegistrationServiceGrpcProxy final : public ::rosa::service::detail::RegistrationService {
   public:
    RegistrationServiceGrpcProxy(::std::shared_ptr<::grpc::Channel> channel, ::std::shared_ptr<RemoteRuntime> runtime);
    RegistrationServiceGrpcProxy(const RegistrationServiceGrpcProxy&) = delete;
    RegistrationServiceGrpcProxy& operator=(const RegistrationServiceGrpcProxy&) = delete;
    RegistrationServiceGrpcProxy(RegistrationServiceGrpcProxy&&) = delete;
    RegistrationServiceGrpcProxy& operator=(RegistrationServiceGrpcProxy&&) = delete;
    ~RegistrationServiceGrpcProxy() override;

    ::async::task<::tl::expected<::rosa::service::detail::SessionInfo, ::rosa::Failure<::rosa::TransportError>>>
    openSession() override;

    ::async::task<
        ::tl::expected<::std::string, ::rosa::Failure<::rosa::service::RegisterServiceError, ::rosa::TransportError>>>
    registerService(::std::string sessionId, ::rosa::service::ServiceKey key,
                    ::rosa::service::ServiceDescriptor serviceDescriptor) override;

    ::async::task<
        ::tl::expected<void, ::rosa::Failure<::rosa::service::ServiceStateReportingError, ::rosa::TransportError>>>
    reportServiceState(::std::string sessionId, ::rosa::service::ServiceKey key,
                       ::rosa::service::ServiceState state) override;

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>> unregisterService(
        ::std::string sessionId, ::rosa::service::ServiceKey key) override;

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>> keepAlive(
        ::std::string sessionId) override;

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>> closeSession(
        ::std::string sessionId) override;

   private:
    friend class RegistrationServiceGrpcClient;
    RegistrationServiceGrpcProxy(::std::shared_ptr<::grpc::Channel> channel, ::std::shared_ptr<RemoteRuntime> runtime,
                                 ::std::shared_ptr<ClientResources> calls);

    // One shared state per capability, each of which owns the Domain handle
    // a subscriber holds and the connection that feeds it.
    struct Impl;
    ::std::unique_ptr<Impl> impl_;
};

// Owns calls and capability sources while borrowing host resources. Retained proxies remain safe after close.
class RegistrationServiceGrpcClient final {
   public:
    RegistrationServiceGrpcClient(::std::shared_ptr<::grpc::Channel> channel, ::std::shared_ptr<RemoteRuntime> runtime)
        : calls_(::std::make_shared<ClientResources>(runtime->max_client_unary())),
          proxy_(new RegistrationServiceGrpcProxy(::std::move(channel), ::std::move(runtime), calls_)) {
    }
    ~RegistrationServiceGrpcClient() {
        close();
    }
    RegistrationServiceGrpcClient(const RegistrationServiceGrpcClient&) = delete;
    RegistrationServiceGrpcClient& operator=(const RegistrationServiceGrpcClient&) = delete;
    ::std::shared_ptr<RegistrationServiceGrpcProxy> proxy() const {
        return proxy_;
    }
    void close() noexcept {
        calls_->close();
    }

   private:
    ::std::shared_ptr<ClientResources> calls_;
    ::std::shared_ptr<RegistrationServiceGrpcProxy> proxy_;
};

} // namespace rosa::service::detail
