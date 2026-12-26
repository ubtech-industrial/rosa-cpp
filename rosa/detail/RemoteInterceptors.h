#pragma once

#include <async++.h>
#include <rosa/detail/RpcInterception.h>
#include <rosa/remote/Endpoint.h>
#include <rosa/remote/Interceptor.h>
#include <rosa/remote/TransportError.h>

#include <atomic>
#include <chrono>
#include <memory>
#include <string>
#include <string_view>
#include <utility>

namespace rosa::detail {

inline ::rosa::remote::Endpoint makeRemoteEndpoint(const ::std::string& address) {
    if (address.rfind("unix://", 0) == 0) {
        return ::rosa::remote::Endpoint("ipc://" + address.substr(7));
    }
    return ::rosa::remote::Endpoint(address);
}

inline RpcCallResult mapRemoteOutcome(const ::rosa::remote::CallOutcome& outcome) {
    RpcCallResult result;
    switch (outcome.status) {
    case ::rosa::remote::CallStatus::kOk:
        result.transportStatus = "OK";
        result.resultStatus = "OK";
        break;
    case ::rosa::remote::CallStatus::kDomainFailure:
        result.transportStatus = "OK";
        result.resultStatus = "ERROR";
        if (outcome.errorReason && !outcome.errorReason->empty()) {
            result.error = *outcome.errorReason;
        } else if (outcome.errorMessage && !outcome.errorMessage->empty()) {
            result.error = *outcome.errorMessage;
        }
        break;
    case ::rosa::remote::CallStatus::kCanceled:
        result.transportStatus = "CANCELLED";
        result.resultStatus = "UNKNOWN";
        if (outcome.errorMessage) {
            result.error = *outcome.errorMessage;
        }
        break;
    case ::rosa::remote::CallStatus::kTransportFailure:
        if (outcome.transportFailure) {
            const auto reason = outcome.transportFailure->getIf<::rosa::remote::TransportError>();
            if (reason && *reason == ::rosa::remote::TransportError::kTimeout) {
                result.transportStatus = "TIMEOUT";
            } else if (reason && *reason == ::rosa::remote::TransportError::kCanceled) {
                result.transportStatus = "CANCELLED";
            } else {
                result.transportStatus = "ERROR";
            }
            result.error = outcome.transportFailure->message();
        } else {
            result.transportStatus = "ERROR";
            if (outcome.errorMessage) {
                result.error = *outcome.errorMessage;
            }
        }
        result.resultStatus = "UNKNOWN";
        break;
    }
    return result;
}

inline void emitRemoteRpcTrace(const ::rosa::remote::CallInfo& info, const ::rosa::remote::CallOutcome& outcome,
                               const char* side, const ::std::string& serverAddress) {
    if (!rpcInterceptionEnabled()) {
        return;
    }
    ::std::vector<::std::shared_ptr<RpcInterceptor>> interceptors;
    {
        ::std::lock_guard<::std::mutex> lock(rpcInterceptorsMutex);
        interceptors = rpcInterceptors;
    }
    if (rpcTraceEnabled()) {
        static auto logger = ::std::make_shared<RpcLoggingInterceptor>();
        interceptors.push_back(logger);
    }
    if (interceptors.empty()) {
        return;
    }

    RpcCallContext context;
    context.requestId = rpcRequestId();
    context.side = side;
    context.transport = "grpc";
    context.service = info.interfaceName;
    context.method = info.methodName;
    context.streaming = info.callKind != ::rosa::remote::CallKind::kUnary;
    if (::std::string_view(side) == "client") {
        context.client = traceProcess();
        context.server = "unknown";
        if (info.peerAddress && !info.peerAddress->empty()) {
            context.serverAddress = *info.peerAddress;
        }
    } else {
        context.client = "unknown";
        context.server = traceProcess();
        if (info.peerAddress && !info.peerAddress->empty()) {
            context.clientAddress = *info.peerAddress;
        }
        if (!serverAddress.empty()) {
            context.serverAddress = serverAddress;
        }
    }

    const auto result = mapRemoteOutcome(outcome);
    const double durationMs = ::std::chrono::duration<double, ::std::milli>(outcome.duration).count();
    for (auto& interceptor : interceptors) {
        if (!interceptor) {
            continue;
        }
        try {
            interceptor->onStart(context);
            interceptor->onFinish(context, result, durationMs);
        } catch (...) {
        }
    }
}

// Gates incoming RPCs until ServiceLifecycle::onActivate() succeeds and
// ServiceHostingManager calls openBusinessAdmission().
class AdmissionGateInterceptor final : public ::rosa::remote::ServerInterceptor {
   public:
    void open() noexcept {
        open_.store(true, ::std::memory_order_release);
    }

    [[nodiscard]] bool isOpen() const noexcept {
        return open_.load(::std::memory_order_acquire);
    }

    ::async::task<::rosa::remote::InboundDecision> onInbound(::rosa::remote::InboundCall&) override {
        if (!open_.load(::std::memory_order_acquire)) {
            return ::async::make_task(::rosa::remote::InboundDecision::reject(::rosa::remote::TransportFailure(
                ::rosa::remote::TransportError::kDisconnected, 0, "service has not opened business admission")));
        }
        return ::async::make_task(::rosa::remote::InboundDecision::allow());
    }

   private:
    ::std::atomic<bool> open_{false};
};

class RpcTraceClientInterceptor final : public ::rosa::remote::ClientInterceptor {
   public:
    ::async::task<::tl::expected<void, ::rosa::remote::TransportFailure>> onOutbound(
        ::rosa::remote::OutboundCall& call) override {
        if (rpcInterceptionEnabled()) {
            call.setHopMetadata("rosa-caller", traceProcess());
            call.setHopMetadata("rosa-request-id", rpcRequestId());
        }
        return ::async::make_task(::tl::expected<void, ::rosa::remote::TransportFailure>{});
    }

    void onOutcome(const ::rosa::remote::CallInfo& info, const ::rosa::remote::CallOutcome& outcome) noexcept override {
        try {
            emitRemoteRpcTrace(info, outcome, "client", {});
        } catch (...) {
        }
    }
};

class RpcTraceServerInterceptor final : public ::rosa::remote::ServerInterceptor {
   public:
    explicit RpcTraceServerInterceptor(::std::shared_ptr<::std::string> serverAddress = {})
        : serverAddress_(serverAddress ? ::std::move(serverAddress) : ::std::make_shared<::std::string>()) {
    }

    const ::std::shared_ptr<::std::string>& serverAddress() const noexcept {
        return serverAddress_;
    }

    ::async::task<::rosa::remote::InboundDecision> onInbound(::rosa::remote::InboundCall&) override {
        return ::async::make_task(::rosa::remote::InboundDecision::allow());
    }

    void onComplete(const ::rosa::remote::CallInfo& info,
                    const ::rosa::remote::CallOutcome& outcome) noexcept override {
        try {
            emitRemoteRpcTrace(info, outcome, "server", serverAddress_ ? *serverAddress_ : ::std::string{});
        } catch (...) {
        }
    }

   private:
    ::std::shared_ptr<::std::string> serverAddress_;
};

} // namespace rosa::detail
