#include <rosa/hardware/direct/detail/JointEntity.h>

#include <stdexcept>
#include <utility>

namespace rosa::hardware::direct {
namespace {
::std::shared_ptr<JointControlService> checkedService(::std::shared_ptr<JointControlService> service,
                                                      const ::std::string& id) {
    if (!service || id.empty())
        throw ::std::invalid_argument("Joint needs a service and an id");
    return service;
}
} // namespace

Joint::Joint(::std::shared_ptr<JointControlService> service, ::std::string id)
    : service_(checkedService(::std::move(service), id)),
      jointId_(::std::move(id)),
      group_(service_, jointId_, {jointId_}) {
}

Joint::~Joint() = default;

const ::std::string& Joint::jointId() const noexcept {
    return jointId_;
}

::tl::expected<JointDescriptor, Joint::OpFailureType> Joint::queryDescriptor() const {
    auto desc = service_->queryJointDescriptor(jointId_);
    if (!desc) {
        auto reason = desc.error().getIf<::rosa::remote::TransportError>();
        return ::tl::make_unexpected(OpFailureType(reason ? *reason : ::rosa::remote::TransportError::kUnknown,
                                                   desc.error().code(), desc.error().message()));
    }
    if (!*desc)
        return ::tl::make_unexpected(OpFailureType(JointControlError::kJointNotFound));
    return ::std::move(**desc);
}

JointControlResult Joint::enable(::tl::optional<::std::chrono::nanoseconds> replyTimeout) {
    return group_.enable(replyTimeout);
}

JointControlResult Joint::disable(::tl::optional<::std::chrono::nanoseconds> replyTimeout) {
    return group_.disable(replyTimeout);
}

JointControlResult Joint::stopControlled(::tl::optional<::std::chrono::nanoseconds> replyTimeout) {
    return group_.stopControlled(replyTimeout);
}

::tl::expected<::rosa::hardware::direct::Reader<JointStates>, Joint::OpFailureType> Joint::states() const {
    return group_.states();
}

JointControlResult Joint::setTarget(const JointTarget& target,
                                    ::tl::optional<::std::chrono::nanoseconds> watchdogTimeout) {
    return group_.setTargets({target}, watchdogTimeout);
}

} // namespace rosa::hardware::direct
