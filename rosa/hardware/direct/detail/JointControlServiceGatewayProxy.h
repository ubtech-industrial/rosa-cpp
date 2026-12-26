#pragma once

#include <rosa/context/detail/ContextRuntime.h>
#include <rosa/context/detail/ServiceGateway.h>
#include <rosa/hardware/direct/Joint.h>

#include <mutex>

namespace rosa::hardware::direct::detail {

class JointControlServiceGatewayProxy final : public JointControlService {
   public:
    JointControlServiceGatewayProxy(::std::shared_ptr<::rosa::context::detail::ContextRuntime> runtime,
                                    ::rosa::service::ServiceKey key, ::rosa::context::ServiceSelector selector)
        : runtime_(::std::move(runtime)), key_(::std::move(key)), selector_(::std::move(selector)) {
    }

    ::tl::expected<::std::vector<JointDescriptor>, FailureType> listJointDescriptors() const override {
        return invoke<::tl::expected<::std::vector<JointDescriptor>, FailureType>>(
            [](const auto& service) { return service.listJointDescriptors(); });
    }
    ::tl::expected<::tl::optional<JointDescriptor>, FailureType> queryJointDescriptor(
        ::std::string_view id) const override {
        return invoke<::tl::expected<::tl::optional<JointDescriptor>, FailureType>>(
            [&](const auto& service) { return service.queryJointDescriptor(id); });
    }
    ::tl::expected<::std::vector<JointGroupDescriptor>, FailureType> listGroupDescriptors() const override {
        return invoke<::tl::expected<::std::vector<JointGroupDescriptor>, FailureType>>(
            [](const auto& service) { return service.listGroupDescriptors(); });
    }
    ::tl::expected<::tl::optional<JointGroupDescriptor>, FailureType> queryGroupDescriptor(
        ::std::string_view id) const override {
        return invoke<::tl::expected<::tl::optional<JointGroupDescriptor>, FailureType>>(
            [&](const auto& service) { return service.queryGroupDescriptor(id); });
    }
    JointControlResult enable(gsl::span<const ::std::string_view> ids,
                              ::tl::optional<::std::chrono::nanoseconds> timeout) override {
        return invoke<JointControlResult>([&](auto& service) { return service.enable(ids, timeout); });
    }
    JointControlResult disable(gsl::span<const ::std::string_view> ids,
                               ::tl::optional<::std::chrono::nanoseconds> timeout) override {
        return invoke<JointControlResult>([&](auto& service) { return service.disable(ids, timeout); });
    }
    JointControlResult stopControlled(gsl::span<const ::std::string_view> ids,
                                      ::tl::optional<::std::chrono::nanoseconds> timeout) override {
        return invoke<JointControlResult>([&](auto& service) { return service.stopControlled(ids, timeout); });
    }
    ::tl::expected<::rosa::hardware::direct::Reader<JointStates>, OpFailureType> observeJointStates(
        gsl::span<const ::std::string_view> ids) const override {
        return invoke<::tl::expected<::rosa::hardware::direct::Reader<JointStates>, OpFailureType>>(
            [&](const auto& service) { return service.observeJointStates(ids); });
    }
    ::tl::expected<::rosa::hardware::direct::Loan<JointTargets>, FailureType> loanTargets(size_t count) override {
        return invoke<::tl::expected<::rosa::hardware::direct::Loan<JointTargets>, FailureType>>(
            [&](auto& service) { return service.loanTargets(count); });
    }
    JointControlResult setTargets(::rosa::hardware::direct::Loan<JointTargets>&& targets) override {
        auto consumed = ::std::move(targets);
        return invoke<JointControlResult>([&](auto& service) { return service.setTargets(::std::move(consumed)); });
    }

   private:
    ::tl::expected<::std::shared_ptr<JointControlService>, ::rosa::context::ServiceGatewayFailure> target() const;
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
    mutable ::std::shared_ptr<JointControlService> target_;
};

} // namespace rosa::hardware::direct::detail
