#pragma once

#include <rosa/context/detail/ContextRuntime.h>
#include <rosa/context/detail/ServiceGateway.h>
#include <rosa/hardware/direct/detail/ImuServiceIceoryx2Proxy.h>

#include <mutex>

namespace rosa::hardware::direct::detail {

class ImuServiceGatewayProxy final : public ImuService {
   public:
    ImuServiceGatewayProxy(::std::shared_ptr<::rosa::context::detail::ContextRuntime> runtime,
                           ::rosa::service::ServiceKey key, ::rosa::context::ServiceSelector selector)
        : runtime_(::std::move(runtime)), key_(::std::move(key)), selector_(::std::move(selector)) {
    }

    ::tl::expected<::std::vector<ImuDescriptor>, FailureType> listDescriptors() const override {
        return invoke<::tl::expected<::std::vector<ImuDescriptor>, FailureType>>(
            [&](const auto& service) { return service.listDescriptors(); });
    }
    ::tl::expected<::tl::optional<ImuDescriptor>, FailureType> queryDescriptor(::std::string_view id) const override {
        return invoke<::tl::expected<::tl::optional<ImuDescriptor>, FailureType>>(
            [&](const auto& service) { return service.queryDescriptor(id); });
    }
    ::tl::expected<::rosa::hardware::direct::Reader<ImuMeasurement>, OpFailureType> observeMeasurements(
        ::std::string_view id) const override {
        return invoke<::tl::expected<::rosa::hardware::direct::Reader<ImuMeasurement>, OpFailureType>>(
            [&](const auto& service) { return service.observeMeasurements(id); });
    }
    ::tl::expected<ImuStatusView, OpFailureType> observeStatus(::std::string_view id) const override {
        return invoke<::tl::expected<ImuStatusView, OpFailureType>>(
            [&](const auto& service) { return service.observeStatus(id); });
    }

   private:
    ::tl::expected<::std::shared_ptr<ImuService>, ::rosa::context::ServiceGatewayFailure> target() const;
    template <typename Result, typename Fn>
    Result invoke(Fn&& fn) const {
        auto service = target();
        if (!service)
            return ::tl::make_unexpected(
                ::rosa::context::makeEnvelopeFailure<typename Result::error_type>(service.error()));
        return fn(**service);
    }
    ::std::shared_ptr<::rosa::context::detail::ContextRuntime> runtime_;
    ::rosa::service::ServiceKey key_;
    ::rosa::context::ServiceSelector selector_;
    mutable ::std::mutex mutex_;
    mutable ::std::shared_ptr<ImuService> target_;
};

} // namespace rosa::hardware::direct::detail
