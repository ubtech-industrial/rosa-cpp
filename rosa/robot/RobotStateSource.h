#pragma once

#include <async++.h>
#include <rosa/StateView.h>
#include <rosa/remote/TransportError.h>

#include <memory>
#include <tl/expected.hpp>

#include "rosa/robot/RobotState.h"

namespace rosa::robot {

class RobotStateSource {
   protected:
    RobotStateSource() = default;

   public:
    RobotStateSource(const RobotStateSource&) = delete;
    RobotStateSource& operator=(const RobotStateSource&) = delete;
    RobotStateSource(RobotStateSource&&) = delete;
    RobotStateSource& operator=(RobotStateSource&&) = delete;
    virtual ~RobotStateSource() = default;

    virtual ::async::task<::tl::expected<RobotState, ::rosa::ErrorInfo<::rosa::remote::TransportError>>>
    getCurrentState() const = 0;
    virtual ::rosa::StateView<RobotState, ::rosa::remote::TransportError> observeState() = 0;
};

} // namespace rosa::robot
