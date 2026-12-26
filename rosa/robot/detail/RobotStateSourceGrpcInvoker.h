#pragma once

#include <grpcpp/grpcpp.h>
#include <rosa/remote/detail/TransportCore.h>

#include <memory>

#include "rosa/robot/RobotStateSource.h"
#include "rosa/robot/proto/robot_state.grpc.pb.h"

namespace rosa::robot::detail {

class RobotStateSourceGrpcInvoker final : public ::rosa::robot::proto::RobotStateSource::Service {
   public:
    RobotStateSourceGrpcInvoker(::std::shared_ptr<RobotStateSource> implementation,
                                ::std::shared_ptr<::rosa::remote::detail::TransportCore>);

    ::grpc::Status GetCurrentState(::grpc::ServerContext*, const ::rosa::robot::proto::GetRobotStateRequest*,
                                   ::rosa::robot::proto::GetRobotStateResponse*) override;
    ::grpc::Status SubscribeState(::grpc::ServerContext*, const ::rosa::robot::proto::SubscribeRobotStateRequest*,
                                  ::grpc::ServerWriter<::rosa::robot::proto::RobotStateNotification>*) override;

   private:
    ::std::shared_ptr<RobotStateSource> implementation_;
};

} // namespace rosa::robot::detail
