#pragma once

#include <rosa/remote/ServiceBinding.h>

#include "rosa/robot/RobotStateSourceClient.h"
#include "rosa/robot/RobotStateSourceService.h"

namespace rosa::remote {

template <>
struct ServiceBinding<::rosa::robot::RobotStateSource> {
    using Interface = ::rosa::robot::RobotStateSource;
    using Client = ::rosa::robot::RobotStateSourceClient;
    using Service = ::rosa::robot::RobotStateSourceService;

    static const ServiceMetadata& metadata() {
        return Client::serviceMetadata();
    }
    static ::std::shared_ptr<Interface> makeClient(const Session& session) {
        return ::std::make_shared<Client>(session);
    }
    static ::std::shared_ptr<Interface> makeClient(::std::shared_ptr<TargetResolver> resolver, RouteScope scope = {}) {
        return ::std::shared_ptr<Interface>(
            new Client(Client(::std::move(resolver)).withRouteScope(::std::move(scope))));
    }
    static void registerTo(Server& server, ::std::shared_ptr<Interface> implementation) {
        Service::registerTo(server, ::std::move(implementation));
    }
};

} // namespace rosa::remote
