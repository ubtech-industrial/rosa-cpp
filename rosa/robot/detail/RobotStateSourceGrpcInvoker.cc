#include "rosa/robot/detail/RobotStateSourceGrpcInvoker.h"

#include <rosa/remote/detail/GrpcStatusMapping.h>

#include <condition_variable>
#include <cstddef>
#include <deque>
#include <mutex>
#include <optional>

#include "rosa/robot/detail/RobotStateCodec.h"

namespace rosa::robot::detail {
namespace {

constexpr std::size_t kMaxPendingStates = 64;

struct StateQueue {
    std::mutex mutex;
    std::condition_variable ready;
    std::deque<RobotState> values;
    std::optional<::rosa::ErrorInfo<::rosa::remote::TransportError>> fault;
    bool completed{false};
    bool overloaded{false};
};

} // namespace

RobotStateSourceGrpcInvoker::RobotStateSourceGrpcInvoker(::std::shared_ptr<RobotStateSource> implementation,
                                                         ::std::shared_ptr<::rosa::remote::detail::TransportCore>)
    : implementation_(::std::move(implementation)) {
}

::grpc::Status RobotStateSourceGrpcInvoker::GetCurrentState(::grpc::ServerContext*,
                                                            const ::rosa::robot::proto::GetRobotStateRequest*,
                                                            ::rosa::robot::proto::GetRobotStateResponse* response) {
    auto result = implementation_->getCurrentState().get();
    if (!result) {
        return ::grpc::Status(::grpc::StatusCode::INTERNAL, result.error().message());
    }
    response->set_state(encodeRobotState(*result));
    return ::grpc::Status::OK;
}

::grpc::Status RobotStateSourceGrpcInvoker::SubscribeState(
    ::grpc::ServerContext* context, const ::rosa::robot::proto::SubscribeRobotStateRequest*,
    ::grpc::ServerWriter<::rosa::robot::proto::RobotStateNotification>* writer) {
    auto queue = ::std::make_shared<StateQueue>();
    auto view = implementation_->observeState();
    auto subscription = view.subscribe(
        [queue](const auto& snapshot) {
            {
                ::std::lock_guard<::std::mutex> lock(queue->mutex);
                if (queue->completed)
                    return;
                if (queue->values.size() >= kMaxPendingStates) {
                    queue->overloaded = true;
                    queue->completed = true;
                    queue->values.clear();
                    queue->ready.notify_one();
                    return;
                }
                if (snapshot.isCurrent()) {
                    queue->values.push_back(snapshot.current());
                } else if (snapshot.isStale()) {
                    queue->values.push_back(snapshot.stale().lastValue());
                } else if (snapshot.isFaulted()) {
                    queue->fault = snapshot.faulted().fault();
                    queue->completed = true;
                } else {
                    queue->completed = true;
                }
            }
            queue->ready.notify_one();
        },
        [queue] {
            {
                ::std::lock_guard<::std::mutex> lock(queue->mutex);
                queue->completed = true;
            }
            queue->ready.notify_one();
        });

    while (!context->IsCancelled()) {
        RobotState next;
        {
            ::std::unique_lock<::std::mutex> lock(queue->mutex);
            queue->ready.wait_for(lock, ::std::chrono::milliseconds(50),
                                  [&] { return !queue->values.empty() || queue->completed || context->IsCancelled(); });
            if (queue->values.empty()) {
                if (queue->completed || context->IsCancelled())
                    break;
                continue;
            }
            next = queue->values.front();
            queue->values.pop_front();
        }
        ::rosa::robot::proto::RobotStateNotification notification;
        notification.set_state(encodeRobotState(next));
        if (!writer->Write(notification))
            break;
    }
    bool overloaded = false;
    auto fault = ::std::optional<::rosa::ErrorInfo<::rosa::remote::TransportError>>{};
    {
        ::std::lock_guard<::std::mutex> lock(queue->mutex);
        overloaded = queue->overloaded;
        fault = queue->fault;
    }
    subscription.unsubscribe();
    if (overloaded)
        return ::grpc::Status(::grpc::StatusCode::RESOURCE_EXHAUSTED,
                              "RobotStateSource subscriber could not keep up with state changes");
    if (fault)
        return ::grpc::Status(::rosa::remote::detail::grpcCode(fault->reason()), fault->message());
    return ::grpc::Status::OK;
}

} // namespace rosa::robot::detail
