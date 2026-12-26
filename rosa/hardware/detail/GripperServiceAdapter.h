#pragma once

#include <rosa/ErrorHandling.h>
#include <rosa/StateView.h>
#include <rosa/remote/TransportError.h>

#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include "rosa/hardware/Gripper.h"

namespace rosa::hardware::detail {

// Routes each GripperId to the device-side gripper instance that reports it.
class GripperServiceAdapter final : public ::rosa::hardware::GripperService {
   public:
    explicit GripperServiceAdapter(::std::vector<::std::shared_ptr<::rosa::hardware::Gripper>> grippers);
    ~GripperServiceAdapter() override;

    GripperServiceAdapter(const GripperServiceAdapter&) = delete;
    GripperServiceAdapter& operator=(const GripperServiceAdapter&) = delete;

    ::async::task<::tl::expected<::std::vector<::rosa::hardware::GripperDescriptor>,
                                 ::rosa::ErrorInfo<::rosa::remote::TransportError>>>
    listDescriptors() const override;

    ::async::task<::tl::expected<::tl::optional<::rosa::hardware::GripperDescriptor>,
                                 ::rosa::ErrorInfo<::rosa::remote::TransportError>>>
    queryDescriptor(::rosa::hardware::GripperId gripperId) const override;

    ::rosa::StateView<::rosa::hardware::GripperStatus,
                      ::rosa::ErrorSet<::rosa::hardware::EndEffectorError, ::rosa::remote::TransportError>>
    observeStatus(::rosa::hardware::GripperId gripperId) const override;

    ::async::task<::tl::expected<
        ::rosa::hardware::EndEffectorExecutionId,
        ::rosa::ErrorInfo<::rosa::ErrorSet<::rosa::hardware::EndEffectorError, ::rosa::remote::TransportError>>>>
    startGrasp(::rosa::hardware::GripperId gripperId,
               ::tl::optional<::rosa::hardware::GripperMotionOptions> options) override;

    ::async::task<::tl::expected<
        ::rosa::hardware::EndEffectorExecutionId,
        ::rosa::ErrorInfo<::rosa::ErrorSet<::rosa::hardware::EndEffectorError, ::rosa::remote::TransportError>>>>
    startRelease(::rosa::hardware::GripperId gripperId,
                 ::tl::optional<::rosa::hardware::GripperReleaseOptions> options) override;

    ::async::task<::tl::expected<
        ::rosa::hardware::EndEffectorExecutionId,
        ::rosa::ErrorInfo<::rosa::ErrorSet<::rosa::hardware::EndEffectorError, ::rosa::remote::TransportError>>>>
    startMoveToWidth(::rosa::hardware::GripperId gripperId, double targetWidthMeter,
                     ::tl::optional<::rosa::hardware::GripperMotionOptions> options) override;

    ::async::task<::tl::expected<
        void, ::rosa::ErrorInfo<::rosa::ErrorSet<::rosa::hardware::EndEffectorError, ::rosa::remote::TransportError>>>>
    stopControlled(::rosa::hardware::GripperId gripperId) override;

   private:
    ::std::shared_ptr<::rosa::hardware::Gripper> gripperFor(const ::rosa::hardware::GripperId& gripperId) const;

    ::std::vector<::std::shared_ptr<::rosa::hardware::Gripper>> grippers_;
    ::std::unordered_map<::rosa::hardware::GripperId, ::std::shared_ptr<::rosa::hardware::Gripper>> gripperById_;
};

} // namespace rosa::hardware::detail
