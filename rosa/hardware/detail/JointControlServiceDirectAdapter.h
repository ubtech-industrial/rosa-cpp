#pragma once

#include <memory>

#include "rosa/hardware/Joint.h"
#include "rosa/hardware/direct/Joint.h"

namespace rosa::hardware::detail {

// Presents one direct servant or iceoryx2 proxy through the public asynchronous contract.
class JointControlServiceDirectAdapter final : public ::rosa::hardware::JointControlService {
   public:
    explicit JointControlServiceDirectAdapter(::std::shared_ptr<::rosa::hardware::direct::JointControlService> direct);

    ::async::task<::tl::expected<::std::vector<::std::string>, ::rosa::Failure<::rosa::TransportError>>> getJointIds()
        override;
    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::hardware::EnableJointError, ::rosa::TransportError>>>
    enable(::std::vector<::std::string> jointIds) override;
    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>> disable(
        ::std::vector<::std::string> jointIds) override;
    ::rosa::StateView<::rosa::hardware::JointStatusGroup, ::rosa::Issue<::rosa::TransportError>> observeStatuses(
        ::std::vector<::std::string> jointIds) override;
    ::rosa::StateView<::rosa::hardware::JointStateGroup, ::rosa::Issue<::rosa::TransportError>> observeStates(
        ::std::vector<::std::string> jointIds) override;
    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::hardware::SetJointTargetError, ::rosa::TransportError>>>
    setTargets(::std::vector<::rosa::hardware::JointTarget> targets) override;

   private:
    ::std::shared_ptr<::rosa::hardware::direct::JointControlService> direct_;
};

} // namespace rosa::hardware::detail
