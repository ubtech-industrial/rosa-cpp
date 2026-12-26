#pragma once

#include <chrono>
#include <gsl/span>
#include <memory>
#include <string>
#include <string_view>
#include <tl/expected.hpp>
#include <tl/optional.hpp>
#include <vector>

#include "rosa/hardware/direct/DirectChannel.h"
#include "rosa/hardware/direct/Joint.h"

namespace rosa::hardware::direct {

namespace detail {
class JointServantPort;
class ServantAccess;
} // namespace detail

// The device half of JointControlService for one joint controller board/device,
// independent of the transport. Owns joint and group descriptors, validates
// targets and watchdog rules, and publishes combined JointStateGroup snapshots.
class JointControlServant : public JointControlService {
   public:
    struct GroupConfig {
        std::string groupId{};
        std::chrono::nanoseconds defaultWatchdogTimeout{};
        std::vector<std::string> jointIds{};
    };

    struct Description {
        std::vector<JointDescriptor> joints{};
        std::vector<GroupConfig> groups{};
    };

    ~JointControlServant() override;

    const Description& description() const noexcept;
    const std::vector<std::string>& jointIds() const noexcept;

    using JointControlService::disable;
    using JointControlService::enable;
    using JointControlService::observeJointStates;
    using JointControlService::setTargets;
    using JointControlService::stopControlled;

    ::tl::expected<std::vector<JointDescriptor>, FailureType> listJointDescriptors() const final;
    ::tl::expected<::tl::optional<JointDescriptor>, FailureType> queryJointDescriptor(
        std::string_view jointId) const final;
    ::tl::expected<std::vector<JointGroupDescriptor>, FailureType> listGroupDescriptors() const final;
    ::tl::expected<::tl::optional<JointGroupDescriptor>, FailureType> queryGroupDescriptor(
        std::string_view groupId) const final;

    JointControlResult enable(gsl::span<const std::string_view> jointIds,
                              ::tl::optional<std::chrono::nanoseconds> replyTimeout = ::tl::nullopt) final;
    JointControlResult disable(gsl::span<const std::string_view> jointIds,
                               ::tl::optional<std::chrono::nanoseconds> replyTimeout = ::tl::nullopt) final;
    JointControlResult stopControlled(gsl::span<const std::string_view> jointIds,
                                      ::tl::optional<std::chrono::nanoseconds> replyTimeout = ::tl::nullopt) final;
    ::tl::expected<::rosa::hardware::direct::Reader<JointStates>, OpFailureType> observeJointStates(
        gsl::span<const std::string_view> jointIds) const final;
    ::tl::expected<::rosa::hardware::direct::Loan<JointTargets>, FailureType> loanTargets(size_t count) final;
    JointControlResult setTargets(::rosa::hardware::direct::Loan<JointTargets>&& targets) final;

   protected:
    explicit JointControlServant(Description description);

    // Zero-copy combined state publication (history-1 retained).
    ::tl::expected<::rosa::hardware::direct::Loan<JointStateGroup>, FailureType> loanStates();
    ::tl::expected<void, FailureType> writeStates(::rosa::hardware::direct::Loan<JointStateGroup>&& states);

    // Resolves effective per-target watchdog duration per contract rules:
    // - explicit watchdogTimeout (> 0): returns it for all targets.
    // - nullopt: returns nullopt for pure Position (no velocity/effort FF),
    //   else shortest group defaultWatchdogTimeout containing target.jointId.
    ::tl::expected<::tl::optional<std::chrono::nanoseconds>, JointControlError> resolveWatchdogTimeout(
        const JointTarget& target, ::tl::optional<std::chrono::nanoseconds> watchdogTimeout) const noexcept;

    // Driver apply hooks, serialized under one mutex and called only after
    // joint IDs, modes, limits and watchdog rules have been validated.
    virtual ::tl::expected<void, JointControlError> applyEnable(gsl::span<const JointId> jointIds) = 0;
    virtual ::tl::expected<void, JointControlError> applyDisable(gsl::span<const JointId> jointIds) = 0;
    virtual ::tl::expected<void, JointControlError> applyStopControlled(gsl::span<const JointId> jointIds) = 0;
    virtual ::tl::expected<void, JointControlError> applyTargets(
        gsl::span<const JointTarget> targets, ::tl::optional<std::chrono::nanoseconds> watchdogTimeout) = 0;

   private:
    friend class detail::ServantAccess;
    struct State;
    std::unique_ptr<State> state_;
};

} // namespace rosa::hardware::direct
