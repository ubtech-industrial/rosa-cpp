#pragma once

#include <async++.h>

#include <memory>
#include <type_traits>
#include <utility>

namespace rosa::context::detail {

// Bridge a blocking direct request to an asynchronous domain method. The
// worker owns the proxy until the request completes; callers must capture
// request arguments by value and map direct errors to the domain envelope.
template <typename T, typename Call>
auto invokeBlocking(::std::shared_ptr<T> proxy, Call call) -> ::async::task<::std::invoke_result_t<Call, T&>> {
    return ::async::spawn([proxy = ::std::move(proxy), call = ::std::move(call)]() mutable { return call(*proxy); });
}

} // namespace rosa::context::detail
