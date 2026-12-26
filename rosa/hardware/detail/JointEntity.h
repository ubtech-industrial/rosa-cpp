#pragma once

#include <rosa/hardware/detail/JointGroupEntity.h>

#include <chrono>
#include <memory>
#include <string>
#include <tl/optional.hpp>
#include <utility>

namespace rosa::hardware {

// Single-joint client convenience interface backed by JointControlService.
class Joint {
   protected:
    Joint() = default;

   public:
    Joint(const Joint&) = delete;
    Joint& operator=(const Joint&) = delete;
    virtual ~Joint() = default;

    virtual JointId jointId() const = 0;
    virtual ::rosa::StateView<JointStatesSnapshot, ::rosa::ErrorSet<JointControlError, ::rosa::remote::TransportError>>
    states() const = 0;
    virtual ::async::task<::tl::expected<
        JointDescriptor, ::rosa::ErrorInfo<::rosa::ErrorSet<JointControlError, ::rosa::remote::TransportError>>>>
    queryDescriptor() const = 0;
    virtual ::async::task<
        ::tl::expected<void, ::rosa::ErrorInfo<::rosa::ErrorSet<JointControlError, ::rosa::remote::TransportError>>>>
    enable() = 0;
    virtual ::async::task<
        ::tl::expected<void, ::rosa::ErrorInfo<::rosa::ErrorSet<JointControlError, ::rosa::remote::TransportError>>>>
    disable() = 0;
    virtual ::async::task<
        ::tl::expected<void, ::rosa::ErrorInfo<::rosa::ErrorSet<JointControlError, ::rosa::remote::TransportError>>>>
    stopControlled() = 0;
    virtual ::async::task<
        ::tl::expected<void, ::rosa::ErrorInfo<::rosa::ErrorSet<JointControlError, ::rosa::remote::TransportError>>>>
    setTarget(JointTarget target, ::tl::optional<::std::chrono::nanoseconds> watchdogTimeout = ::tl::nullopt) = 0;
};

} // namespace rosa::hardware

namespace rosa::hardware::detail {

class JointEntity final : public ::rosa::hardware::Joint {
   public:
    JointEntity(::std::shared_ptr<JointControlService> service, ::std::string id)
        : service_(service), id_(::std::move(id)), group_(::std::move(service), id_, {id_}) {
    }

    JointId jointId() const override {
        return id_;
    }

    ::rosa::StateView<JointStatesSnapshot, ::rosa::ErrorSet<JointControlError, ::rosa::remote::TransportError>> states()
        const override {
        return group_.states();
    }

    ::async::task<::tl::expected<
        JointDescriptor, ::rosa::ErrorInfo<::rosa::ErrorSet<JointControlError, ::rosa::remote::TransportError>>>>
    queryDescriptor() const override {
        using ServiceResult =
            ::tl::expected<::tl::optional<JointDescriptor>, ::rosa::ErrorInfo<::rosa::remote::TransportError>>;
        using EntityFailure = ::rosa::ErrorInfo<::rosa::ErrorSet<JointControlError, ::rosa::remote::TransportError>>;
        using EntityResult = ::tl::expected<JointDescriptor, EntityFailure>;
        return service_->queryJointDescriptor(id_).then([id = id_](ServiceResult result) -> EntityResult {
            if (!result) {
                auto reason = result.error().getIf<::rosa::remote::TransportError>();
                return ::tl::make_unexpected(EntityFailure(reason ? *reason : ::rosa::remote::TransportError::kUnknown,
                                                           result.error().code(), result.error().message()));
            }
            if (!*result) {
                return ::tl::make_unexpected(
                    EntityFailure(JointControlError::kJointNotFound, 0, "unknown joint: " + id));
            }
            return ::std::move(**result);
        });
    }

    ::async::task<
        ::tl::expected<void, ::rosa::ErrorInfo<::rosa::ErrorSet<JointControlError, ::rosa::remote::TransportError>>>>
    enable() override {
        return group_.enable();
    }

    ::async::task<
        ::tl::expected<void, ::rosa::ErrorInfo<::rosa::ErrorSet<JointControlError, ::rosa::remote::TransportError>>>>
    disable() override {
        return group_.disable();
    }

    ::async::task<
        ::tl::expected<void, ::rosa::ErrorInfo<::rosa::ErrorSet<JointControlError, ::rosa::remote::TransportError>>>>
    stopControlled() override {
        return group_.stopControlled();
    }

    ::async::task<
        ::tl::expected<void, ::rosa::ErrorInfo<::rosa::ErrorSet<JointControlError, ::rosa::remote::TransportError>>>>
    setTarget(JointTarget target, ::tl::optional<::std::chrono::nanoseconds> watchdogTimeout = ::tl::nullopt) override {
        return group_.setTargets({::std::move(target)}, watchdogTimeout);
    }

   private:
    ::std::shared_ptr<JointControlService> service_;
    ::std::string id_;
    JointGroupEntity group_;
};

} // namespace rosa::hardware::detail
