#include "rosa/robot/RobotStateSourceClient.h"

#include <rosa/ActivationHandle.h>
#include <rosa/remote/detail/DispatchEngine.h>

#include <thread>

#include "rosa/robot/RobotStateSourceService.h"
#include "rosa/robot/detail/RobotStateSourceGrpcProxy.h"

namespace rosa::robot {

struct RobotStateSourceClient::RouteView {
    RouteView() : context(::rosa::remote::CallContext::current()) {
    }
    RouteView(const RouteView& other)
        : resolver(other.resolver), scope(other.scope), context(other.context), cancellation(other.cancellation) {
    }

    ::std::shared_ptr<::rosa::remote::TargetResolver> resolver;
    ::rosa::remote::RouteScope scope;
    ::rosa::remote::CallContext context;
    ::rosa::remote::CancellationToken cancellation;
};

RobotStateSourceClient::RobotStateSourceClient(const ::rosa::remote::Session& session)
    : proxy_(::std::make_shared<::rosa::robot::detail::RobotStateSourceGrpcProxy>(session)) {
}

RobotStateSourceClient::RobotStateSourceClient(::std::shared_ptr<::rosa::remote::TargetResolver> resolver)
    : routed_(::std::make_shared<RouteView>()) {
    if (!resolver)
        throw ::std::invalid_argument("RobotStateSource resolver must not be empty");
    routed_->resolver = ::std::move(resolver);
}

RobotStateSourceClient::RobotStateSourceClient(
    ::std::shared_ptr<::rosa::robot::detail::RobotStateSourceGrpcProxy> proxy)
    : proxy_(::std::move(proxy)) {
}

RobotStateSourceClient::RobotStateSourceClient(::std::shared_ptr<RouteView> routed) : routed_(::std::move(routed)) {
}

RobotStateSourceClient RobotStateSourceClient::withRouteScope(::rosa::remote::RouteScope scope) const {
    if (!routed_)
        return RobotStateSourceClient(proxy_);
    auto view = ::std::make_shared<RouteView>(*routed_);
    view->scope = ::std::move(scope);
    return RobotStateSourceClient(::std::move(view));
}

const ::rosa::remote::ServiceMetadata& RobotStateSourceClient::serviceMetadata() {
    return RobotStateSourceService::serviceMetadata();
}

::async::task<::tl::expected<RobotState, ::rosa::ErrorInfo<::rosa::remote::TransportError>>>
RobotStateSourceClient::getCurrentState() const {
    if (routed_) {
        return ::rosa::remote::detail::dispatchSingle(
            routed_->resolver, ::rosa::remote::RouteQuery{serviceMetadata(), ::tl::nullopt, routed_->scope},
            routed_->context, routed_->cancellation,
            [](const ::rosa::remote::Session& session) { return RobotStateSourceClient(session).getCurrentState(); });
    }

    using Result = ::tl::expected<RobotState, ::rosa::ErrorInfo<::rosa::remote::TransportError>>;
    auto completion = ::std::make_shared<::async::event_task<Result>>();
    auto task = completion->get_task();
    const auto proxy = proxy_;
    ::std::thread([completion, proxy] {
        try {
            completion->set(proxy->getCurrentState());
        } catch (const ::std::exception& error) {
            completion->set(::tl::make_unexpected(::rosa::ErrorInfo<::rosa::remote::TransportError>(
                ::rosa::remote::TransportError::kPeerFault, 0, error.what())));
        } catch (...) {
            completion->set(::tl::make_unexpected(::rosa::ErrorInfo<::rosa::remote::TransportError>(
                ::rosa::remote::TransportError::kPeerFault, 0, "RobotStateSource call failed")));
        }
    }).detach();
    return task;
}

::rosa::StateView<RobotState, ::rosa::remote::TransportError> RobotStateSourceClient::observeState() {
    if (!routed_)
        return proxy_->observeState();

    auto routed = routed_;
    return ::rosa::StateView<RobotState, ::rosa::remote::TransportError>::fromSource([routed](auto sink) {
        const ::rosa::remote::RouteQuery query{serviceMetadata(), ::tl::nullopt, routed->scope};
        auto resolved = routed->resolver->resolveTargets(query).get();
        if (!resolved) {
            sink.reportFault(resolved.error());
            sink.complete();
            return ::rosa::ActivationHandle{};
        }
        auto selected = ::rosa::remote::detail::chooseTarget(*resolved, ::tl::nullopt);
        if (!selected) {
            sink.reportFault(selected.error());
            sink.complete();
            return ::rosa::ActivationHandle{};
        }
        auto view = RobotStateSourceClient(selected->session).observeState();
        auto subscription =
            view.subscribe([sink](const auto& snapshot) { sink.publish(snapshot); }, [sink] { sink.complete(); });
        auto subscriptionOwner = ::std::make_shared<::rosa::Subscription>(::std::move(subscription));
        return ::rosa::ActivationHandle([subscriptionOwner] { subscriptionOwner->unsubscribe(); });
    });
}

} // namespace rosa::robot
