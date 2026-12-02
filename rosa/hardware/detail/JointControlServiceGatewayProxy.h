// Hand-written ROSA discovery binding over the generated gRPC client (see GENERATION_NOTES.md).
#pragma once

#include <rosa/context/ServiceSelector.h>
#include <rosa/hardware/Joint.h>
#include <rosa/service/ServiceTypes.h>

#include <memory>
#include <optional>
#include <string>
#include <string_view>

namespace rosa::hardware {
inline constexpr ::std::string_view kJointControlServiceServiceNamespace = "hardware.grpc";
inline constexpr ::std::string_view kJointControlServiceServiceName = "JointControlService";
inline constexpr ::std::string_view kJointControlServiceGrpcServiceFqn = "rosa.hardware.grpc.JointControlService";

inline ::rosa::service::ServiceKey jointControlServiceServiceKey() {
    return {::std::string(kJointControlServiceServiceNamespace), ::std::string(kJointControlServiceServiceName), {}};
}
} // namespace rosa::hardware

namespace rosa::context::detail {
class ContextRuntime;
}

namespace rosa::hardware::detail {

class JointControlServiceGatewayProxy final : public ::rosa::hardware::JointControlService {
   public:
    explicit JointControlServiceGatewayProxy(::std::shared_ptr<::rosa::context::detail::ContextRuntime> runtime,
                                             ::rosa::service::ServiceKey key,
                                             ::rosa::context::ServiceSelector selector);
    ~JointControlServiceGatewayProxy() override;

    JointControlServiceGatewayProxy(const JointControlServiceGatewayProxy&) = delete;
    JointControlServiceGatewayProxy& operator=(const JointControlServiceGatewayProxy&) = delete;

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

   public:
    struct Impl;

   private:
    ::std::unique_ptr<Impl> impl_;
};

} // namespace rosa::hardware::detail
