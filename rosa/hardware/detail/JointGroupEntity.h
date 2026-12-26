#pragma once

#include <rosa/hardware/Joint.h>

#include <chrono>
#include <memory>
#include <stdexcept>
#include <string>
#include <tl/optional.hpp>
#include <unordered_set>
#include <utility>
#include <vector>

namespace rosa::hardware::detail {

class JointGroupEntity final : public ::rosa::hardware::JointGroupController {
   public:
    JointGroupEntity(::std::shared_ptr<::rosa::hardware::JointControlService> service, ::std::string groupId,
                     ::std::vector<::std::string> jointIds)
        : service_(::std::move(service)), groupId_(::std::move(groupId)), jointIds_(::std::move(jointIds)) {
        if (!service_ || groupId_.empty() || jointIds_.empty()) {
            throw ::std::invalid_argument("JointGroupEntity needs a service, groupId and joints");
        }
        for (const auto& id : jointIds_) {
            if (id.empty() || !jointSet_.insert(id).second) {
                throw ::std::invalid_argument("joint ids must be nonempty and unique");
            }
        }
    }

    ::rosa::hardware::JointGroupId groupId() const override {
        return groupId_;
    }

    ::rosa::StateView<::rosa::hardware::JointStatesSnapshot,
                      ::rosa::ErrorSet<::rosa::hardware::JointControlError, ::rosa::remote::TransportError>>
    states() const override {
        return service_->observeJointStates(jointIds_);
    }

    ::async::task<::tl::expected<
        ::rosa::hardware::JointGroupDescriptor,
        ::rosa::ErrorInfo<::rosa::ErrorSet<::rosa::hardware::JointControlError, ::rosa::remote::TransportError>>>>
    queryDescriptor() const override {
        using ServiceResult = ::tl::expected<::tl::optional<::rosa::hardware::JointGroupDescriptor>,
                                             ::rosa::ErrorInfo<::rosa::remote::TransportError>>;
        using EntityFailure =
            ::rosa::ErrorInfo<::rosa::ErrorSet<::rosa::hardware::JointControlError, ::rosa::remote::TransportError>>;
        using EntityResult = ::tl::expected<::rosa::hardware::JointGroupDescriptor, EntityFailure>;
        return service_->queryGroupDescriptor(groupId_).then([id = groupId_](ServiceResult result) -> EntityResult {
            if (!result) {
                auto reason = result.error().getIf<::rosa::remote::TransportError>();
                return ::tl::make_unexpected(EntityFailure(reason ? *reason : ::rosa::remote::TransportError::kUnknown,
                                                           result.error().code(), result.error().message()));
            }
            if (!*result) {
                return ::tl::make_unexpected(EntityFailure(::rosa::hardware::JointControlError::kGroupNotFound, 0,
                                                           "unknown joint group: " + id));
            }
            return ::std::move(**result);
        });
    }

    ::async::task<::tl::expected<
        void, ::rosa::ErrorInfo<::rosa::ErrorSet<::rosa::hardware::JointControlError, ::rosa::remote::TransportError>>>>
    enable() override {
        return service_->enable(jointIds_);
    }

    ::async::task<::tl::expected<
        void, ::rosa::ErrorInfo<::rosa::ErrorSet<::rosa::hardware::JointControlError, ::rosa::remote::TransportError>>>>
    disable() override {
        return service_->disable(jointIds_);
    }

    ::async::task<::tl::expected<
        void, ::rosa::ErrorInfo<::rosa::ErrorSet<::rosa::hardware::JointControlError, ::rosa::remote::TransportError>>>>
    stopControlled() override {
        return service_->stopControlled(jointIds_);
    }

    ::async::task<::tl::expected<
        void, ::rosa::ErrorInfo<::rosa::ErrorSet<::rosa::hardware::JointControlError, ::rosa::remote::TransportError>>>>
    setTargets(::std::vector<::rosa::hardware::JointTarget> targets,
               ::tl::optional<::std::chrono::nanoseconds> watchdogTimeout) override {
        using Error = ::rosa::hardware::JointControlError;
        using Failure = ::rosa::ErrorInfo<::rosa::ErrorSet<Error, ::rosa::remote::TransportError>>;
        using Result = ::tl::expected<void, Failure>;
        if (targets.empty()) {
            return ::async::make_task(Result{});
        }
        if (watchdogTimeout && *watchdogTimeout <= ::std::chrono::nanoseconds::zero()) {
            return ::async::make_task(Result(::tl::make_unexpected(Failure(Error::kInvalidWatchdogTimeout))));
        }
        ::std::unordered_set<::std::string> seen;
        for (const auto& target : targets) {
            if (!jointSet_.count(target.jointId)) {
                return ::async::make_task(Result(::tl::make_unexpected(Failure(Error::kJointNotFound))));
            }
            if (!seen.insert(target.jointId).second) {
                return ::async::make_task(Result(::tl::make_unexpected(Failure(Error::kInvalidTarget))));
            }
        }
        return service_->setTargets(::std::move(targets), watchdogTimeout);
    }

   private:
    ::std::shared_ptr<::rosa::hardware::JointControlService> service_;
    ::std::string groupId_;
    ::std::vector<::std::string> jointIds_;
    ::std::unordered_set<::std::string> jointSet_;
};

} // namespace rosa::hardware::detail
