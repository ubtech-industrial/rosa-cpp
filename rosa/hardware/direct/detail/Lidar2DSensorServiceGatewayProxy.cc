#include "rosa/hardware/direct/detail/Lidar2DSensorServiceGatewayProxy.h"

#include <rosa/context/detail/ServiceGateway.h>
#include <rosa/hardware/direct/detail/Lidar2DSensorServiceIceoryx2Proxy.h>
#include <unistd.h>

#include <algorithm>
#include <string>
#include <tl/optional.hpp>
#include <utility>

namespace rosa::hardware::direct::detail {
namespace {

using FailureType = ::rosa::hardware::direct::Lidar2DFailure;

FailureType failure(::rosa::TransportError reason, int32_t code, ::std::string message) {
    return FailureType(reason, code, ::std::move(message));
}

::std::string localHostname() {
    char buffer[256] = {};
    if (::gethostname(buffer, sizeof(buffer)) != 0) {
        return {};
    }
    return buffer;
}

// Calls every target and succeeds only when all succeed. Used by the one
// explicitly broadcast method (startScanning); each provider gets one call.
template <typename Fn>
auto allTargets(const ::std::vector<::std::shared_ptr<::rosa::hardware::direct::Lidar2DSensorService>>& targets,
                Fn&& call) -> decltype(call(*targets.front())) {
    using Result = decltype(call(*targets.front()));
    ::tl::optional<typename Result::error_type> firstError;
    ::std::size_t successes = 0;
    for (const auto& target : targets) {
        auto result = call(*target);
        if (result) {
            ++successes;
        } else if (!firstError) {
            firstError.emplace(::std::move(result.error()));
        }
    }
    if (!firstError) {
        return Result{};
    }
    if (successes == 0) {
        return Result(::tl::make_unexpected(::std::move(*firstError)));
    }
    // Partial broadcast failure: keep the first target failure visible rather
    // than claiming success.
    return Result(::tl::make_unexpected(::std::move(*firstError)));
}

} // namespace

Lidar2DSensorServiceGatewayProxy::Lidar2DSensorServiceGatewayProxy(
    ::std::shared_ptr<::rosa::context::detail::ContextRuntime> runtime, ::rosa::service::ServiceKey key,
    ::rosa::context::ServiceSelector selector)
    : runtime_(::std::move(runtime)), key_(::std::move(key)), selector_(::std::move(selector)) {
}

Lidar2DSensorServiceGatewayProxy::~Lidar2DSensorServiceGatewayProxy() = default;

::tl::expected<::std::shared_ptr<Lidar2DSensorServiceGatewayProxy::TargetList>,
               ::rosa::hardware::direct::Lidar2DFailure>
Lidar2DSensorServiceGatewayProxy::targets() const {
    // Discovery is rebuilt on every call: a provider that appeared after the
    // previous call joins the next snapshot, and a provider that vanished is
    // no longer targeted.
    const auto hostname = localHostname();
    const auto proxyFactory = [hostname](const ::rosa::service::Endpoint& endpoint)
        -> ::tl::expected<::std::shared_ptr<::rosa::hardware::direct::Lidar2DSensorService>,
                          ::rosa::context::ServiceGatewayFailure> {
        if (endpoint.kind != ::rosa::service::EndpointKind::kIceoryx2 ||
            endpoint.scope != ::rosa::service::EndpointScope::kIntraHost) {
            return ::tl::make_unexpected(::rosa::context::ServiceGatewayFailure(
                ::rosa::context::ServiceGatewayError::kInvalidEndpoint, 0,
                "the shared-memory lidar channel only accepts iceoryx2 intra-host endpoints"));
        }
        if (!endpoint.iceoryx2 || endpoint.iceoryx2->serviceName != kDirectLidarServiceName) {
            return ::tl::make_unexpected(::rosa::context::ServiceGatewayFailure(
                ::rosa::context::ServiceGatewayError::kInvalidEndpoint, 0,
                "the shared-memory lidar endpoint has an unexpected service name"));
        }
        if (hostname.empty() || endpoint.iceoryx2->domain != hostname) {
            return ::tl::make_unexpected(::rosa::context::ServiceGatewayFailure(
                ::rosa::context::ServiceGatewayError::kUnavailable, 0,
                "the shared-memory lidar endpoint belongs to another host or IPC domain"));
        }
        return ::std::make_shared<::rosa::hardware::direct::detail::Lidar2DSensorServiceIceoryx2Proxy>();
    };

    auto resolved = runtime_->gateway()->resolveAllBlocking<::rosa::hardware::direct::Lidar2DSensorService>(
        key_, proxyFactory, selector_);
    if (!resolved) {
        return ::tl::make_unexpected(::rosa::context::makeEnvelopeFailure<FailureType>(resolved.error()));
    }
    auto list = ::std::make_shared<TargetList>();
    list->reserve(resolved->size());
    for (auto& handle : *resolved) {
        list->push_back(::std::move(handle.proxy));
    }
    return list;
}

::tl::expected<::std::shared_ptr<::rosa::hardware::direct::Lidar2DSensorService>,
               ::rosa::hardware::direct::Lidar2DFailure>
Lidar2DSensorServiceGatewayProxy::singleTarget(::std::string_view capability) const {
    auto resolved = targets();
    if (!resolved) {
        return ::tl::make_unexpected(::std::move(resolved.error()));
    }
    if ((*resolved)->size() != 1) {
        const bool many = (*resolved)->size() > 1;
        return ::tl::make_unexpected(
            failure(::rosa::TransportError::kFailedPrecondition, many ? 1001 : 1000,
                    ::std::string(capability) + " requires exactly one shared-memory provider"));
    }
    return (*resolved)->front();
}

::tl::expected<::std::vector<::rosa::hardware::direct::Lidar2DDeviceInfo>, ::rosa::hardware::direct::Lidar2DFailure>
Lidar2DSensorServiceGatewayProxy::listSensors() {
    auto target = singleTarget("listSensors");
    if (!target) {
        return ::tl::make_unexpected(::std::move(target.error()));
    }
    return (*target)->listSensors();
}

::tl::expected<::std::vector<::std::string>, ::rosa::hardware::direct::Lidar2DFailure>
Lidar2DSensorServiceGatewayProxy::listSensorIds() {
    auto target = singleTarget("listSensorIds");
    if (!target) {
        return ::tl::make_unexpected(::std::move(target.error()));
    }
    return (*target)->listSensorIds();
}

::tl::expected<::tl::optional<::rosa::hardware::direct::Lidar2DDeviceInfo>, ::rosa::hardware::direct::Lidar2DFailure>
Lidar2DSensorServiceGatewayProxy::getDeviceInfo(::std::string_view sensorId) {
    auto target = singleTarget("getDeviceInfo");
    if (!target) {
        return ::tl::make_unexpected(::std::move(target.error()));
    }
    return (*target)->getDeviceInfo(sensorId);
}

::rosa::hardware::direct::ScanControlResult Lidar2DSensorServiceGatewayProxy::startScanning(
    ::std::string_view sensorId) {
    auto resolved = targets();
    if (!resolved) {
        return ::tl::make_unexpected(
            ::rosa::Failure<::rosa::hardware::direct::ScanControlError, ::rosa::TransportError>(
                ::rosa::TransportError::kUnavailable, resolved.error().code(), resolved.error().message()));
    }
    const ::std::string id(sensorId);
    // Explicit BroadcastAllSuccess: every discovered provider gets one call
    // with its own copy of the complete argument.
    return allTargets(**resolved, [&id](auto& target) { return target.startScanning(id); });
}

::tl::expected<void, ::rosa::hardware::direct::Lidar2DFailure> Lidar2DSensorServiceGatewayProxy::stopScanning(
    ::std::string_view sensorId) {
    auto target = singleTarget("stopScanning");
    if (!target) {
        return ::tl::make_unexpected(::std::move(target.error()));
    }
    return (*target)->stopScanning(sensorId);
}

::rosa::hardware::direct::ScanFrequencyResult Lidar2DSensorServiceGatewayProxy::setScanFrequency(
    ::std::string_view sensorId, double frequencyHz) {
    auto target = singleTarget("setScanFrequency");
    if (!target) {
        return ::tl::make_unexpected(
            ::rosa::Failure<::rosa::hardware::direct::ScanFrequencyError, ::rosa::TransportError>(
                ::rosa::TransportError::kUnavailable, target.error().code(), target.error().message()));
    }
    return (*target)->setScanFrequency(sensorId, frequencyHz);
}

::tl::expected<::rosa::direct::Lease<::rosa::hardware::direct::LaserScan>, ::rosa::hardware::direct::Lidar2DFailure>
Lidar2DSensorServiceGatewayProxy::getLatestScan(::std::string_view sensorId) {
    auto target = singleTarget("getLatestScan");
    if (!target) {
        return ::tl::make_unexpected(::std::move(target.error()));
    }
    return (*target)->getLatestScan(sensorId);
}

::tl::expected<::rosa::direct::Reader<::rosa::hardware::direct::LaserScan>, ::rosa::hardware::direct::Lidar2DFailure>
Lidar2DSensorServiceGatewayProxy::subscribeScans(::std::string_view sensorId) {
    auto target = singleTarget("subscribeScans");
    if (!target) {
        return ::tl::make_unexpected(::std::move(target.error()));
    }
    return (*target)->subscribeScans(sensorId);
}

::tl::expected<::rosa::hardware::direct::Lidar2DStatusView, ::rosa::hardware::direct::Lidar2DFailure>
Lidar2DSensorServiceGatewayProxy::observeStatus(::std::string_view sensorId) {
    auto target = singleTarget("observeStatus");
    if (!target) {
        return ::tl::make_unexpected(::std::move(target.error()));
    }
    return (*target)->observeStatus(sensorId);
}

} // namespace rosa::hardware::direct::detail
