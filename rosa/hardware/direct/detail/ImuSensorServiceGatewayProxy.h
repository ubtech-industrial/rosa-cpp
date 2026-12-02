#pragma once
#include <rosa/context/detail/ContextRuntime.h>
#include <rosa/context/detail/ServiceGateway.h>
#include <rosa/hardware/direct/detail/ImuSensorServiceIceoryx2Proxy.h>

#include <mutex>

namespace rosa::hardware::direct::detail {
class ImuSensorServiceGatewayProxy final : public ImuSensorService {
   public:
    ImuSensorServiceGatewayProxy(::std::shared_ptr<::rosa::context::detail::ContextRuntime> runtime,
                                 ::rosa::service::ServiceKey key, ::rosa::context::ServiceSelector selector)
        : runtime_(::std::move(runtime)), key_(::std::move(key)), selector_(::std::move(selector)) {
    }
    ::tl::expected<::std::vector<ImuDeviceInfo>, ImuFailure> listSensors() override {
        return invoke<::tl::expected<::std::vector<ImuDeviceInfo>, ImuFailure>>(
            [&](auto& service) { return service.listSensors(); });
    }
    ::tl::expected<::std::vector<::std::string>, ImuFailure> listSensorIds() override {
        return invoke<::tl::expected<::std::vector<::std::string>, ImuFailure>>(
            [&](auto& service) { return service.listSensorIds(); });
    }
    ::tl::expected<::tl::optional<ImuDeviceInfo>, ImuFailure> getDeviceInfo(::std::string_view id) override {
        return invoke<::tl::expected<::tl::optional<ImuDeviceInfo>, ImuFailure>>(
            [&](auto& service) { return service.getDeviceInfo(id); });
    }
    ::tl::expected<::rosa::direct::Reader<ImuMeasurement>, ImuFailure> subscribeMeasurements(
        ::std::string_view id) override {
        return invoke<::tl::expected<::rosa::direct::Reader<ImuMeasurement>, ImuFailure>>(
            [&](auto& service) { return service.subscribeMeasurements(id); });
    }
    ::tl::expected<::rosa::direct::Lease<ImuMeasurement>, ImuFailure> getLatestMeasurement(
        ::std::string_view id) override {
        return invoke<::tl::expected<::rosa::direct::Lease<ImuMeasurement>, ImuFailure>>(
            [&](auto& service) { return service.getLatestMeasurement(id); });
    }
    ::tl::expected<ImuSensorStatusView, ImuFailure> observeStatus(::std::string_view id) override {
        return invoke<::tl::expected<ImuSensorStatusView, ImuFailure>>(
            [&](auto& service) { return service.observeStatus(id); });
    }
    CalibrateResult calibrateZeroBias(::std::string_view id, ::std::chrono::nanoseconds duration) override {
        return invoke<CalibrateResult>([&](auto& service) { return service.calibrateZeroBias(id, duration); });
    }

   private:
    ::tl::expected<::std::shared_ptr<ImuSensorService>, ::rosa::context::ServiceGatewayFailure> target();
    template <typename Result, typename Fn>
    Result invoke(Fn&& fn) {
        auto service = target();
        if (!service)
            return ::tl::make_unexpected(
                ::rosa::context::makeEnvelopeFailure<typename Result::error_type>(service.error()));
        return fn(**service);
    }
    ::std::shared_ptr<::rosa::context::detail::ContextRuntime> runtime_;
    ::rosa::service::ServiceKey key_;
    ::rosa::context::ServiceSelector selector_;
    ::std::mutex mutex_;
    ::std::shared_ptr<ImuSensorService> target_;
};
} // namespace rosa::hardware::direct::detail
