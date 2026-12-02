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
    : id_(::std::move(id)), group_(checkedService(::std::move(service), id_), id_, {id_}) {
}

const ::std::string& Joint::jointId() const noexcept {
    return id_;
}
EnableResult Joint::enable(::tl::optional<::std::chrono::nanoseconds> timeout) {
    return group_.enable(timeout);
}
::tl::expected<void, Failure<TransportError>> Joint::disable(::tl::optional<::std::chrono::nanoseconds> timeout) {
    return group_.disable(timeout);
}
::tl::expected<JointStatusesView, Failure<TransportError>> Joint::observeStatuses() {
    return group_.observeStatuses();
}
::tl::expected<::rosa::direct::Reader<JointStates>, Failure<TransportError>> Joint::observeStates() {
    return group_.observeStates();
}
SetTargetsResult Joint::setTarget(const JointTarget& target) {
    return group_.setTargets({target});
}
} // namespace rosa::hardware::direct
