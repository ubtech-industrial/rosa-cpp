#pragma once

#include <grpcpp/grpcpp.h>
#include <rosa/context/detail/GrpcDynamicPort.h>
#include <rosa/context/detail/ServiceHosting.h>

#include <memory>
#include <string>
#include <utility>

namespace rosa::detail {

// Hosts an existing gRPC CallbackService on a dedicated dynamically assigned
// port. Legacy generated CallbackService adapters can therefore participate in
// ROSA registration while their domain-specific Context bindings are migrated.
template <typename CallbackService>
class GrpcCallbackServiceHost final : public HostedService {
   public:
    GrpcCallbackServiceHost(::std::shared_ptr<CallbackService> service, ::std::string serviceFqn,
                            ::rosa::service::EndpointScope scope)
        : service_(::std::move(service)), serviceFqn_(::std::move(serviceFqn)), scope_(scope) {
    }

    ~GrpcCallbackServiceHost() override {
        stop();
    }

    ::tl::expected<::rosa::service::Endpoint, RegisterFailure> start(const ::std::string& advertiseIp) override {
        if (!service_) {
            return ::tl::make_unexpected(
                RegisterFailure(RegisterError::kInvalidArgument, 0, "gRPC callback service is required"));
        }

        int boundPort = 0;
        for (int attempt = 0; attempt < kGrpcDynamicPortAttempts; ++attempt) {
            ::grpc::ServerBuilder builder;
            if (!addGrpcDynamicListeningPort(builder, boundPort)) {
                return ::tl::make_unexpected(RegisterFailure(
                    RegisterError::kUnavailable, 0, "ROSA_GRPC_RESERVED_PORTS invalid or excludes all dynamic ports"));
            }
            builder.RegisterService(service_.get());
            server_ = builder.BuildAndStart();
            if (server_ && boundPort > 0) {
                break;
            }
            stop();
            boundPort = 0;
        }
        if (!server_) {
            return ::tl::make_unexpected(RegisterFailure(RegisterError::kUnavailable, 0, "service listener failed"));
        }

        ::rosa::service::Endpoint endpoint;
        endpoint.id = "grpc";
        endpoint.scope = scope_;
        endpoint.kind = ::rosa::service::EndpointKind::kGrpc;
        endpoint.grpc = ::rosa::service::GrpcLocator{advertiseIp, static_cast<uint32_t>(boundPort), serviceFqn_};
        return endpoint;
    }

    void stop() noexcept override {
        if (server_) {
            server_->Shutdown();
            server_.reset();
        }
    }

   private:
    ::std::shared_ptr<CallbackService> service_;
    ::std::string serviceFqn_;
    ::rosa::service::EndpointScope scope_;
    ::std::unique_ptr<::grpc::Server> server_;
};

} // namespace rosa::detail
