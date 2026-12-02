#pragma once

#include <rosa/hardware/detail/JointGroupEntity.h>

#include <memory>
#include <string>
#include <utility>

namespace rosa::hardware {

// A single-joint client interface. Observation uses the existing one-member
// group views; setTarget requires target.jointId to match jointId().
class Joint {
   protected:
    Joint() = default;

   public:
    Joint(const Joint&) = delete;
    Joint& operator=(const Joint&) = delete;
    virtual ~Joint() = default;

    virtual const ::std::string& jointId() const noexcept = 0;
    virtual ::async::task<::tl::expected<void, ::rosa::Failure<EnableJointError, ::rosa::TransportError>>> enable() = 0;
    virtual ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>> disable() = 0;
    virtual ::rosa::StateView<JointStatusGroup, ::rosa::Issue<::rosa::TransportError>> observeStatuses() = 0;
    virtual ::rosa::StateView<JointStateGroup, ::rosa::Issue<::rosa::TransportError>> observeStates() = 0;
    virtual ::async::task<::tl::expected<void, ::rosa::Failure<SetJointTargetError, ::rosa::TransportError>>> setTarget(
        JointTarget target) = 0;
};

} // namespace rosa::hardware

namespace rosa::hardware::detail {

// A single-joint view of one service; construction does not perform discovery.
class JointEntity final : public ::rosa::hardware::Joint {
   public:
    JointEntity(::std::shared_ptr<JointControlService> service, ::std::string id)
        : id_(::std::move(id)), group_(::std::move(service), id_, {id_}) {
    }

    const ::std::string& jointId() const noexcept override {
        return id_;
    }
    ::async::task<::tl::expected<void, ::rosa::Failure<EnableJointError, ::rosa::TransportError>>> enable() override {
        return group_.enable();
    }
    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>> disable() override {
        return group_.disable();
    }
    ::rosa::StateView<JointStatusGroup, ::rosa::Issue<::rosa::TransportError>> observeStatuses() override {
        return group_.observeStatuses();
    }
    ::rosa::StateView<JointStateGroup, ::rosa::Issue<::rosa::TransportError>> observeStates() override {
        return group_.observeStates();
    }
    ::async::task<::tl::expected<void, ::rosa::Failure<SetJointTargetError, ::rosa::TransportError>>> setTarget(
        JointTarget target) override {
        return group_.setTargets({::std::move(target)});
    }

   private:
    ::std::string id_;
    JointGroupEntity group_;
};

} // namespace rosa::hardware::detail
