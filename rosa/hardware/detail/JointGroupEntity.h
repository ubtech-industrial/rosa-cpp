#pragma once

#include <rosa/hardware/Joint.h>

#include <memory>
#include <stdexcept>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

namespace rosa::hardware::detail {

// A group delegates its operations to one JointControlService.
class JointGroupEntity final : public ::rosa::hardware::JointGroupController {
   public:
    JointGroupEntity(::std::shared_ptr<::rosa::hardware::JointControlService> service, ::std::string name,
                     ::std::vector<::std::string> jointIds)
        : service_(::std::move(service)), name_(::std::move(name)), jointIds_(::std::move(jointIds)) {
        if (!service_ || name_.empty() || jointIds_.empty()) {
            throw ::std::invalid_argument("JointGroupEntity needs a service, name and joints");
        }
        for (const auto& id : jointIds_) {
            if (id.empty() || !jointSet_.insert(id).second) {
                throw ::std::invalid_argument("joint ids must be nonempty and unique");
            }
        }
    }

    const ::std::string& name() const override {
        return name_;
    }
    const ::std::vector<::std::string>& jointIds() const override {
        return jointIds_;
    }

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::hardware::EnableJointError, ::rosa::TransportError>>>
    enable() override {
        return service_->enable(jointIds_);
    }
    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>> disable() override {
        return service_->disable(jointIds_);
    }
    ::rosa::StateView<::rosa::hardware::JointStatusGroup, ::rosa::Issue<::rosa::TransportError>> observeStatuses()
        override {
        return service_->observeStatuses(jointIds_);
    }
    ::rosa::StateView<::rosa::hardware::JointStateGroup, ::rosa::Issue<::rosa::TransportError>> observeStates()
        override {
        return service_->observeStates(jointIds_);
    }
    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::hardware::SetJointTargetError, ::rosa::TransportError>>>
    setTargets(::std::vector<::rosa::hardware::JointTarget> targets) override {
        using Error = ::rosa::hardware::SetJointTargetError;
        using Result = ::tl::expected<void, ::rosa::Failure<Error, ::rosa::TransportError>>;
        ::std::unordered_set<::std::string> seen;
        for (const auto& target : targets) {
            if (!jointSet_.count(target.jointId)) {
                return ::async::make_task(Result(
                    ::tl::make_unexpected(::rosa::Failure<Error, ::rosa::TransportError>(Error::kJointNotFound))));
            }
            if (!seen.insert(target.jointId).second || (!target.position && !target.velocity && !target.effort)) {
                return ::async::make_task(Result(
                    ::tl::make_unexpected(::rosa::Failure<Error, ::rosa::TransportError>(Error::kInvalidTarget))));
            }
        }
        return service_->setTargets(::std::move(targets));
    }

   private:
    ::std::shared_ptr<::rosa::hardware::JointControlService> service_;
    ::std::string name_;
    ::std::vector<::std::string> jointIds_;
    ::std::unordered_set<::std::string> jointSet_;
};

} // namespace rosa::hardware::detail
