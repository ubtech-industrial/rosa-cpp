#pragma once

#include <async++.h>
#include <rosa/context/detail/GatewayErrors.h>
#include <rosa/context/detail/InvocationOptions.h>
#include <rosa/context/detail/ServiceGateway.h>

#include <cstddef>
#include <memory>
#include <tl/expected.hpp>
#include <tl/optional.hpp>
#include <type_traits>
#include <utility>
#include <vector>

namespace rosa::context::detail {

// Call policies reduce the results of the fixed per-call provider snapshot.
// The method binding chooses one of these and never a global call option:
//
//   Single                 default; the gateway has already proved exactly one
//                          target before this runs.
//   BroadcastAllSuccess    explicit; an expected<void, E> method succeeds only
//                          when every provider succeeds.
//   BroadcastAllEqual<Cmp> explicit; a value method succeeds only when every
//                          provider succeeds and Cmp considers the values
//                          equal.
//
// Every policy is invoked with the same immutable invocation object for each
// target. A broadcast binding must therefore build a fresh, complete request
// per call rather than consuming a moved-from argument.

struct Single {
    static constexpr bool kFanoutAll = false;

    template <typename T, typename Invocation, typename MapFailure>
    auto operator()(::std::vector<ServiceHandle<T>> targets, Invocation invocation, const InvocationOptions&,
                    MapFailure /*mapFailure*/) const
        -> ::async::task<typename ::std::decay_t<decltype(invocation(*targets.front().proxy))>::result_type> {
        using Task = ::std::decay_t<decltype(invocation(*targets.front().proxy))>;
        using Result = typename Task::result_type;
        auto keepAlive = ::std::make_shared<::std::vector<ServiceHandle<T>>>(::std::move(targets));
        return invocation(*keepAlive->front().proxy).then([keepAlive](Result result) { return result; });
    }
};

struct BroadcastAllSuccess {
    static constexpr bool kFanoutAll = true;

    template <typename T, typename Invocation, typename MapFailure>
    auto operator()(::std::vector<ServiceHandle<T>> targets, Invocation invocation, const InvocationOptions&,
                    MapFailure mapFailure) const
        -> ::async::task<typename ::std::decay_t<decltype(invocation(*targets.front().proxy))>::result_type> {
        using Task = ::std::decay_t<decltype(invocation(*targets.front().proxy))>;
        using Result = typename Task::result_type;
        using Error = typename Result::error_type;
        static_assert(::std::is_void_v<typename Result::value_type>,
                      "a value-returning broadcast method must declare BroadcastAllEqual");

        auto keepAlive = ::std::make_shared<::std::vector<ServiceHandle<T>>>(::std::move(targets));
        ::std::vector<Task> calls;
        calls.reserve(keepAlive->size());
        for (auto& target : *keepAlive) {
            calls.push_back(invocation(*target.proxy));
        }
        return ::async::when_all(calls.begin(), calls.end())
            .then([keepAlive, mapFailure](::std::vector<Task> completed) -> Result {
                (void)keepAlive;
                ::std::size_t successes = 0;
                ::tl::optional<Error> firstError;
                for (auto& call : completed) {
                    auto result = call.get();
                    if (result) {
                        ++successes;
                    } else if (!firstError) {
                        firstError.emplace(::std::move(result.error()));
                    }
                }
                if (!firstError) {
                    return {};
                }
                if (successes == 0) {
                    // Every provider failed: keep the first original error.
                    return ::tl::make_unexpected(::std::move(*firstError));
                }
                // At least one provider succeeded and one failed. The write may
                // already have happened on the successful providers; report a
                // partial failure instead of hiding it.
                return ::tl::make_unexpected(mapFailure(ServiceGatewayFailure(
                    ServiceGatewayError::kPartialFailure, gatewayErrorCode(ServiceGatewayError::kPartialFailure),
                    "at least one broadcast target failed: " + firstError->message())));
            });
    }
};

template <typename Compare>
struct BroadcastAllEqual {
    static constexpr bool kFanoutAll = true;
    Compare compare{};

    template <typename T, typename Invocation, typename MapFailure>
    auto operator()(::std::vector<ServiceHandle<T>> targets, Invocation invocation, const InvocationOptions&,
                    MapFailure mapFailure) const
        -> ::async::task<typename ::std::decay_t<decltype(invocation(*targets.front().proxy))>::result_type> {
        using Task = ::std::decay_t<decltype(invocation(*targets.front().proxy))>;
        using Result = typename Task::result_type;
        using Value = typename Result::value_type;
        using Error = typename Result::error_type;
        static_assert(!::std::is_void_v<Value>, "BroadcastAllEqual needs a value-returning method");
        static_assert(::std::is_invocable_r_v<bool, Compare&, const Value&, const Value&>,
                      "the AllEqual comparator must compare two result values");

        auto keepAlive = ::std::make_shared<::std::vector<ServiceHandle<T>>>(::std::move(targets));
        ::std::vector<Task> calls;
        calls.reserve(keepAlive->size());
        for (auto& target : *keepAlive) {
            calls.push_back(invocation(*target.proxy));
        }
        return ::async::when_all(calls.begin(), calls.end())
            .then([keepAlive, mapFailure, compare = compare](::std::vector<Task> completed) -> Result {
                (void)keepAlive;
                ::std::size_t successes = 0;
                ::tl::optional<Value> firstValue;
                ::tl::optional<Error> firstError;
                bool valuesDiffer = false;
                for (auto& call : completed) {
                    auto result = call.get();
                    if (!result) {
                        if (!firstError) {
                            firstError.emplace(::std::move(result.error()));
                        }
                        continue;
                    }
                    ++successes;
                    if (!firstValue) {
                        firstValue.emplace(::std::move(*result));
                    } else if (!valuesDiffer && !compare(*firstValue, *result)) {
                        valuesDiffer = true;
                    }
                }
                if (firstError) {
                    if (successes == 0) {
                        return ::tl::make_unexpected(::std::move(*firstError));
                    }
                    return ::tl::make_unexpected(mapFailure(ServiceGatewayFailure(
                        ServiceGatewayError::kPartialFailure, gatewayErrorCode(ServiceGatewayError::kPartialFailure),
                        "at least one broadcast target failed: " + firstError->message())));
                }
                if (valuesDiffer) {
                    return ::tl::make_unexpected(
                        mapFailure(ServiceGatewayFailure(ServiceGatewayError::kAggregationConflict,
                                                         gatewayErrorCode(ServiceGatewayError::kAggregationConflict),
                                                         "broadcast targets returned different values")));
                }
                return Result(::std::move(*firstValue));
            });
    }
};

} // namespace rosa::context::detail
