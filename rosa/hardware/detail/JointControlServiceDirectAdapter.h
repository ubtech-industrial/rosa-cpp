#pragma once

#include <chrono>
#include <memory>
#include <tl/optional.hpp>
#include <vector>

#include "rosa/hardware/Joint.h"
#include "rosa/hardware/direct/Joint.h"

namespace rosa::hardware::detail {

class JointControlServiceDirectAdapter final : public ::rosa::hardware::JointControlService {
   public:
    explicit JointControlServiceDirectAdapter(::std::shared_ptr<::rosa::hardware::direct::JointControlService> direct);

    ::async::task<::tl::expected<::std::vector<::rosa::hardware::JointDescriptor>,
                                 ::rosa::ErrorInfo<::rosa::remote::TransportError>>>
    listJointDescriptors() const override;

    ::async::task<::tl::expected<::tl::optional<::rosa::hardware::JointDescriptor>,
                                 ::rosa::ErrorInfo<::rosa::remote::TransportError>>>
    queryJointDescriptor(::rosa::hardware::JointId jointId) const override;

    ::async::task<::tl::expected<::std::vector<::rosa::hardware::JointGroupDescriptor>,
                                 ::rosa::ErrorInfo<::rosa::remote::TransportError>>>
    listGroupDescriptors() const override;

    ::async::task<::tl::expected<::tl::optional<::rosa::hardware::JointGroupDescriptor>,
                                 ::rosa::ErrorInfo<::rosa::remote::TransportError>>>
    queryGroupDescriptor(::rosa::hardware::JointGroupId groupId) const override;

    ::async::task<::tl::expected<
        void, ::rosa::ErrorInfo<::rosa::ErrorSet<::rosa::hardware::JointControlError, ::rosa::remote::TransportError>>>>
    enable(::std::vector<::rosa::hardware::JointId> jointIds) override;

    ::async::task<::tl::expected<
        void, ::rosa::ErrorInfo<::rosa::ErrorSet<::rosa::hardware::JointControlError, ::rosa::remote::TransportError>>>>
    disable(::std::vector<::rosa::hardware::JointId> jointIds) override;

    ::async::task<::tl::expected<
        void, ::rosa::ErrorInfo<::rosa::ErrorSet<::rosa::hardware::JointControlError, ::rosa::remote::TransportError>>>>
    stopControlled(::std::vector<::rosa::hardware::JointId> jointIds) override;

    ::rosa::StateView<::rosa::hardware::JointStatesSnapshot,
                      ::rosa::ErrorSet<::rosa::hardware::JointControlError, ::rosa::remote::TransportError>>
    observeJointStates(::std::vector<::rosa::hardware::JointId> jointIds) const override;

    ::async::task<::tl::expected<
        void, ::rosa::ErrorInfo<::rosa::ErrorSet<::rosa::hardware::JointControlError, ::rosa::remote::TransportError>>>>
    setTargets(::std::vector<::rosa::hardware::JointTarget> targets,
               ::tl::optional<::std::chrono::nanoseconds> watchdogTimeout) override;

   private:
    ::std::shared_ptr<::rosa::hardware::direct::JointControlService> direct_;
};

} // namespace rosa::hardware::detail
