#include "rosa/robot/detail/RobotStateSourceGrpcProxy.h"

#include <rosa/remote/detail/HostAccess.h>

#include <atomic>
#include <chrono>
#include <thread>

#include "rosa/robot/detail/RobotStateCodec.h"

namespace rosa::robot::detail {
namespace {

using Failure = ::rosa::ErrorInfo<::rosa::remote::TransportError>;

Failure mapStatus(const ::grpc::Status& status) {
    using Error = ::rosa::remote::TransportError;
    Error reason = Error::kPeerFault;
    switch (status.error_code()) {
    case ::grpc::StatusCode::DEADLINE_EXCEEDED:
        reason = Error::kTimeout;
        break;
    case ::grpc::StatusCode::CANCELLED:
        reason = Error::kCanceled;
        break;
    case ::grpc::StatusCode::UNAVAILABLE:
        reason = Error::kDisconnected;
        break;
    case ::grpc::StatusCode::RESOURCE_EXHAUSTED:
        reason = Error::kOverloaded;
        break;
    case ::grpc::StatusCode::PERMISSION_DENIED:
        reason = Error::kAccessDenied;
        break;
    default:
        break;
    }
    return Failure(reason, static_cast<int32_t>(status.error_code()), status.error_message());
}

} // namespace

struct RobotStateSourceGrpcProxy::Impl {
    explicit Impl(const ::rosa::remote::Session& session)
        : session(session),
          stub(::rosa::robot::proto::RobotStateSource::NewStub(
              ::rosa::remote::detail::SessionAccess::channel(session))) {
    }

    ::rosa::remote::Session session;
    ::std::unique_ptr<::rosa::robot::proto::RobotStateSource::Stub> stub;
};

RobotStateSourceGrpcProxy::RobotStateSourceGrpcProxy(const ::rosa::remote::Session& session)
    : impl_(::std::make_shared<Impl>(session)) {
}

::tl::expected<RobotState, Failure> RobotStateSourceGrpcProxy::getCurrentState() const {
    ::grpc::ClientContext context;
    context.set_deadline(::std::chrono::system_clock::now() + ::std::chrono::seconds(5));
    ::rosa::robot::proto::GetRobotStateRequest request;
    ::rosa::robot::proto::GetRobotStateResponse response;
    const auto status = impl_->stub->GetCurrentState(&context, request, &response);
    if (!status.ok())
        return ::tl::make_unexpected(mapStatus(status));
    return decodeRobotState(response.state());
}

::rosa::StateView<RobotState, ::rosa::remote::TransportError> RobotStateSourceGrpcProxy::observeState() const {
    const auto impl = impl_;
    return ::rosa::StateView<RobotState, ::rosa::remote::TransportError>::fromSource([impl](auto sink) {
        struct Stream final {
            ::grpc::ClientContext context;
            ::std::atomic<bool> cancelled{false};
            ::std::thread worker;

            void stop() noexcept {
                cancelled.store(true, ::std::memory_order_release);
                context.TryCancel();
                if (worker.joinable()) {
                    if (worker.get_id() == ::std::this_thread::get_id())
                        worker.detach();
                    else
                        worker.join();
                }
            }
        };

        auto stream = ::std::make_shared<Stream>();
        stream->context.set_deadline(::std::chrono::system_clock::now() + ::std::chrono::hours(24));
        try {
            stream->worker = ::std::thread([impl, stream, sink]() mutable {
                ::rosa::robot::proto::SubscribeRobotStateRequest request;
                auto reader = impl->stub->SubscribeState(&stream->context, request);
                ::rosa::robot::proto::RobotStateNotification notification;
                while (reader->Read(&notification)) {
                    auto state = decodeRobotState(notification.state());
                    if (!state) {
                        sink.reportFault(state.error());
                        break;
                    }
                    sink.set(*state);
                }
                const auto status = reader->Finish();
                if (!stream->cancelled.load(::std::memory_order_acquire) && !status.ok())
                    sink.reportFault(mapStatus(status));
                sink.complete();
            });
        } catch (...) {
            sink.reportFault(Failure(::rosa::remote::TransportError::kOverloaded, 0,
                                     "could not start RobotStateSource subscription thread"));
            sink.complete();
            return ::rosa::ActivationHandle{};
        }
        return ::rosa::ActivationHandle([stream] { stream->stop(); });
    });
}

} // namespace rosa::robot::detail
