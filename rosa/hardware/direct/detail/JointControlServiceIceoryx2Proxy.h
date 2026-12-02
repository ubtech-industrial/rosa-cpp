#pragma once

#include <chrono>
#include <memory>
#include <string>
#include <vector>

#include "rosa/hardware/direct/Joint.h"

namespace rosa::hardware::direct::detail {

struct JointControlProxyOptions {
    // How long setTargets, the joint-list query and (unless a call passes its
    // own timeout) enable/disable wait for the device's answer; also the
    // request's deadline, past which the device does not act on it.
    std::chrono::milliseconds replyTimeout{100};
};

// The client half of the iceoryx2 direct joint binding. It connects lazily and
// reconnects after the servant restarts; while the servant is absent calls fail
// with kUnavailable. One persistent client per method and one reply channel
// serve all calls, one call at a time. Construct it directly and hold it through any smart pointer.
class JointControlServiceIceoryx2Proxy final : public JointControlService {
   public:
    explicit JointControlServiceIceoryx2Proxy(std::string deviceId, JointControlProxyOptions options = {});
    ~JointControlServiceIceoryx2Proxy() override;

    using JointControlService::disable;
    using JointControlService::enable;
    using JointControlService::observeStates;
    using JointControlService::observeStatuses;
    using JointControlService::setTargets;
    ::tl::expected<std::vector<std::string>, FailureType> getJointIds() override;
    // timeout, when given, is added to replyTimeout for this call alone; see
    // JointControlService::enable.
    EnableResult enable(gsl::span<const std::string_view> jointIds = {},
                        ::tl::optional<std::chrono::nanoseconds> timeout = ::tl::nullopt) override;
    ::tl::expected<void, FailureType> disable(
        gsl::span<const std::string_view> jointIds = {},
        ::tl::optional<std::chrono::nanoseconds> timeout = ::tl::nullopt) override;
    ::tl::expected<::rosa::direct::Reader<JointStates>, FailureType> observeStates(
        gsl::span<const std::string_view> jointIds = {}) override;
    // Every view shares one listening per proxy, which stops with the last view.
    ::tl::expected<JointStatusView, FailureType> observeStatuses(
        gsl::span<const std::string_view> jointIds = {}) override;
    ::tl::expected<::rosa::direct::Loan<JointTargets>, FailureType> loanTargets(size_t count) override;
    SetTargetsResult setTargets(::rosa::direct::Loan<JointTargets>&& targets) override;

   private:
    struct Impl;
    std::shared_ptr<Impl> impl_;
};

} // namespace rosa::hardware::direct::detail
