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
    ::tl::expected<::std::vector<::std::string>, FailureType> getJointIds() override {
        return invoke<::tl::expected<::std::vector<::std::string>, FailureType>>(
            [&](auto& service) { return service.getJointIds(); });
    }
    EnableResult enable(gsl::span<const ::std::string_view> ids,
                        ::tl::optional<::std::chrono::nanoseconds> timeout) override {
        return invoke<EnableResult>([&](auto& service) { return service.enable(ids, timeout); });
    }
    ::tl::expected<void, FailureType> disable(gsl::span<const ::std::string_view> ids,
                                              ::tl::optional<::std::chrono::nanoseconds> timeout) override {
        return invoke<::tl::expected<void, FailureType>>([&](auto& service) { return service.disable(ids, timeout); });
    }
    ::tl::expected<JointStatusView, FailureType> observeStatuses(gsl::span<const ::std::string_view> ids) override {
        return invoke<::tl::expected<JointStatusView, FailureType>>(
            [&](auto& service) { return service.observeStatuses(ids); });
    }
    ::tl::expected<::rosa::direct::Reader<JointStates>, FailureType> observeStates(
        gsl::span<const ::std::string_view> ids) override {
        return invoke<::tl::expected<::rosa::direct::Reader<JointStates>, FailureType>>(
            [&](auto& service) { return service.observeStates(ids); });
    }
    ::tl::expected<::rosa::direct::Loan<JointTargets>, FailureType> loanTargets(size_t count) override {
        return invoke<::tl::expected<::rosa::direct::Loan<JointTargets>, FailureType>>(
            [&](auto& service) { return service.loanTargets(count); });
    }
    SetTargetsResult setTargets(::rosa::direct::Loan<JointTargets>&& targets) override {
        auto consumed = ::std::move(targets);
        return invoke<SetTargetsResult>([&](auto& service) { return service.setTargets(::std::move(consumed)); });
    }

   private:
    ::tl::expected<::std::shared_ptr<JointControlService>, ::rosa::context::ServiceGatewayFailure> target();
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
    ::std::shared_ptr<JointControlService> target_;
};
} // namespace rosa::hardware::direct::detail
