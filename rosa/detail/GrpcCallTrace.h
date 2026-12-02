#pragma once

#include <google/protobuf/dynamic_message.h>
#include <grpcpp/create_channel.h>
#include <grpcpp/grpcpp.h>
#include <grpcpp/support/client_interceptor.h>
#include <grpcpp/support/server_interceptor.h>

#include "rosa/detail/RpcInterception.h"

namespace rosa::detail {

template <class Metadata>
void readGrpcPeer(RpcCallContext& context, const Metadata& metadata) {
    for (const auto& entry : metadata) {
        const ::std::string key(entry.first.data(), entry.first.size());
        const ::std::string value(entry.second.data(), entry.second.size());
        if (key == "rosa-server")
            context.server = value;
        if (key == "rosa-server-address")
            context.serverAddress = value;
        if (key == "rosa-client-address")
            context.clientAddress = value;
    }
}

template <class Metadata>
void writeGrpcPeer(const RpcCallContext& context, Metadata& metadata) {
    metadata.emplace("rosa-server", context.server);
    metadata.emplace("rosa-server-address", context.serverAddress);
    metadata.emplace("rosa-client-address", context.clientAddress);
}

inline RpcCallContext grpcTraceContext(const char* path, const char* side, bool streaming) {
    RpcCallContext context;
    context.requestId = rpcRequestId();
    context.side = side;
    context.transport = "grpc";
    context.streaming = streaming;
    const ::std::string method(path);
    const auto slash = method.find_last_of('/');
    const auto dot = method.find_last_of('.', slash);
    context.service =
        method.substr(dot == ::std::string::npos ? 1 : dot + 1, slash - (dot == ::std::string::npos ? 1 : dot + 1));
    context.method = method.substr(slash + 1);
    return context;
}

// Decode the schema's result envelope, without casting an untyped gRPC message.
// Unknown/unrecognized schemas remain UNKNOWN rather than claiming success.
inline RpcCallResult grpcEnvelopeResult(const char* path, ::grpc::ByteBuffer* buffer) {
    if (!buffer)
        return {};
    ::std::string method(path);
    const auto slash = method.find_last_of('/');
    auto* service =
        ::google::protobuf::DescriptorPool::generated_pool()->FindServiceByName(method.substr(1, slash - 1));
    auto* descriptor = service ? service->FindMethodByName(method.substr(slash + 1)) : nullptr;
    if (!descriptor)
        return {};
    ::google::protobuf::DynamicMessageFactory factory;
    ::std::unique_ptr<::google::protobuf::Message> message(factory.GetPrototype(descriptor->output_type())->New());
    ::std::vector<::grpc::Slice> slices;
    if (!buffer->Dump(&slices).ok())
        return {};
    ::std::string bytes;
    for (const auto& slice : slices)
        bytes.append(reinterpret_cast<const char*>(slice.begin()), slice.size());
    if (!message->ParseFromString(bytes))
        return {};
    auto* error = message->GetDescriptor()->FindFieldByName("error");
    if (!error || error->cpp_type() != ::google::protobuf::FieldDescriptor::CPPTYPE_MESSAGE)
        return {"OK", "UNKNOWN", {}};
    auto* reflection = message->GetReflection();
    if (!reflection->HasField(*message, error))
        return {"OK", "OK", {}};
    const auto& failure = reflection->GetMessage(*message, error);
    auto* reason = failure.GetDescriptor()->FindOneofByName("reason");
    auto* active = reason ? failure.GetReflection()->GetOneofFieldDescriptor(failure, reason) : nullptr;
    return {active && active->name() == "transport_error" ? "ERROR" : "OK", "ERROR",
            active ? active->name() : "unrecognized error envelope"};
}

class GrpcTraceClient final : public ::grpc::experimental::Interceptor {
   public:
    explicit GrpcTraceClient(::grpc::experimental::ClientRpcInfo* info) {
        if (!rpcInterceptionEnabled())
            return;
        auto context = grpcTraceContext(info->method(), "client",
                                        info->type() != ::grpc::experimental::ClientRpcInfo::Type::UNARY);
        context.client = traceProcess();
        context.server = "unknown";
        call_ = RpcCall::start(::std::move(context));
    }
    void Intercept(::grpc::experimental::InterceptorBatchMethods* methods) override {
        using Hook = ::grpc::experimental::InterceptionHookPoints;
        if (call_ && methods->QueryInterceptionHookPoint(Hook::PRE_SEND_INITIAL_METADATA)) {
            auto* metadata = methods->GetSendInitialMetadata();
            metadata->emplace("rosa-caller", call_->context.client);
            metadata->emplace("rosa-request-id", call_->context.requestId);
        }
        if (call_ && methods->QueryInterceptionHookPoint(Hook::POST_RECV_INITIAL_METADATA)) {
            readGrpcPeer(call_->context, *methods->GetRecvInitialMetadata());
        }
        if (call_ && methods->QueryInterceptionHookPoint(Hook::POST_RECV_STATUS)) {
            RpcCallResult result;
            readGrpcPeer(call_->context, *methods->GetRecvTrailingMetadata());
            for (const auto& entry : *methods->GetRecvTrailingMetadata()) {
                const ::std::string key(entry.first.data(), entry.first.size());
                const ::std::string value(entry.second.data(), entry.second.size());
                if (key == "rosa-result-status")
                    result.resultStatus = value;
                if (key == "rosa-transport-status")
                    result.transportStatus = value;
                if (key == "rosa-result-error")
                    result.error = value;
            }
            const auto* status = methods->GetRecvStatus();
            if (!status->ok()) {
                result.transportStatus = status->error_code() == ::grpc::StatusCode::CANCELLED           ? "CANCELLED"
                                         : status->error_code() == ::grpc::StatusCode::DEADLINE_EXCEEDED ? "TIMEOUT"
                                                                                                         : "ERROR";
                result.error = status->error_message();
            }
            call_->finish(::std::move(result));
        }
        methods->Proceed();
    }

   private:
    ::std::shared_ptr<RpcCall> call_;
};

class GrpcTraceClientFactory final : public ::grpc::experimental::ClientInterceptorFactoryInterface {
   public:
    ::grpc::experimental::Interceptor* CreateClientInterceptor(::grpc::experimental::ClientRpcInfo* info) override {
        return new GrpcTraceClient(info);
    }
};

inline ::std::shared_ptr<::grpc::Channel> createTracedGrpcChannel(
    const ::std::string& target, ::std::shared_ptr<::grpc::ChannelCredentials> credentials,
    const ::grpc::ChannelArguments& arguments) {
    ::std::vector<::std::unique_ptr<::grpc::experimental::ClientInterceptorFactoryInterface>> factories;
    factories.push_back(::std::make_unique<GrpcTraceClientFactory>());
    return ::grpc::experimental::CreateCustomChannelWithInterceptors(target, ::std::move(credentials), arguments,
                                                                     ::std::move(factories));
}

class GrpcTraceServer final : public ::grpc::experimental::Interceptor {
   public:
    GrpcTraceServer(::grpc::experimental::ServerRpcInfo* info, ::std::shared_ptr<::std::string> address)
        : info_(info), address_(::std::move(address)) {
    }
    void Intercept(::grpc::experimental::InterceptorBatchMethods* methods) override {
        using Hook = ::grpc::experimental::InterceptionHookPoints;
        if (rpcInterceptionEnabled() && methods->QueryInterceptionHookPoint(Hook::POST_RECV_INITIAL_METADATA)) {
            auto context = grpcTraceContext(info_->method(), "server",
                                            info_->type() != ::grpc::experimental::ServerRpcInfo::Type::UNARY);
            context.client = "unknown";
            context.server = traceProcess();
            context.clientAddress = info_->server_context()->peer();
            context.serverAddress = *address_;
            for (const auto& entry : *methods->GetRecvInitialMetadata()) {
                const ::std::string key(entry.first.data(), entry.first.size());
                const ::std::string value(entry.second.data(), entry.second.size());
                if (key == "rosa-caller")
                    context.client = value;
                if (key == "rosa-request-id" && value.size() <= 128)
                    context.requestId = value;
            }
            call_ = RpcCall::start(::std::move(context));
        }
        if (call_ && methods->QueryInterceptionHookPoint(Hook::PRE_SEND_INITIAL_METADATA)) {
            auto* metadata = methods->GetSendInitialMetadata();
            writeGrpcPeer(call_->context, *metadata);
        }
        if (call_ && !call_->context.streaming && methods->QueryInterceptionHookPoint(Hook::PRE_SEND_MESSAGE))
            result_ = grpcEnvelopeResult(info_->method(), methods->GetSerializedSendMessage());
        if (call_ && methods->QueryInterceptionHookPoint(Hook::PRE_SEND_STATUS)) {
            const auto status = methods->GetSendStatus();
            if (!status.ok()) {
                result_.transportStatus = status.error_code() == ::grpc::StatusCode::CANCELLED           ? "CANCELLED"
                                          : status.error_code() == ::grpc::StatusCode::DEADLINE_EXCEEDED ? "TIMEOUT"
                                                                                                         : "ERROR";
                result_.error = status.error_message();
            }
            auto* metadata = methods->GetSendTrailingMetadata();
            writeGrpcPeer(call_->context, *metadata);
            metadata->emplace("rosa-result-status", result_.resultStatus);
            metadata->emplace("rosa-transport-status", result_.transportStatus);
            metadata->emplace("rosa-result-error", result_.error);
            call_->finish(result_);
        }
        methods->Proceed();
    }

   private:
    ::grpc::experimental::ServerRpcInfo* info_;
    ::std::shared_ptr<::std::string> address_;
    ::std::shared_ptr<RpcCall> call_;
    RpcCallResult result_;
};

class GrpcTraceServerFactory final : public ::grpc::experimental::ServerInterceptorFactoryInterface {
   public:
    explicit GrpcTraceServerFactory(::std::shared_ptr<::std::string> address) : address_(::std::move(address)) {
    }
    ::grpc::experimental::Interceptor* CreateServerInterceptor(::grpc::experimental::ServerRpcInfo* info) override {
        return new GrpcTraceServer(info, address_);
    }

   private:
    ::std::shared_ptr<::std::string> address_;
};

inline ::std::shared_ptr<::std::string> traceGrpcServer(::grpc::ServerBuilder& builder) {
    auto address = ::std::make_shared<::std::string>();
    ::std::vector<::std::unique_ptr<::grpc::experimental::ServerInterceptorFactoryInterface>> factories;
    factories.push_back(::std::make_unique<GrpcTraceServerFactory>(address));
    builder.experimental().SetInterceptorCreators(::std::move(factories));
    return address;
}

} // namespace rosa::detail
