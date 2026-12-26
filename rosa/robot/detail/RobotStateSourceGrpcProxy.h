#pragma once

#include <grpcpp/grpcpp.h>
#include <rosa/remote/Session.h>

#include <memory>

#include "rosa/robot/RobotStateSource.h"
#include "rosa/robot/proto/robot_state.grpc.pb.h"

namespace rosa::robot::detail {

class RobotStateSourceGrpcProxy final {
   public:
    explicit RobotStateSourceGrpcProxy(const ::rosa::remote::Session& session);
    RobotStateSourceGrpcProxy(const RobotStateSourceGrpcProxy&) = delete;
    RobotStateSourceGrpcProxy& operator=(const RobotStateSourceGrpcProxy&) = delete;

    ::tl::expected<RobotState, ::rosa::ErrorInfo<::rosa::remote::TransportError>> getCurrentState() const;
    ::rosa::StateView<RobotState, ::rosa::remote::TransportError> observeState() const;

   private:
    struct Impl;
    ::std::shared_ptr<Impl> impl_;
};

} // namespace rosa::robot::detail
