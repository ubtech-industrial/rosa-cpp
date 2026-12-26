#pragma once

#include <chrono>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "rosa/hardware/direct/Joint.h"

namespace rosa::hardware::direct::detail {

struct JointControlProxyOptions {
    std::chrono::milliseconds replyTimeout{1000};
};

class JointControlServiceIceoryx2Proxy final : public JointControlService {
   public:
    explicit JointControlServiceIceoryx2Proxy(std::string deviceId, JointControlProxyOptions options = {});
    ~JointControlServiceIceoryx2Proxy() override;

    using JointControlService::disable;
    using JointControlService::enable;
    using JointControlService::observeJointStates;
    using JointControlService::setTargets;
    using JointControlService::stopControlled;

    ::tl::expected<std::vector<JointDescriptor>, FailureType> listJointDescriptors() const override;
    ::tl::expected<::tl::optional<JointDescriptor>, FailureType> queryJointDescriptor(
        std::string_view jointId) const override;
    ::tl::expected<std::vector<JointGroupDescriptor>, FailureType> listGroupDescriptors() const override;
    ::tl::expected<::tl::optional<JointGroupDescriptor>, FailureType> queryGroupDescriptor(
        std::string_view groupId) const override;

    JointControlResult enable(gsl::span<const std::string_view> jointIds,
                              ::tl::optional<std::chrono::nanoseconds> replyTimeout = ::tl::nullopt) override;
    JointControlResult disable(gsl::span<const std::string_view> jointIds,
                               ::tl::optional<std::chrono::nanoseconds> replyTimeout = ::tl::nullopt) override;
    JointControlResult stopControlled(gsl::span<const std::string_view> jointIds,
                                      ::tl::optional<std::chrono::nanoseconds> replyTimeout = ::tl::nullopt) override;
    ::tl::expected<::rosa::hardware::direct::Reader<JointStates>, OpFailureType> observeJointStates(
        gsl::span<const std::string_view> jointIds) const override;
    ::tl::expected<::rosa::hardware::direct::Loan<JointTargets>, FailureType> loanTargets(size_t count) override;
    JointControlResult setTargets(::rosa::hardware::direct::Loan<JointTargets>&& targets) override;

   private:
    struct Impl;
    std::shared_ptr<Impl> impl_;
};

} // namespace rosa::hardware::direct::detail
