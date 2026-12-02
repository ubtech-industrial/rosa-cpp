#pragma once

#include <memory>
#include <string>
#include <string_view>
#include <tl/expected.hpp>
#include <vector>

#include "rosa/hardware/direct/Joint.h"

namespace rosa::hardware::direct {

namespace detail {
class JointServantPort;
class ServantAccess;
} // namespace detail

// The device half of JointControlService, independent of the transport. A
// driver derives from it, writes every state into transport memory through
// loanStates/writeStates, publishes statuses through writeStatuses and acts on
// targets, enable and disable in the apply hooks. Users in the driver's
// process call it as a JointControlService; a host (for example
// detail::JointControlServiceIceoryx2Host) serves the same memory to other
// processes. States and local targets are never copied; a host takes a private
// snapshot of each remote request, and the low-rate statuses and enable/disable
// ids are copied.
//
// getJointIds, setTargets, loanTargets, enable, disable, observeStatuses and
// writeStatuses work without a host. observeStates, loanStates and writeStates
// fail with kUnavailable until a host is started on it.
class JointControlServant : public JointControlService {
   public:
    ~JointControlServant() override;

    using JointControlService::disable;
    using JointControlService::enable;
    using JointControlService::observeStates;
    using JointControlService::observeStatuses;
    using JointControlService::setTargets;
    // The ids given at construction, in device order.
    ::tl::expected<std::vector<std::string>, FailureType> getJointIds() final;
    // A local call always blocks until the hook returns; timeout is ignored
    // (there is no round trip to budget it against).
    EnableResult enable(gsl::span<const std::string_view> jointIds = {},
                        ::tl::optional<std::chrono::nanoseconds> timeout = ::tl::nullopt) final;
    ::tl::expected<void, FailureType> disable(gsl::span<const std::string_view> jointIds = {},
                                              ::tl::optional<std::chrono::nanoseconds> timeout = ::tl::nullopt) final;
    // Works without a host: the view follows writeStatuses directly.
    ::tl::expected<JointStatusView, FailureType> observeStatuses(gsl::span<const std::string_view> jointIds = {}) final;
    ::tl::expected<::rosa::direct::Reader<JointStates>, FailureType> observeStates(
        gsl::span<const std::string_view> jointIds = {}) final;
    // Borrows one of a few preallocated slots; kResourceExhausted when all are lent.
    ::tl::expected<::rosa::direct::Loan<JointTargets>, FailureType> loanTargets(size_t count) final;
    // Validates the loan's targets and hands that same memory to applyTargets.
    // kInvalidArgument for a loan from anywhere else.
    SetTargetsResult setTargets(::rosa::direct::Loan<JointTargets>&& targets) final;

   protected:
    explicit JointControlServant(std::vector<std::string> jointIds);

    // A group whose joint ids are already set in device order, in transport
    // memory; fill it in place and write it.
    ::tl::expected<::rosa::direct::Loan<JointStateGroup>, FailureType> loanStates();
    // Stamps the sequence, and the timestamp when unset. kInvalidArgument when
    // the joint ids or order were changed or a value is not finite.
    ::tl::expected<void, FailureType> writeStates(::rosa::direct::Loan<JointStateGroup>&& states);

    // Statuses are low-rate and copied: pass every joint in device order.
    // Stamps sequence and timestamp, updates local views and, with a host,
    // remote readers; concurrent writes are published in order, so the latest
    // group is the last one written, and views show it when this returns.
    // kInvalidArgument when the ids or order differ or a status is invalid.
    // Publishing runs outside the servant's locks, so it may be called from a
    // status view's observe callback; from an apply hook, the views follow
    // once the hook's call returns.
    ::tl::expected<void, FailureType> writeStatuses(gsl::span<const JointStatus> statuses);

    // The apply hooks act on validated input: in the caller's thread for a
    // local call, in the host's request thread for a remote one, never two at
    // once. Keep them short and do not call this servant's setTargets, enable
    // or disable from them.
    virtual ::tl::expected<void, SetJointTargetError> applyTargets(gsl::span<const JointTarget> targets) = 0;
    // Known, unique ids in request order; an empty request arrives as every joint.
    virtual ::tl::expected<void, EnableJointError> applyEnable(gsl::span<const JointId> jointIds) = 0;
    virtual void applyDisable(gsl::span<const JointId> jointIds) = 0;

   private:
    friend class detail::ServantAccess;
    struct State;
    std::shared_ptr<State> state_;
};

} // namespace rosa::hardware::direct
