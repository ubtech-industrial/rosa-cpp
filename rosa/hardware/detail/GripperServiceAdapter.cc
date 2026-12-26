#include "rosa/hardware/detail/GripperServiceAdapter.h"

#include <algorithm>
#include <utility>

#include "rosa/hardware/detail/StatePublisher.h"

namespace rosa::hardware::detail {
namespace {

using TransportError = ::rosa::remote::TransportError;
using TransportFailure = ::rosa::ErrorInfo<TransportError>;
using EndEffectorOpError = ::rosa::ErrorSet<::rosa::hardware::EndEffectorError, TransportError>;
using EndEffectorFailure = ::rosa::ErrorInfo<EndEffectorOpError>;
using StatusPublisher = StatePublisher<::rosa::hardware::GripperStatus, EndEffectorOpError>;

TransportFailure mapDescriptorFailure(const EndEffectorFailure& failure) {
    if (const auto transport = failure.getIf<TransportError>()) {
        return TransportFailure(*transport, failure.code(), failure.message(), failure.retryAfter(), failure.details());
    }
    return TransportFailure(TransportError::kPeerFault, failure.code(), failure.message(), failure.retryAfter(),
                            failure.details());
}

EndEffectorFailure unknownGripperFailure() {
    return EndEffectorFailure(::rosa::hardware::EndEffectorError::kEndEffectorNotFound);
}

} // namespace

GripperServiceAdapter::GripperServiceAdapter(::std::vector<::std::shared_ptr<::rosa::hardware::Gripper>> grippers)
    : grippers_(::std::move(grippers)) {
    for (const auto& gripper : grippers_) {
        if (!gripper)
            continue;
        const auto id = gripper->gripperId();
        if (!id.empty())
            gripperById_.emplace(id, gripper);
    }
}

GripperServiceAdapter::~GripperServiceAdapter() = default;

::std::shared_ptr<::rosa::hardware::Gripper> GripperServiceAdapter::gripperFor(
    const ::rosa::hardware::GripperId& gripperId) const {
    const auto it = gripperById_.find(gripperId);
    return it == gripperById_.end() ? nullptr : it->second;
}

::async::task<::tl::expected<::std::vector<::rosa::hardware::GripperDescriptor>, TransportFailure>>
GripperServiceAdapter::listDescriptors() const {
    using Result = ::tl::expected<::std::vector<::rosa::hardware::GripperDescriptor>, TransportFailure>;
    ::std::vector<::rosa::hardware::GripperDescriptor> descriptors;
    descriptors.reserve(grippers_.size());
    for (const auto& gripper : grippers_) {
        if (!gripper)
            continue;
        auto descriptor = gripper->queryDescriptor().get();
        if (!descriptor) {
            return ::async::make_task(Result(::tl::make_unexpected(mapDescriptorFailure(descriptor.error()))));
        }
        descriptors.push_back(::std::move(*descriptor));
    }
    ::std::sort(descriptors.begin(), descriptors.end(),
                [](const auto& left, const auto& right) { return left.gripperId < right.gripperId; });
    return ::async::make_task(Result(::std::move(descriptors)));
}

::async::task<::tl::expected<::tl::optional<::rosa::hardware::GripperDescriptor>, TransportFailure>>
GripperServiceAdapter::queryDescriptor(::rosa::hardware::GripperId gripperId) const {
    using Result = ::tl::expected<::tl::optional<::rosa::hardware::GripperDescriptor>, TransportFailure>;
    const auto gripper = gripperFor(gripperId);
    if (!gripper)
        return ::async::make_task(Result{});
    auto descriptor = gripper->queryDescriptor().get();
    if (!descriptor)
        return ::async::make_task(Result(::tl::make_unexpected(mapDescriptorFailure(descriptor.error()))));
    return ::async::make_task(Result(::tl::optional<::rosa::hardware::GripperDescriptor>(::std::move(*descriptor))));
}

::rosa::StateView<::rosa::hardware::GripperStatus, EndEffectorOpError> GripperServiceAdapter::observeStatus(
    ::rosa::hardware::GripperId gripperId) const {
    if (const auto gripper = gripperFor(gripperId))
        return gripper->status();
    auto rejected = ::std::make_shared<StatusPublisher>();
    rejected->invalidate(unknownGripperFailure());
    return rejected->view(rejected);
}

::async::task<::tl::expected<::rosa::hardware::EndEffectorExecutionId, EndEffectorFailure>>
GripperServiceAdapter::startGrasp(::rosa::hardware::GripperId gripperId,
                                  ::tl::optional<::rosa::hardware::GripperMotionOptions> options) {
    const auto gripper = gripperFor(gripperId);
    if (!gripper)
        return ::async::make_task(::tl::expected<::rosa::hardware::EndEffectorExecutionId, EndEffectorFailure>(
            ::tl::make_unexpected(unknownGripperFailure())));
    return gripper->startGrasp(::std::move(options));
}

::async::task<::tl::expected<::rosa::hardware::EndEffectorExecutionId, EndEffectorFailure>>
GripperServiceAdapter::startRelease(::rosa::hardware::GripperId gripperId,
                                    ::tl::optional<::rosa::hardware::GripperReleaseOptions> options) {
    const auto gripper = gripperFor(gripperId);
    if (!gripper)
        return ::async::make_task(::tl::expected<::rosa::hardware::EndEffectorExecutionId, EndEffectorFailure>(
            ::tl::make_unexpected(unknownGripperFailure())));
    return gripper->startRelease(::std::move(options));
}

::async::task<::tl::expected<::rosa::hardware::EndEffectorExecutionId, EndEffectorFailure>>
GripperServiceAdapter::startMoveToWidth(::rosa::hardware::GripperId gripperId, double targetWidthMeter,
                                        ::tl::optional<::rosa::hardware::GripperMotionOptions> options) {
    const auto gripper = gripperFor(gripperId);
    if (!gripper)
        return ::async::make_task(::tl::expected<::rosa::hardware::EndEffectorExecutionId, EndEffectorFailure>(
            ::tl::make_unexpected(unknownGripperFailure())));
    return gripper->startMoveToWidth(targetWidthMeter, ::std::move(options));
}

::async::task<::tl::expected<void, EndEffectorFailure>> GripperServiceAdapter::stopControlled(
    ::rosa::hardware::GripperId gripperId) {
    const auto gripper = gripperFor(gripperId);
    if (!gripper)
        return ::async::make_task(
            ::tl::expected<void, EndEffectorFailure>(::tl::make_unexpected(unknownGripperFailure())));
    return gripper->stopControlled();
}

} // namespace rosa::hardware::detail
