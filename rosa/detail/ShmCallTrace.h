#pragma once

#include "rosa/detail/RpcInterception.h"

namespace rosa::detail {

// Transport adapter inputs are plain metadata; Context never includes a hardware wire type.
inline RpcCallContext shmTraceContext(::std::string requestId, uint32_t callerProcessId, ::std::string service,
                                      ::std::string method, ::std::string locator, const char* side) {
    RpcCallContext context;
    context.requestId = requestId.empty() ? rpcRequestId() : ::std::move(requestId);
    context.side = side;
    context.transport = "shm";
    context.clientProcessId = callerProcessId;
    context.serverProcessId = context.side == "server" ? static_cast<uint32_t>(::getpid()) : 0;
    context.service = ::std::move(service);
    context.method = ::std::move(method);
    context.locator = ::std::move(locator);
    return context;
}

} // namespace rosa::detail
