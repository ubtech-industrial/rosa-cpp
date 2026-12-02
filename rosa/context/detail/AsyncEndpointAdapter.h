#pragma once

#include <async++.h>
#include <rosa/context/detail/ServiceGateway.h>

#include <functional>
#include <memory>
#include <type_traits>
#include <utility>

namespace rosa::context::detail {

// The generated gateway facade can supply one factory for each transport it
// implements. Both factories return the same asynchronous domain interface;
// ServiceGateway then selects exactly one endpoint per discovered provider.
template <typename T>
class AsyncEndpointAdapterFactory final {
   public:
    using Result = ::tl::expected<::std::shared_ptr<T>, ServiceGatewayFailure>;
    using Factory = ::std::function<Result(const ::rosa::service::Endpoint&)>;

    AsyncEndpointAdapterFactory(Factory grpc, Factory iceoryx2)
        : grpc_(::std::move(grpc)), iceoryx2_(::std::move(iceoryx2)) {
    }

    Result operator()(const ::rosa::service::Endpoint& endpoint) const {
        const Factory* factory = nullptr;
        switch (endpoint.kind) {
        case ::rosa::service::EndpointKind::kGrpc:
            if (!endpoint.grpc || endpoint.grpc->host.empty() || endpoint.grpc->port == 0 ||
                endpoint.grpc->serviceFqn.empty()) {
                return invalid("invalid gRPC locator");
            }
            factory = &grpc_;
            break;
        case ::rosa::service::EndpointKind::kIceoryx2:
            if (!endpoint.iceoryx2 || endpoint.iceoryx2->domain.empty() || endpoint.iceoryx2->serviceName.empty()) {
                return invalid("invalid iceoryx2 locator");
            }
            factory = &iceoryx2_;
            break;
        default:
            return invalid("unknown endpoint kind");
        }
        if (!*factory) {
            return ::tl::make_unexpected(
                ServiceGatewayFailure(ServiceGatewayError::kUnavailable, 0, "client does not support this transport"));
        }
        auto proxy = (*factory)(endpoint);
        if (proxy && !*proxy) {
            return invalid("endpoint adapter returned a null proxy");
        }
        return proxy;
    }

   private:
    static Result invalid(const char* message) {
        return ::tl::make_unexpected(ServiceGatewayFailure(ServiceGatewayError::kInternal, 0, message));
    }

    Factory grpc_;
    Factory iceoryx2_;
};

// Bridge a blocking iceoryx2 request to an asynchronous domain method. The
// worker owns the proxy until the request completes; callers must capture
// request arguments by value and map direct errors to the domain envelope.
template <typename T, typename Call>
auto invokeBlocking(::std::shared_ptr<T> proxy, Call call) -> ::async::task<::std::invoke_result_t<Call, T&>> {
    return ::async::spawn([proxy = ::std::move(proxy), call = ::std::move(call)]() mutable { return call(*proxy); });
}

} // namespace rosa::context::detail
