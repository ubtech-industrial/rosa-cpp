#pragma once

#include <rosa/context/detail/GrpcDynamicPort.h>
#include <rosa/context/detail/ServiceHosting.h>
#include <rosa/detail/RemoteInterceptors.h>
#include <rosa/remote/Endpoint.h>
#include <rosa/remote/Server.h>
#include <rosa/remote/ServiceBinding.h>

#include <memory>
#include <random>
#include <string>
#include <utility>
#include <vector>

namespace rosa::detail {

// Hosts a ts2x-generated ROSA service via rosa::remote::Server + ServiceBinding<Service>,
// preserving ROSA_GRPC_RESERVED_PORTS dynamic port selection, pre-activation admission
// gating via AdmissionGateInterceptor, and RPC tracing via RpcTraceServerInterceptor.
template <typename Service>
class RemoteServiceHost final : public HostedService {
   public:
    RemoteServiceHost(
        ::std::shared_ptr<Service> implementation, ::rosa::service::EndpointScope scope,
        ::std::string serviceFqn = ::std::string(::rosa::remote::ServiceBinding<Service>::metadata().wireServiceFqn))
        : implementation_(::std::move(implementation)),
          serviceFqn_(::std::move(serviceFqn)),
          scope_(scope),
          admissionGate_(::std::make_shared<AdmissionGateInterceptor>()),
          traceInterceptor_(::std::make_shared<RpcTraceServerInterceptor>()) {
    }

    ~RemoteServiceHost() override {
        stop();
    }

    ::tl::expected<::rosa::service::Endpoint, RegisterFailure> start(const ::std::string& advertiseIp) override {
        static const auto candidates = [] {
            const auto* reservedPorts = ::std::getenv("ROSA_GRPC_RESERVED_PORTS");
            return grpcDynamicPortCandidates(reservedPorts ? reservedPorts : "");
        }();
        if (candidates.empty()) {
            return ::tl::make_unexpected(RegisterFailure(
                RegisterError::kUnavailable, 0, "ROSA_GRPC_RESERVED_PORTS invalid or excludes all dynamic ports"));
        }

        static thread_local ::std::mt19937 generator{::std::random_device{}()};
        ::std::uniform_int_distribution<::std::size_t> distribution(0, candidates.size() - 1);

        int boundPort = 0;
        for (int attempt = 0; attempt < kGrpcDynamicPortAttempts; ++attempt) {
            const int candidatePort = candidates[distribution(generator)];
            ::rosa::remote::ServerOptions options;
            options.allowPortReuse = false;
            options.maxReceiveMessageBytes = 16 * 1024 * 1024;
            options.maxSendMessageBytes = 16 * 1024 * 1024;
            options.interceptors = {admissionGate_, traceInterceptor_};
            try {
                auto server = ::std::make_unique<::rosa::remote::Server>(::rosa::remote::Server::create(
                    ::rosa::remote::Endpoint("0.0.0.0:" + ::std::to_string(candidatePort)), ::std::move(options)));
                ::rosa::remote::ServiceBinding<Service>::registerTo(*server, implementation_);
                server->start();
                const auto actualPort = server->port();
                if (actualPort && *actualPort > 0) {
                    boundPort = *actualPort;
                    *traceInterceptor_->serverAddress() = advertiseIp + ":" + ::std::to_string(boundPort);
                    server_ = ::std::move(server);
                    break;
                }
                server->shutdown();
            } catch (const ::std::exception&) {
                boundPort = 0;
            }
        }

        if (!server_ || boundPort <= 0) {
            return ::tl::make_unexpected(RegisterFailure(RegisterError::kUnavailable, 0, "service listener failed"));
        }

        ::rosa::service::Endpoint endpoint;
        endpoint.id = "grpc";
        endpoint.scope = scope_;
        endpoint.kind = ::rosa::service::EndpointKind::kGrpc;
        endpoint.grpc = ::rosa::service::GrpcLocator{advertiseIp, static_cast<uint32_t>(boundPort), serviceFqn_};
        return endpoint;
    }

    ::tl::expected<void, RegisterFailure> openBusinessAdmission() override {
        admissionGate_->open();
        return {};
    }

    void stop() noexcept override {
        if (server_) {
            server_->shutdown();
            server_.reset();
        }
    }

   private:
    ::std::shared_ptr<Service> implementation_;
    ::std::string serviceFqn_;
    ::rosa::service::EndpointScope scope_;
    ::std::shared_ptr<AdmissionGateInterceptor> admissionGate_;
    ::std::shared_ptr<RpcTraceServerInterceptor> traceInterceptor_;
    ::std::unique_ptr<::rosa::remote::Server> server_;
};

} // namespace rosa::detail
