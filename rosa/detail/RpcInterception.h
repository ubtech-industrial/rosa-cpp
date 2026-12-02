#pragma once

#include <stdint.h>
#include <unistd.h>

#include <array>
#include <atomic>
#include <chrono>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <memory>
#include <mutex>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace rosa::detail {

inline bool rpcTraceEnabled() {
    const char* value = ::std::getenv("ROSA_TRACE_RPC");
    return value && ::std::string(value) == "1";
}

inline ::std::string traceProcess(uint32_t processId = static_cast<uint32_t>(::getpid())) {
    ::std::array<char, 4096> path{};
    const auto executable = "/proc/" + ::std::to_string(processId) + "/exe";
    const auto length = ::readlink(executable.c_str(), path.data(), path.size() - 1);
    ::std::string name = length > 0 ? ::std::string(path.data(), length) : "unknown";
    return name.substr(name.find_last_of('/') + 1) + "[pid=" + ::std::to_string(processId) + "]";
}

inline ::std::string rpcRequestId() {
    static ::std::atomic<uint64_t> sequence{0};
    return ::std::to_string(::getpid()) + "-" +
           ::std::to_string(::std::chrono::steady_clock::now().time_since_epoch().count()) + "-" +
           ::std::to_string(++sequence);
}

struct RpcCallContext {
    ::std::string requestId, side, client, server, service, method, transport;
    ::std::string clientAddress{"n/a"}, serverAddress{"n/a"}, locator;
    bool streaming{false};
    uint32_t clientProcessId{}, serverProcessId{};
};

struct RpcCallResult {
    ::std::string transportStatus{"OK"};
    ::std::string resultStatus{"UNKNOWN"};
    ::std::string error;
};

// Observation only: adapters own dispatch, cancellation and transport resources.
class RpcInterceptor {
   public:
    virtual ~RpcInterceptor() = default;
    virtual void onStart(const RpcCallContext&) {
    }
    virtual void onFinish(const RpcCallContext&, const RpcCallResult&, double durationMs) = 0;
};

class RpcLoggingInterceptor final : public RpcInterceptor {
   public:
    void onStart(const RpcCallContext& context) override {
        if (context.streaming)
            write(context, {}, 0, "subscription_start");
    }
    void onFinish(const RpcCallContext& context, const RpcCallResult& result, double durationMs) override {
        // Apply configured sampling to successful calls without guessing business categories.
        if (!context.streaming && result.transportStatus == "OK" && result.resultStatus == "OK") {
            const char* configured = ::std::getenv("ROSA_TRACE_SAMPLE_EVERY");
            const auto every = configured ? ::std::strtoul(configured, nullptr, 10) : 1UL;
            const char* slow = ::std::getenv("ROSA_TRACE_SLOW_MS");
            const double threshold = slow ? ::std::strtod(slow, nullptr) : 100.0;
            uint64_t hash = 14695981039346656037ULL;
            for (unsigned char c : context.requestId) {
                hash ^= c;
                hash *= 1099511628211ULL;
            }
            if (durationMs < (threshold > 0 ? threshold : 100.0) && hash % (every > 0 ? every : 1UL) != 0)
                return;
        }
        write(context, result, durationMs, context.streaming ? "subscription_end" : "complete");
    }

   private:
    static ::std::string peer(const ::std::string& name, uint32_t processId) {
        return processId != 0 ? traceProcess(processId) : name.empty() ? "unknown" : name;
    }
    static void write(const RpcCallContext& c, const RpcCallResult& r, double duration, const char* event) {
        ::std::ostringstream line;
        line << "[RPC] request_id=" << c.requestId << " side=" << c.side
             << " client=" << peer(c.client, c.clientProcessId) << " server=" << peer(c.server, c.serverProcessId)
             << " service=" << c.service << " method=" << c.method << " transport=" << c.transport << " event=" << event
             << " duration=" << ::std::fixed << ::std::setprecision(3) << duration
             << "ms transport_status=" << r.transportStatus << " result_status=" << r.resultStatus
             << " client_address=" << c.clientAddress << " server_address=" << c.serverAddress;
        if (!c.locator.empty())
            line << " locator=" << c.locator;
        if (!r.error.empty())
            line << " error=" << r.error;
        static ::std::mutex mutex;
        ::std::lock_guard<::std::mutex> lock(mutex);
        ::std::clog << line.str() << ::std::endl;
    }
};

inline ::std::mutex rpcInterceptorsMutex;
inline ::std::vector<::std::shared_ptr<RpcInterceptor>> rpcInterceptors;
inline ::std::atomic<bool> hasRpcInterceptors{false};
inline bool rpcInterceptionEnabled() {
    return rpcTraceEnabled() || hasRpcInterceptors.load(::std::memory_order_acquire);
}

// Changes affect new calls; in-flight calls retain their interceptor snapshot.
inline void setRpcInterceptors(::std::vector<::std::shared_ptr<RpcInterceptor>> interceptors) {
    ::std::lock_guard<::std::mutex> lock(rpcInterceptorsMutex);
    rpcInterceptors = ::std::move(interceptors);
    hasRpcInterceptors.store(!rpcInterceptors.empty(), ::std::memory_order_release);
}

class RpcCall final {
   public:
    static ::std::shared_ptr<RpcCall> start(RpcCallContext context) {
        if (!rpcInterceptionEnabled())
            return {};
        ::std::vector<::std::shared_ptr<RpcInterceptor>> interceptors;
        {
            ::std::lock_guard<::std::mutex> lock(rpcInterceptorsMutex);
            interceptors = rpcInterceptors;
        }
        if (rpcTraceEnabled()) {
            static auto logger = ::std::make_shared<RpcLoggingInterceptor>();
            interceptors.push_back(logger);
        }
        if (interceptors.empty())
            return {};
        auto call = ::std::shared_ptr<RpcCall>(new RpcCall(::std::move(context), ::std::move(interceptors)));
        for (auto& interceptor : call->interceptors_)
            if (interceptor)
                try {
                    interceptor->onStart(call->context);
                } catch (...) {
                }
        return call;
    }
    ~RpcCall() {
        finish({"CANCELLED", "UNKNOWN", "call ended without a completion"});
    }
    RpcCall(const RpcCall&) = delete;
    RpcCall& operator=(const RpcCall&) = delete;
    void finish(RpcCallResult result) noexcept {
        if (finished_.exchange(true))
            return;
        const double duration =
            ::std::chrono::duration<double, ::std::milli>(::std::chrono::steady_clock::now() - start_).count();
        for (auto& interceptor : interceptors_)
            if (interceptor)
                try {
                    interceptor->onFinish(context, result, duration);
                } catch (...) {
                }
    }
    RpcCallContext context;

   private:
    RpcCall(RpcCallContext value, ::std::vector<::std::shared_ptr<RpcInterceptor>> interceptors)
        : context(::std::move(value)),
          interceptors_(::std::move(interceptors)),
          start_(::std::chrono::steady_clock::now()) {
    }
    ::std::vector<::std::shared_ptr<RpcInterceptor>> interceptors_;
    ::std::chrono::steady_clock::time_point start_;
    ::std::atomic<bool> finished_{false};
};

} // namespace rosa::detail
