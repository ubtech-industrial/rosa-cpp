// ts2x-generated: DO NOT EDIT.
#include "rosa/hardware/detail/ChassisGrpcProxy.h"

#include <async++.h>
#include <rosa/ErrorHandling.h>
#include <rosa/EventEmitter.h>
#include <rosa/EventStream.h>
#include <rosa/StateCell.h>
#include <rosa/StateView.h>
#include <rosa/Subscription.h>
#include <rosa/detail/RemoteDispatch.h>
#include <rosa/detail/RemoteEventSource.h>
#include <rosa/detail/RemoteStateSource.h>

#include <memory>
#include <mutex>
#include <stdexcept>
#include <tl/expected.hpp>
#include <utility>

#include "rosa/hardware/detail/HardwareCodec.h"
#include "rosa/hardware/grpc/hardware.grpc.pb.h"
#include "rosa/hardware/grpc/hardware.pb.h"

namespace rosa::hardware::detail {

namespace {

// One unary call.
//
// The Domain value is fulfilled from the call's own completion event, so
// the event is owned here rather than by the caller's stack.
class ChassisGetDeviceInfoCall final : public CompletionHandler {
   public:
    ChassisGetDeviceInfoCall(const ::std::shared_ptr<::rosa::hardware::grpc::Chassis::Stub>& stub,
                             const ::std::shared_ptr<RemoteRuntime>& runtime,
                             ::rosa::hardware::grpc::ChassisGetDeviceInfoRequest request,
                             ::std::shared_ptr<ClientResources> calls)
        : stub_(stub), runtime_(runtime), calls_(::std::move(calls)), request_(::std::move(request)) {
    }

    ::async::task<::tl::expected<::rosa::hardware::ChassisDeviceInfo, ::rosa::Failure<::rosa::TransportError>>>
    start() {
        auto task = event_.get_task();
        ClientResources::Admission admission;
        try {
            admission = calls_->add(shared_from_this());
        } catch (...) {
            runtime_->release_handler(this);
            event_.set_exception(::std::current_exception());
            return task;
        }
        if (admission != ClientResources::Admission::kAccepted || runtime_->stopping()) {
            calls_->remove(this);
            runtime_->release_handler(this);
            const bool exhausted = admission == ClientResources::Admission::kExhausted;
            event_.set(::tl::expected<::rosa::hardware::ChassisDeviceInfo, ::rosa::Failure<::rosa::TransportError>>(
                ::tl::unexpected(as_failure<::rosa::Failure<::rosa::TransportError>>(TransportFailure(
                    exhausted ? ::rosa::TransportError::kResourceExhausted : ::rosa::TransportError::kCancelled,
                    exhausted ? 8 : 1, exhausted ? "client unary capacity exceeded" : "client closed")))));
            return task;
        }
        runtime_->configure_unary(context_);
        reader_ = stub_->AsyncGetDeviceInfo(&context_, request_, runtime_->client_queue());
        reader_->Finish(&response_, &status_, this);
        return task;
    }

    void cancel() noexcept override {
        context_.TryCancel();
    }

    void complete(bool ok) override {
        (void)ok;
        calls_->remove(this);
        runtime_->release_handler(this);
        try {
            if (status_.ok()) {
                auto decoded = decodeChassisGetDeviceInfoResponse(response_);
                if (decoded) {
                    event_.set(::std::move(*decoded));
                } else {
                    event_.set(
                        ::tl::expected<::rosa::hardware::ChassisDeviceInfo, ::rosa::Failure<::rosa::TransportError>>(
                            ::tl::unexpected(as_failure<::rosa::Failure<::rosa::TransportError>>(decoded.error()))));
                }
            } else {
                event_.set(::tl::expected<::rosa::hardware::ChassisDeviceInfo, ::rosa::Failure<::rosa::TransportError>>(
                    ::tl::unexpected(as_failure<::rosa::Failure<::rosa::TransportError>>(
                        map_transport_status(status_.error_code(), status_.error_message())))));
            }
        } catch (...) {
            event_.set_exception(::std::current_exception());
        }
    }

   private:
    ::std::shared_ptr<::rosa::hardware::grpc::Chassis::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    // The event that completes the task `start` handed out.
    ::async::event_task<::tl::expected<::rosa::hardware::ChassisDeviceInfo, ::rosa::Failure<::rosa::TransportError>>>
        event_;
    ::std::shared_ptr<ClientResources> calls_;
    ::grpc::ClientContext context_;
    ::rosa::hardware::grpc::ChassisGetDeviceInfoRequest request_;
    ::rosa::hardware::grpc::ChassisGetDeviceInfoResponse response_;
    ::grpc::Status status_;
    ::std::unique_ptr<::grpc::ClientAsyncResponseReader<::rosa::hardware::grpc::ChassisGetDeviceInfoResponse>> reader_;
};

// One unary call.
//
// The Domain value is fulfilled from the call's own completion event, so
// the event is owned here rather than by the caller's stack.
class ChassisDriveCall final : public CompletionHandler {
   public:
    ChassisDriveCall(const ::std::shared_ptr<::rosa::hardware::grpc::Chassis::Stub>& stub,
                     const ::std::shared_ptr<RemoteRuntime>& runtime,
                     ::rosa::hardware::grpc::ChassisDriveRequest request, ::std::shared_ptr<ClientResources> calls)
        : stub_(stub), runtime_(runtime), calls_(::std::move(calls)), request_(::std::move(request)) {
    }

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::hardware::DriveError, ::rosa::TransportError>>> start() {
        auto task = event_.get_task();
        ClientResources::Admission admission;
        try {
            admission = calls_->add(shared_from_this());
        } catch (...) {
            runtime_->release_handler(this);
            event_.set_exception(::std::current_exception());
            return task;
        }
        if (admission != ClientResources::Admission::kAccepted || runtime_->stopping()) {
            calls_->remove(this);
            runtime_->release_handler(this);
            const bool exhausted = admission == ClientResources::Admission::kExhausted;
            event_.set(::tl::expected<void, ::rosa::Failure<::rosa::hardware::DriveError, ::rosa::TransportError>>(
                ::tl::unexpected(
                    as_failure<::rosa::Failure<::rosa::hardware::DriveError, ::rosa::TransportError>>(TransportFailure(
                        exhausted ? ::rosa::TransportError::kResourceExhausted : ::rosa::TransportError::kCancelled,
                        exhausted ? 8 : 1, exhausted ? "client unary capacity exceeded" : "client closed")))));
            return task;
        }
        runtime_->configure_unary(context_);
        reader_ = stub_->AsyncDrive(&context_, request_, runtime_->client_queue());
        reader_->Finish(&response_, &status_, this);
        return task;
    }

    void cancel() noexcept override {
        context_.TryCancel();
    }

    void complete(bool ok) override {
        (void)ok;
        calls_->remove(this);
        runtime_->release_handler(this);
        try {
            if (status_.ok()) {
                auto decoded = decodeChassisDriveResponse(response_);
                if (decoded) {
                    event_.set(::std::move(*decoded));
                } else {
                    event_.set(
                        ::tl::expected<void, ::rosa::Failure<::rosa::hardware::DriveError, ::rosa::TransportError>>(
                            ::tl::unexpected(
                                as_failure<::rosa::Failure<::rosa::hardware::DriveError, ::rosa::TransportError>>(
                                    decoded.error()))));
                }
            } else {
                event_.set(::tl::expected<void, ::rosa::Failure<::rosa::hardware::DriveError, ::rosa::TransportError>>(
                    ::tl::unexpected(as_failure<::rosa::Failure<::rosa::hardware::DriveError, ::rosa::TransportError>>(
                        map_transport_status(status_.error_code(), status_.error_message())))));
            }
        } catch (...) {
            event_.set_exception(::std::current_exception());
        }
    }

   private:
    ::std::shared_ptr<::rosa::hardware::grpc::Chassis::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    // The event that completes the task `start` handed out.
    ::async::event_task<::tl::expected<void, ::rosa::Failure<::rosa::hardware::DriveError, ::rosa::TransportError>>>
        event_;
    ::std::shared_ptr<ClientResources> calls_;
    ::grpc::ClientContext context_;
    ::rosa::hardware::grpc::ChassisDriveRequest request_;
    ::rosa::hardware::grpc::ChassisDriveResponse response_;
    ::grpc::Status status_;
    ::std::unique_ptr<::grpc::ClientAsyncResponseReader<::rosa::hardware::grpc::ChassisDriveResponse>> reader_;
};

// One unary call.
//
// The Domain value is fulfilled from the call's own completion event, so
// the event is owned here rather than by the caller's stack.
class ChassisStopCall final : public CompletionHandler {
   public:
    ChassisStopCall(const ::std::shared_ptr<::rosa::hardware::grpc::Chassis::Stub>& stub,
                    const ::std::shared_ptr<RemoteRuntime>& runtime, ::rosa::hardware::grpc::ChassisStopRequest request,
                    ::std::shared_ptr<ClientResources> calls)
        : stub_(stub), runtime_(runtime), calls_(::std::move(calls)), request_(::std::move(request)) {
    }

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>> start() {
        auto task = event_.get_task();
        ClientResources::Admission admission;
        try {
            admission = calls_->add(shared_from_this());
        } catch (...) {
            runtime_->release_handler(this);
            event_.set_exception(::std::current_exception());
            return task;
        }
        if (admission != ClientResources::Admission::kAccepted || runtime_->stopping()) {
            calls_->remove(this);
            runtime_->release_handler(this);
            const bool exhausted = admission == ClientResources::Admission::kExhausted;
            event_.set(::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>(
                ::tl::unexpected(as_failure<::rosa::Failure<::rosa::TransportError>>(TransportFailure(
                    exhausted ? ::rosa::TransportError::kResourceExhausted : ::rosa::TransportError::kCancelled,
                    exhausted ? 8 : 1, exhausted ? "client unary capacity exceeded" : "client closed")))));
            return task;
        }
        runtime_->configure_unary(context_);
        reader_ = stub_->AsyncStop(&context_, request_, runtime_->client_queue());
        reader_->Finish(&response_, &status_, this);
        return task;
    }

    void cancel() noexcept override {
        context_.TryCancel();
    }

    void complete(bool ok) override {
        (void)ok;
        calls_->remove(this);
        runtime_->release_handler(this);
        try {
            if (status_.ok()) {
                auto decoded = decodeChassisStopResponse(response_);
                if (decoded) {
                    event_.set(::std::move(*decoded));
                } else {
                    event_.set(::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>(
                        ::tl::unexpected(as_failure<::rosa::Failure<::rosa::TransportError>>(decoded.error()))));
                }
            } else {
                event_.set(::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>(
                    ::tl::unexpected(as_failure<::rosa::Failure<::rosa::TransportError>>(
                        map_transport_status(status_.error_code(), status_.error_message())))));
            }
        } catch (...) {
            event_.set_exception(::std::current_exception());
        }
    }

   private:
    ::std::shared_ptr<::rosa::hardware::grpc::Chassis::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    // The event that completes the task `start` handed out.
    ::async::event_task<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>> event_;
    ::std::shared_ptr<ClientResources> calls_;
    ::grpc::ClientContext context_;
    ::rosa::hardware::grpc::ChassisStopRequest request_;
    ::rosa::hardware::grpc::ChassisStopResponse response_;
    ::grpc::Status status_;
    ::std::unique_ptr<::grpc::ClientAsyncResponseReader<::rosa::hardware::grpc::ChassisStopResponse>> reader_;
};

// One unary call.
//
// The Domain value is fulfilled from the call's own completion event, so
// the event is owned here rather than by the caller's stack.
class ChassisEnterFreeDriveCall final : public CompletionHandler {
   public:
    ChassisEnterFreeDriveCall(const ::std::shared_ptr<::rosa::hardware::grpc::Chassis::Stub>& stub,
                              const ::std::shared_ptr<RemoteRuntime>& runtime,
                              ::rosa::hardware::grpc::ChassisEnterFreeDriveRequest request,
                              ::std::shared_ptr<ClientResources> calls)
        : stub_(stub), runtime_(runtime), calls_(::std::move(calls)), request_(::std::move(request)) {
    }

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::hardware::FreeDriveError, ::rosa::TransportError>>>
    start() {
        auto task = event_.get_task();
        ClientResources::Admission admission;
        try {
            admission = calls_->add(shared_from_this());
        } catch (...) {
            runtime_->release_handler(this);
            event_.set_exception(::std::current_exception());
            return task;
        }
        if (admission != ClientResources::Admission::kAccepted || runtime_->stopping()) {
            calls_->remove(this);
            runtime_->release_handler(this);
            const bool exhausted = admission == ClientResources::Admission::kExhausted;
            event_.set(::tl::expected<void, ::rosa::Failure<::rosa::hardware::FreeDriveError, ::rosa::TransportError>>(
                ::tl::unexpected(as_failure<::rosa::Failure<::rosa::hardware::FreeDriveError, ::rosa::TransportError>>(
                    TransportFailure(
                        exhausted ? ::rosa::TransportError::kResourceExhausted : ::rosa::TransportError::kCancelled,
                        exhausted ? 8 : 1, exhausted ? "client unary capacity exceeded" : "client closed")))));
            return task;
        }
        runtime_->configure_unary(context_);
        reader_ = stub_->AsyncEnterFreeDrive(&context_, request_, runtime_->client_queue());
        reader_->Finish(&response_, &status_, this);
        return task;
    }

    void cancel() noexcept override {
        context_.TryCancel();
    }

    void complete(bool ok) override {
        (void)ok;
        calls_->remove(this);
        runtime_->release_handler(this);
        try {
            if (status_.ok()) {
                auto decoded = decodeChassisEnterFreeDriveResponse(response_);
                if (decoded) {
                    event_.set(::std::move(*decoded));
                } else {
                    event_.set(
                        ::tl::expected<void, ::rosa::Failure<::rosa::hardware::FreeDriveError, ::rosa::TransportError>>(
                            ::tl::unexpected(
                                as_failure<::rosa::Failure<::rosa::hardware::FreeDriveError, ::rosa::TransportError>>(
                                    decoded.error()))));
                }
            } else {
                event_.set(
                    ::tl::expected<void, ::rosa::Failure<::rosa::hardware::FreeDriveError, ::rosa::TransportError>>(
                        ::tl::unexpected(
                            as_failure<::rosa::Failure<::rosa::hardware::FreeDriveError, ::rosa::TransportError>>(
                                map_transport_status(status_.error_code(), status_.error_message())))));
            }
        } catch (...) {
            event_.set_exception(::std::current_exception());
        }
    }

   private:
    ::std::shared_ptr<::rosa::hardware::grpc::Chassis::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    // The event that completes the task `start` handed out.
    ::async::event_task<::tl::expected<void, ::rosa::Failure<::rosa::hardware::FreeDriveError, ::rosa::TransportError>>>
        event_;
    ::std::shared_ptr<ClientResources> calls_;
    ::grpc::ClientContext context_;
    ::rosa::hardware::grpc::ChassisEnterFreeDriveRequest request_;
    ::rosa::hardware::grpc::ChassisEnterFreeDriveResponse response_;
    ::grpc::Status status_;
    ::std::unique_ptr<::grpc::ClientAsyncResponseReader<::rosa::hardware::grpc::ChassisEnterFreeDriveResponse>> reader_;
};

// One unary call.
//
// The Domain value is fulfilled from the call's own completion event, so
// the event is owned here rather than by the caller's stack.
class ChassisParkCall final : public CompletionHandler {
   public:
    ChassisParkCall(const ::std::shared_ptr<::rosa::hardware::grpc::Chassis::Stub>& stub,
                    const ::std::shared_ptr<RemoteRuntime>& runtime, ::rosa::hardware::grpc::ChassisParkRequest request,
                    ::std::shared_ptr<ClientResources> calls)
        : stub_(stub), runtime_(runtime), calls_(::std::move(calls)), request_(::std::move(request)) {
    }

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::hardware::ParkError, ::rosa::TransportError>>> start() {
        auto task = event_.get_task();
        ClientResources::Admission admission;
        try {
            admission = calls_->add(shared_from_this());
        } catch (...) {
            runtime_->release_handler(this);
            event_.set_exception(::std::current_exception());
            return task;
        }
        if (admission != ClientResources::Admission::kAccepted || runtime_->stopping()) {
            calls_->remove(this);
            runtime_->release_handler(this);
            const bool exhausted = admission == ClientResources::Admission::kExhausted;
            event_.set(::tl::expected<void, ::rosa::Failure<::rosa::hardware::ParkError, ::rosa::TransportError>>(
                ::tl::unexpected(
                    as_failure<::rosa::Failure<::rosa::hardware::ParkError, ::rosa::TransportError>>(TransportFailure(
                        exhausted ? ::rosa::TransportError::kResourceExhausted : ::rosa::TransportError::kCancelled,
                        exhausted ? 8 : 1, exhausted ? "client unary capacity exceeded" : "client closed")))));
            return task;
        }
        runtime_->configure_unary(context_);
        reader_ = stub_->AsyncPark(&context_, request_, runtime_->client_queue());
        reader_->Finish(&response_, &status_, this);
        return task;
    }

    void cancel() noexcept override {
        context_.TryCancel();
    }

    void complete(bool ok) override {
        (void)ok;
        calls_->remove(this);
        runtime_->release_handler(this);
        try {
            if (status_.ok()) {
                auto decoded = decodeChassisParkResponse(response_);
                if (decoded) {
                    event_.set(::std::move(*decoded));
                } else {
                    event_.set(
                        ::tl::expected<void, ::rosa::Failure<::rosa::hardware::ParkError, ::rosa::TransportError>>(
                            ::tl::unexpected(
                                as_failure<::rosa::Failure<::rosa::hardware::ParkError, ::rosa::TransportError>>(
                                    decoded.error()))));
                }
            } else {
                event_.set(::tl::expected<void, ::rosa::Failure<::rosa::hardware::ParkError, ::rosa::TransportError>>(
                    ::tl::unexpected(as_failure<::rosa::Failure<::rosa::hardware::ParkError, ::rosa::TransportError>>(
                        map_transport_status(status_.error_code(), status_.error_message())))));
            }
        } catch (...) {
            event_.set_exception(::std::current_exception());
        }
    }

   private:
    ::std::shared_ptr<::rosa::hardware::grpc::Chassis::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    // The event that completes the task `start` handed out.
    ::async::event_task<::tl::expected<void, ::rosa::Failure<::rosa::hardware::ParkError, ::rosa::TransportError>>>
        event_;
    ::std::shared_ptr<ClientResources> calls_;
    ::grpc::ClientContext context_;
    ::rosa::hardware::grpc::ChassisParkRequest request_;
    ::rosa::hardware::grpc::ChassisParkResponse response_;
    ::grpc::Status status_;
    ::std::unique_ptr<::grpc::ClientAsyncResponseReader<::rosa::hardware::grpc::ChassisParkResponse>> reader_;
};

// One unary call.
//
// The Domain value is fulfilled from the call's own completion event, so
// the event is owned here rather than by the caller's stack.
class ChassisEstopCall final : public CompletionHandler {
   public:
    ChassisEstopCall(const ::std::shared_ptr<::rosa::hardware::grpc::Chassis::Stub>& stub,
                     const ::std::shared_ptr<RemoteRuntime>& runtime,
                     ::rosa::hardware::grpc::ChassisEstopRequest request, ::std::shared_ptr<ClientResources> calls)
        : stub_(stub), runtime_(runtime), calls_(::std::move(calls)), request_(::std::move(request)) {
    }

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>> start() {
        auto task = event_.get_task();
        ClientResources::Admission admission;
        try {
            admission = calls_->add(shared_from_this());
        } catch (...) {
            runtime_->release_handler(this);
            event_.set_exception(::std::current_exception());
            return task;
        }
        if (admission != ClientResources::Admission::kAccepted || runtime_->stopping()) {
            calls_->remove(this);
            runtime_->release_handler(this);
            const bool exhausted = admission == ClientResources::Admission::kExhausted;
            event_.set(::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>(
                ::tl::unexpected(as_failure<::rosa::Failure<::rosa::TransportError>>(TransportFailure(
                    exhausted ? ::rosa::TransportError::kResourceExhausted : ::rosa::TransportError::kCancelled,
                    exhausted ? 8 : 1, exhausted ? "client unary capacity exceeded" : "client closed")))));
            return task;
        }
        runtime_->configure_unary(context_);
        reader_ = stub_->AsyncEstop(&context_, request_, runtime_->client_queue());
        reader_->Finish(&response_, &status_, this);
        return task;
    }

    void cancel() noexcept override {
        context_.TryCancel();
    }

    void complete(bool ok) override {
        (void)ok;
        calls_->remove(this);
        runtime_->release_handler(this);
        try {
            if (status_.ok()) {
                auto decoded = decodeChassisEstopResponse(response_);
                if (decoded) {
                    event_.set(::std::move(*decoded));
                } else {
                    event_.set(::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>(
                        ::tl::unexpected(as_failure<::rosa::Failure<::rosa::TransportError>>(decoded.error()))));
                }
            } else {
                event_.set(::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>(
                    ::tl::unexpected(as_failure<::rosa::Failure<::rosa::TransportError>>(
                        map_transport_status(status_.error_code(), status_.error_message())))));
            }
        } catch (...) {
            event_.set_exception(::std::current_exception());
        }
    }

   private:
    ::std::shared_ptr<::rosa::hardware::grpc::Chassis::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    // The event that completes the task `start` handed out.
    ::async::event_task<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>> event_;
    ::std::shared_ptr<ClientResources> calls_;
    ::grpc::ClientContext context_;
    ::rosa::hardware::grpc::ChassisEstopRequest request_;
    ::rosa::hardware::grpc::ChassisEstopResponse response_;
    ::grpc::Status status_;
    ::std::unique_ptr<::grpc::ClientAsyncResponseReader<::rosa::hardware::grpc::ChassisEstopResponse>> reader_;
};

// One unary call.
//
// The Domain value is fulfilled from the call's own completion event, so
// the event is owned here rather than by the caller's stack.
class ChassisResetEstopCall final : public CompletionHandler {
   public:
    ChassisResetEstopCall(const ::std::shared_ptr<::rosa::hardware::grpc::Chassis::Stub>& stub,
                          const ::std::shared_ptr<RemoteRuntime>& runtime,
                          ::rosa::hardware::grpc::ChassisResetEstopRequest request,
                          ::std::shared_ptr<ClientResources> calls)
        : stub_(stub), runtime_(runtime), calls_(::std::move(calls)), request_(::std::move(request)) {
    }

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::hardware::ResetEstopError, ::rosa::TransportError>>>
    start() {
        auto task = event_.get_task();
        ClientResources::Admission admission;
        try {
            admission = calls_->add(shared_from_this());
        } catch (...) {
            runtime_->release_handler(this);
            event_.set_exception(::std::current_exception());
            return task;
        }
        if (admission != ClientResources::Admission::kAccepted || runtime_->stopping()) {
            calls_->remove(this);
            runtime_->release_handler(this);
            const bool exhausted = admission == ClientResources::Admission::kExhausted;
            event_.set(::tl::expected<void, ::rosa::Failure<::rosa::hardware::ResetEstopError, ::rosa::TransportError>>(
                ::tl::unexpected(as_failure<::rosa::Failure<::rosa::hardware::ResetEstopError, ::rosa::TransportError>>(
                    TransportFailure(
                        exhausted ? ::rosa::TransportError::kResourceExhausted : ::rosa::TransportError::kCancelled,
                        exhausted ? 8 : 1, exhausted ? "client unary capacity exceeded" : "client closed")))));
            return task;
        }
        runtime_->configure_unary(context_);
        reader_ = stub_->AsyncResetEstop(&context_, request_, runtime_->client_queue());
        reader_->Finish(&response_, &status_, this);
        return task;
    }

    void cancel() noexcept override {
        context_.TryCancel();
    }

    void complete(bool ok) override {
        (void)ok;
        calls_->remove(this);
        runtime_->release_handler(this);
        try {
            if (status_.ok()) {
                auto decoded = decodeChassisResetEstopResponse(response_);
                if (decoded) {
                    event_.set(::std::move(*decoded));
                } else {
                    event_.set(
                        ::tl::expected<void,
                                       ::rosa::Failure<::rosa::hardware::ResetEstopError, ::rosa::TransportError>>(
                            ::tl::unexpected(
                                as_failure<::rosa::Failure<::rosa::hardware::ResetEstopError, ::rosa::TransportError>>(
                                    decoded.error()))));
                }
            } else {
                event_.set(
                    ::tl::expected<void, ::rosa::Failure<::rosa::hardware::ResetEstopError, ::rosa::TransportError>>(
                        ::tl::unexpected(
                            as_failure<::rosa::Failure<::rosa::hardware::ResetEstopError, ::rosa::TransportError>>(
                                map_transport_status(status_.error_code(), status_.error_message())))));
            }
        } catch (...) {
            event_.set_exception(::std::current_exception());
        }
    }

   private:
    ::std::shared_ptr<::rosa::hardware::grpc::Chassis::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    // The event that completes the task `start` handed out.
    ::async::event_task<
        ::tl::expected<void, ::rosa::Failure<::rosa::hardware::ResetEstopError, ::rosa::TransportError>>>
        event_;
    ::std::shared_ptr<ClientResources> calls_;
    ::grpc::ClientContext context_;
    ::rosa::hardware::grpc::ChassisResetEstopRequest request_;
    ::rosa::hardware::grpc::ChassisResetEstopResponse response_;
    ::grpc::Status status_;
    ::std::unique_ptr<::grpc::ClientAsyncResponseReader<::rosa::hardware::grpc::ChassisResetEstopResponse>> reader_;
};

// One unary call.
//
// The Domain value is fulfilled from the call's own completion event, so
// the event is owned here rather than by the caller's stack.
class ChassisResetOdometryCall final : public CompletionHandler {
   public:
    ChassisResetOdometryCall(const ::std::shared_ptr<::rosa::hardware::grpc::Chassis::Stub>& stub,
                             const ::std::shared_ptr<RemoteRuntime>& runtime,
                             ::rosa::hardware::grpc::ChassisResetOdometryRequest request,
                             ::std::shared_ptr<ClientResources> calls)
        : stub_(stub), runtime_(runtime), calls_(::std::move(calls)), request_(::std::move(request)) {
    }

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::hardware::ResetOdometryError, ::rosa::TransportError>>>
    start() {
        auto task = event_.get_task();
        ClientResources::Admission admission;
        try {
            admission = calls_->add(shared_from_this());
        } catch (...) {
            runtime_->release_handler(this);
            event_.set_exception(::std::current_exception());
            return task;
        }
        if (admission != ClientResources::Admission::kAccepted || runtime_->stopping()) {
            calls_->remove(this);
            runtime_->release_handler(this);
            const bool exhausted = admission == ClientResources::Admission::kExhausted;
            event_.set(
                ::tl::expected<void, ::rosa::Failure<::rosa::hardware::ResetOdometryError, ::rosa::TransportError>>(
                    ::tl::unexpected(
                        as_failure<::rosa::Failure<::rosa::hardware::ResetOdometryError, ::rosa::TransportError>>(
                            TransportFailure(exhausted ? ::rosa::TransportError::kResourceExhausted
                                                       : ::rosa::TransportError::kCancelled,
                                             exhausted ? 8 : 1,
                                             exhausted ? "client unary capacity exceeded" : "client closed")))));
            return task;
        }
        runtime_->configure_unary(context_);
        reader_ = stub_->AsyncResetOdometry(&context_, request_, runtime_->client_queue());
        reader_->Finish(&response_, &status_, this);
        return task;
    }

    void cancel() noexcept override {
        context_.TryCancel();
    }

    void complete(bool ok) override {
        (void)ok;
        calls_->remove(this);
        runtime_->release_handler(this);
        try {
            if (status_.ok()) {
                auto decoded = decodeChassisResetOdometryResponse(response_);
                if (decoded) {
                    event_.set(::std::move(*decoded));
                } else {
                    event_.set(::tl::expected<
                               void, ::rosa::Failure<::rosa::hardware::ResetOdometryError, ::rosa::TransportError>>(
                        ::tl::unexpected(
                            as_failure<::rosa::Failure<::rosa::hardware::ResetOdometryError, ::rosa::TransportError>>(
                                decoded.error()))));
                }
            } else {
                event_.set(
                    ::tl::expected<void, ::rosa::Failure<::rosa::hardware::ResetOdometryError, ::rosa::TransportError>>(
                        ::tl::unexpected(
                            as_failure<::rosa::Failure<::rosa::hardware::ResetOdometryError, ::rosa::TransportError>>(
                                map_transport_status(status_.error_code(), status_.error_message())))));
            }
        } catch (...) {
            event_.set_exception(::std::current_exception());
        }
    }

   private:
    ::std::shared_ptr<::rosa::hardware::grpc::Chassis::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    // The event that completes the task `start` handed out.
    ::async::event_task<
        ::tl::expected<void, ::rosa::Failure<::rosa::hardware::ResetOdometryError, ::rosa::TransportError>>>
        event_;
    ::std::shared_ptr<ClientResources> calls_;
    ::grpc::ClientContext context_;
    ::rosa::hardware::grpc::ChassisResetOdometryRequest request_;
    ::rosa::hardware::grpc::ChassisResetOdometryResponse response_;
    ::grpc::Status status_;
    ::std::unique_ptr<::grpc::ClientAsyncResponseReader<::rosa::hardware::grpc::ChassisResetOdometryResponse>> reader_;
};

class ChassisObserveStatusStreamConnection;
class ChassisObserveOdometryStreamConnection;

// One capability of one proxy.
//
// The Domain handle is created once and outlives every connection made
// through it, so a subscriber that arrives after the previous stream
// ended is served by a new one.  The connection itself is opened by the
// first subscriber and cancelled by the last, which is what makes an
// unwatched capability cost nothing.
class ChassisObserveStatusStream final : public ::std::enable_shared_from_this<ChassisObserveStatusStream>,
                                         public ClientResource {
   public:
    using decltype_issue = ::rosa::Issue<::rosa::TransportError>;
    ChassisObserveStatusStream(const ::std::shared_ptr<::rosa::hardware::grpc::Chassis::Stub>& stub,
                               const ::std::shared_ptr<RemoteRuntime>& runtime,
                               const ::std::shared_ptr<ClientResources>& calls)
        : stub_(stub),
          runtime_(runtime),
          calls_(calls),
          request_(encodeChassisObserveStatusRequest(ChassisObserveStatusRequestArguments())) {
    }

    // A handle that goes away takes its stream with it: a connection left
    // open would outlive the Domain handle it was feeding, and the
    // operation that reads it would still be holding a subscriber that is
    // gone.
    ~ChassisObserveStatusStream() {
        stop();
    }

    // Installs the observer that opens and closes the connection.  It is a
    // separate step because it needs a shared pointer to this state, which
    // a constructor does not have.
    void attach() {
        sink_.onSessionSubscribers(
            [weak = ::std::weak_ptr<ChassisObserveStatusStream>(shared_from_this())](size_t count, uint64_t token) {
                if (auto self = weak.lock())
                    self->onSubscribers(count, token);
            });
        calls_->add_resource(shared_from_this());
    }

    // The handle keeps this state alive: a capability a method
    // returned has no other owner once the call that built it returned,
    // and a handle whose state died under it would be a handle that
    // silently stopped delivering.
    ::rosa::StateView<::rosa::hardware::ChassisStatus, ::rosa::Issue<::rosa::TransportError>> handle() {
        return sink_.view(shared_from_this());
    }

    // Ends the logical stream.  A subscriber that arrives afterwards is
    // served by a new connection, which is what makes a cancelled capability
    // recoverable.
    void close(uint64_t token) {
        if (isClosing())
            sink_.close();
        else
            sink_.finishSession(token);
    }

    bool isClosing() {
        return closed_.load() || calls_->closed() || runtime_->stopping();
    }
    void close() noexcept override;
    void transportFailure(const TransportFailure& failure, uint64_t token) {
        if (!isClosing())
            sink_.issue(as_failure<::rosa::Issue<::rosa::TransportError>>(failure), token);
    }
    // Reports that the view can no longer vouch for what it last
    // observed.  A view has no gap to report, so an observation the
    // transport lost is an issue: the snapshot that follows carries the
    // last value the view did confirm, or nothing when it confirmed none.
    void issue(const ::rosa::Issue<::rosa::TransportError>& issue, uint64_t token) {
        sink_.issue(issue, token);
    }

    void publish(::rosa::StateSnapshot<::rosa::hardware::ChassisStatus, ::rosa::Issue<::rosa::TransportError>> snapshot,
                 uint64_t token) {
        sink_.publish(::std::move(snapshot), token);
    }

    // Whether `connection` is still the one this handle is fed from.  A
    // frame that arrives for a replaced connection is dropped rather than
    // delivered to the subscribers of its successor.
    bool isCurrent(const ChassisObserveStatusStreamConnection* connection) {
        ::std::lock_guard<::std::mutex> lock(mutex_);
        return connection_.get() == connection;
    }

    // Drops the connection a completed or cancelled stream leaves behind.
    void finish(const ChassisObserveStatusStreamConnection* connection) {
        ::std::shared_ptr<void> retired;
        {
            ::std::lock_guard<::std::mutex> lock(mutex_);
            if (connection_.get() == connection)
                retired = ::std::move(connection_);
        }
        if (isClosing())
            sink_.close();
    }

    // Opens the connection on the first subscriber and cancels it on the
    // last.  The source reports the count outside its own lock, so a
    // connection opened here can publish without deadlocking against it.
    void onSubscribers(size_t count, uint64_t token) {
        if (isClosing()) {
            close();
            return;
        }
        if (count == 0)
            stop(token);
        else
            start(token);
    }

    // Declared here and defined after the connection: starting one requires
    // the complete type, and a connection cannot be complete before the
    // state it names.
    void start(uint64_t token);
    void stop(uint64_t token = 0);

   private:
    ::std::shared_ptr<::rosa::hardware::grpc::Chassis::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    ::std::shared_ptr<ClientResources> calls_;
    ::std::atomic<bool> closed_{false};
    ::rosa::hardware::grpc::ChassisObserveStatusRequest request_;
    ::rosa::detail::RemoteStateSource<::rosa::hardware::ChassisStatus, ::rosa::Issue<::rosa::TransportError>> sink_;
    ::std::mutex mutex_;
    ::std::shared_ptr<ChassisObserveStatusStreamConnection> connection_;
};

// One connection of one capability.
//
// It is registered with the runtime for as long as it is in flight, so a
// completion always finds it, and it only writes to the Domain handle
// while it is still the connection that handle is fed from.
class ChassisObserveStatusStreamConnection final
    : public CompletionHandler,
      public ::rosa::detail::RemoteDispatch<::rosa::hardware::grpc::ChassisObserveStatusNotification> {
   public:
    ChassisObserveStatusStreamConnection(const ::std::shared_ptr<ChassisObserveStatusStream>& owner,
                                         const ::std::shared_ptr<::rosa::hardware::grpc::Chassis::Stub>& stub,
                                         const ::std::shared_ptr<RemoteRuntime>& runtime,
                                         ::rosa::hardware::grpc::ChassisObserveStatusRequest request, uint64_t token)
        : ::rosa::detail::RemoteDispatch<::rosa::hardware::grpc::ChassisObserveStatusNotification>(false),
          owner_(owner),
          stub_(stub),
          runtime_(runtime),
          token_(token),
          request_(::std::move(request)) {
    }

    uint64_t token() const noexcept {
        return token_;
    }
    void start() {
        // Publish the reader before a completion can reach this handler.
        reader_ = stub_->PrepareAsyncObserveStatus(&context_, request_, runtime_->client_queue());
        reader_->StartCall(this);
    }

    // Aborts the call.  The read that is outstanding completes with a failure
    // and the operation finishes through the ordinary path, so a cancelled
    // stream still releases everything it holds.
    void cancel() noexcept override {
        context_.TryCancel();
    }

    void complete(bool ok) override {
        switch (phase_) {
        case Phase::kStarting:
            if (!ok) {
                phase_ = Phase::kConcluding;
                reader_->Finish(&status_, this);
                return;
            }
            phase_ = Phase::kReading;
            reader_->Read(&notification_, this);
            return;
        case Phase::kReading:
            if (!ok) {
                phase_ = Phase::kConcluding;
                reader_->Finish(&status_, this);
                return;
            }
            this->offer(::std::move(notification_));
            reader_->Read(&notification_, this);
            return;
        case Phase::kConcluding:
            this->finish();
            return;
        }
    }

   private:
    enum class Phase {
        kStarting,
        kReading,
        kConcluding
    };

    // Decodes one notification on the host callback executor.
    void deliver(::rosa::hardware::grpc::ChassisObserveStatusNotification notification) override {
        // A frame this side cannot represent is a lost frame, not the end of
        // the stream: the frames after it are still readable, so only the loss
        // is reported.
        auto owner = owner_.lock();
        if (!owner || !owner->isCurrent(this) || owner->isClosing())
            return;
        auto decoded = decodeChassisObserveStatusNotification(notification);
        if (!decoded) {
            owner->transportFailure(TransportFailure(::rosa::TransportError::kInternal, 0, "undecodable frame"),
                                    token_);
            return;
        }
        delivered_ = true;
        owner->publish(::std::move(*decoded), token_);
    }

    // Ends the logical stream.  A failure the transport reported is an issue
    // like any other, so the Domain reads why the stream ended rather than
    // only that it did.
    void schedule() noexcept override {
        auto self = ::std::static_pointer_cast<ChassisObserveStatusStreamConnection>(shared_from_this());
        runtime_->post_callbacks(::std::shared_ptr<::rosa::detail::CallbackTask>(self, self.get()));
    }
    void cancelTransport() noexcept override {
        context_.TryCancel();
    }
    void deliverGap() override {
    }
    void completeDispatch() noexcept override {
        runtime_->end_client_stream();
        runtime_->release_handler(this);
        auto owner = owner_.lock();
        if (owner && owner->isCurrent(this)) {
            ::rosa::detail::invokeCallback([&] {
                const auto failure = this->failure();
                if (!owner->isClosing() && failure != Failure::kNone) {
                    const bool exhausted = failure == Failure::kResourceExhausted;
                    owner->transportFailure(
                        TransportFailure(
                            exhausted ? ::rosa::TransportError::kResourceExhausted : ::rosa::TransportError::kInternal,
                            exhausted ? 8 : 13,
                            exhausted ? "remote delivery capacity exceeded" : "remote delivery failed"),
                        token_);
                } else if (!owner->isClosing() && !status_.ok()) {
                    owner->transportFailure(map_transport_status(status_.error_code(), status_.error_message()),
                                            token_);
                }
            });
            owner->close(token_);
            owner->finish(this);
        }
    }

    ::std::weak_ptr<ChassisObserveStatusStream> owner_;
    ::std::shared_ptr<::rosa::hardware::grpc::Chassis::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    Phase phase_ = Phase::kStarting;
    bool delivered_ = false;
    const uint64_t token_;
    ::grpc::ClientContext context_;
    ::rosa::hardware::grpc::ChassisObserveStatusRequest request_;
    ::rosa::hardware::grpc::ChassisObserveStatusNotification notification_;
    ::grpc::Status status_;
    ::std::unique_ptr<::grpc::ClientAsyncReader<::rosa::hardware::grpc::ChassisObserveStatusNotification>> reader_;
};

inline void ChassisObserveStatusStream::start(uint64_t token) {
    if (isClosing()) {
        close();
        return;
    }
    ::std::shared_ptr<ChassisObserveStatusStreamConnection> connection, retired;
    {
        ::std::lock_guard<::std::mutex> lock(mutex_);
        if (sink_.session() != token)
            return;
        if (connection_ && connection_->token() == token)
            return;
        retired = ::std::move(connection_);
        connection = ::std::make_shared<ChassisObserveStatusStreamConnection>(shared_from_this(), stub_, runtime_,
                                                                              request_, token);
        connection_ = connection;
    }
    if (retired)
        retired->cancel();
    if (isClosing()) {
        sink_.close();
        finish(connection.get());
        return;
    }
    if (!runtime_->begin_client_stream()) {
        transportFailure(TransportFailure(runtime_->stopping() ? ::rosa::TransportError::kCancelled
                                                               : ::rosa::TransportError::kResourceExhausted,
                                          runtime_->stopping() ? 1 : 8, "client stream admission rejected"),
                         token);
        close(token);
        finish(connection.get());
        return;
    }
    runtime_->retain_handler(connection);
    connection->start();
}

inline void ChassisObserveStatusStream::stop(uint64_t token) {
    ::std::shared_ptr<ChassisObserveStatusStreamConnection> retired;
    {
        ::std::lock_guard<::std::mutex> lock(mutex_);
        if (!connection_ || (token && connection_->token() != token))
            return;
        retired = ::std::move(connection_);
    }
    retired->cancel();
}

inline void ChassisObserveStatusStream::close() noexcept {
    closed_.store(true);
    ::std::shared_ptr<ChassisObserveStatusStreamConnection> active;
    {
        ::std::lock_guard<::std::mutex> lock(mutex_);
        active = connection_;
    }
    // Existing observations complete on the callback executor after cancellation.
    if (active)
        active->cancel();
    else
        sink_.close();
}

// One capability of one proxy.
//
// The Domain handle is created once and outlives every connection made
// through it, so a subscriber that arrives after the previous stream
// ended is served by a new one.  The connection itself is opened by the
// first subscriber and cancelled by the last, which is what makes an
// unwatched capability cost nothing.
class ChassisObserveOdometryStream final : public ::std::enable_shared_from_this<ChassisObserveOdometryStream>,
                                           public ClientResource {
   public:
    using decltype_issue = ::rosa::Issue<::rosa::TransportError>;
    ChassisObserveOdometryStream(const ::std::shared_ptr<::rosa::hardware::grpc::Chassis::Stub>& stub,
                                 const ::std::shared_ptr<RemoteRuntime>& runtime,
                                 const ::std::shared_ptr<ClientResources>& calls)
        : stub_(stub),
          runtime_(runtime),
          calls_(calls),
          request_(encodeChassisObserveOdometryRequest(ChassisObserveOdometryRequestArguments())) {
    }

    // A handle that goes away takes its stream with it: a connection left
    // open would outlive the Domain handle it was feeding, and the
    // operation that reads it would still be holding a subscriber that is
    // gone.
    ~ChassisObserveOdometryStream() {
        stop();
    }

    // Installs the observer that opens and closes the connection.  It is a
    // separate step because it needs a shared pointer to this state, which
    // a constructor does not have.
    void attach() {
        sink_.onSessionSubscribers(
            [weak = ::std::weak_ptr<ChassisObserveOdometryStream>(shared_from_this())](size_t count, uint64_t token) {
                if (auto self = weak.lock())
                    self->onSubscribers(count, token);
            });
        calls_->add_resource(shared_from_this());
    }

    // The handle keeps this state alive: a capability a method
    // returned has no other owner once the call that built it returned,
    // and a handle whose state died under it would be a handle that
    // silently stopped delivering.
    ::rosa::StateView<::rosa::hardware::Odometry, ::rosa::Issue<::rosa::TransportError>> handle() {
        return sink_.view(shared_from_this());
    }

    // Ends the logical stream.  A subscriber that arrives afterwards is
    // served by a new connection, which is what makes a cancelled capability
    // recoverable.
    void close(uint64_t token) {
        if (isClosing())
            sink_.close();
        else
            sink_.finishSession(token);
    }

    bool isClosing() {
        return closed_.load() || calls_->closed() || runtime_->stopping();
    }
    void close() noexcept override;
    void transportFailure(const TransportFailure& failure, uint64_t token) {
        if (!isClosing())
            sink_.issue(as_failure<::rosa::Issue<::rosa::TransportError>>(failure), token);
    }
    // Reports that the view can no longer vouch for what it last
    // observed.  A view has no gap to report, so an observation the
    // transport lost is an issue: the snapshot that follows carries the
    // last value the view did confirm, or nothing when it confirmed none.
    void issue(const ::rosa::Issue<::rosa::TransportError>& issue, uint64_t token) {
        sink_.issue(issue, token);
    }

    void publish(::rosa::StateSnapshot<::rosa::hardware::Odometry, ::rosa::Issue<::rosa::TransportError>> snapshot,
                 uint64_t token) {
        sink_.publish(::std::move(snapshot), token);
    }

    // Whether `connection` is still the one this handle is fed from.  A
    // frame that arrives for a replaced connection is dropped rather than
    // delivered to the subscribers of its successor.
    bool isCurrent(const ChassisObserveOdometryStreamConnection* connection) {
        ::std::lock_guard<::std::mutex> lock(mutex_);
        return connection_.get() == connection;
    }

    // Drops the connection a completed or cancelled stream leaves behind.
    void finish(const ChassisObserveOdometryStreamConnection* connection) {
        ::std::shared_ptr<void> retired;
        {
            ::std::lock_guard<::std::mutex> lock(mutex_);
            if (connection_.get() == connection)
                retired = ::std::move(connection_);
        }
        if (isClosing())
            sink_.close();
    }

    // Opens the connection on the first subscriber and cancels it on the
    // last.  The source reports the count outside its own lock, so a
    // connection opened here can publish without deadlocking against it.
    void onSubscribers(size_t count, uint64_t token) {
        if (isClosing()) {
            close();
            return;
        }
        if (count == 0)
            stop(token);
        else
            start(token);
    }

    // Declared here and defined after the connection: starting one requires
    // the complete type, and a connection cannot be complete before the
    // state it names.
    void start(uint64_t token);
    void stop(uint64_t token = 0);

   private:
    ::std::shared_ptr<::rosa::hardware::grpc::Chassis::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    ::std::shared_ptr<ClientResources> calls_;
    ::std::atomic<bool> closed_{false};
    ::rosa::hardware::grpc::ChassisObserveOdometryRequest request_;
    ::rosa::detail::RemoteStateSource<::rosa::hardware::Odometry, ::rosa::Issue<::rosa::TransportError>> sink_;
    ::std::mutex mutex_;
    ::std::shared_ptr<ChassisObserveOdometryStreamConnection> connection_;
};

// One connection of one capability.
//
// It is registered with the runtime for as long as it is in flight, so a
// completion always finds it, and it only writes to the Domain handle
// while it is still the connection that handle is fed from.
class ChassisObserveOdometryStreamConnection final
    : public CompletionHandler,
      public ::rosa::detail::RemoteDispatch<::rosa::hardware::grpc::ChassisObserveOdometryNotification> {
   public:
    ChassisObserveOdometryStreamConnection(const ::std::shared_ptr<ChassisObserveOdometryStream>& owner,
                                           const ::std::shared_ptr<::rosa::hardware::grpc::Chassis::Stub>& stub,
                                           const ::std::shared_ptr<RemoteRuntime>& runtime,
                                           ::rosa::hardware::grpc::ChassisObserveOdometryRequest request,
                                           uint64_t token)
        : ::rosa::detail::RemoteDispatch<::rosa::hardware::grpc::ChassisObserveOdometryNotification>(false),
          owner_(owner),
          stub_(stub),
          runtime_(runtime),
          token_(token),
          request_(::std::move(request)) {
    }

    uint64_t token() const noexcept {
        return token_;
    }
    void start() {
        // Publish the reader before a completion can reach this handler.
        reader_ = stub_->PrepareAsyncObserveOdometry(&context_, request_, runtime_->client_queue());
        reader_->StartCall(this);
    }

    // Aborts the call.  The read that is outstanding completes with a failure
    // and the operation finishes through the ordinary path, so a cancelled
    // stream still releases everything it holds.
    void cancel() noexcept override {
        context_.TryCancel();
    }

    void complete(bool ok) override {
        switch (phase_) {
        case Phase::kStarting:
            if (!ok) {
                phase_ = Phase::kConcluding;
                reader_->Finish(&status_, this);
                return;
            }
            phase_ = Phase::kReading;
            reader_->Read(&notification_, this);
            return;
        case Phase::kReading:
            if (!ok) {
                phase_ = Phase::kConcluding;
                reader_->Finish(&status_, this);
                return;
            }
            this->offer(::std::move(notification_));
            reader_->Read(&notification_, this);
            return;
        case Phase::kConcluding:
            this->finish();
            return;
        }
    }

   private:
    enum class Phase {
        kStarting,
        kReading,
        kConcluding
    };

    // Decodes one notification on the host callback executor.
    void deliver(::rosa::hardware::grpc::ChassisObserveOdometryNotification notification) override {
        // A frame this side cannot represent is a lost frame, not the end of
        // the stream: the frames after it are still readable, so only the loss
        // is reported.
        auto owner = owner_.lock();
        if (!owner || !owner->isCurrent(this) || owner->isClosing())
            return;
        auto decoded = decodeChassisObserveOdometryNotification(notification);
        if (!decoded) {
            owner->transportFailure(TransportFailure(::rosa::TransportError::kInternal, 0, "undecodable frame"),
                                    token_);
            return;
        }
        delivered_ = true;
        owner->publish(::std::move(*decoded), token_);
    }

    // Ends the logical stream.  A failure the transport reported is an issue
    // like any other, so the Domain reads why the stream ended rather than
    // only that it did.
    void schedule() noexcept override {
        auto self = ::std::static_pointer_cast<ChassisObserveOdometryStreamConnection>(shared_from_this());
        runtime_->post_callbacks(::std::shared_ptr<::rosa::detail::CallbackTask>(self, self.get()));
    }
    void cancelTransport() noexcept override {
        context_.TryCancel();
    }
    void deliverGap() override {
    }
    void completeDispatch() noexcept override {
        runtime_->end_client_stream();
        runtime_->release_handler(this);
        auto owner = owner_.lock();
        if (owner && owner->isCurrent(this)) {
            ::rosa::detail::invokeCallback([&] {
                const auto failure = this->failure();
                if (!owner->isClosing() && failure != Failure::kNone) {
                    const bool exhausted = failure == Failure::kResourceExhausted;
                    owner->transportFailure(
                        TransportFailure(
                            exhausted ? ::rosa::TransportError::kResourceExhausted : ::rosa::TransportError::kInternal,
                            exhausted ? 8 : 13,
                            exhausted ? "remote delivery capacity exceeded" : "remote delivery failed"),
                        token_);
                } else if (!owner->isClosing() && !status_.ok()) {
                    owner->transportFailure(map_transport_status(status_.error_code(), status_.error_message()),
                                            token_);
                }
            });
            owner->close(token_);
            owner->finish(this);
        }
    }

    ::std::weak_ptr<ChassisObserveOdometryStream> owner_;
    ::std::shared_ptr<::rosa::hardware::grpc::Chassis::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    Phase phase_ = Phase::kStarting;
    bool delivered_ = false;
    const uint64_t token_;
    ::grpc::ClientContext context_;
    ::rosa::hardware::grpc::ChassisObserveOdometryRequest request_;
    ::rosa::hardware::grpc::ChassisObserveOdometryNotification notification_;
    ::grpc::Status status_;
    ::std::unique_ptr<::grpc::ClientAsyncReader<::rosa::hardware::grpc::ChassisObserveOdometryNotification>> reader_;
};

inline void ChassisObserveOdometryStream::start(uint64_t token) {
    if (isClosing()) {
        close();
        return;
    }
    ::std::shared_ptr<ChassisObserveOdometryStreamConnection> connection, retired;
    {
        ::std::lock_guard<::std::mutex> lock(mutex_);
        if (sink_.session() != token)
            return;
        if (connection_ && connection_->token() == token)
            return;
        retired = ::std::move(connection_);
        connection = ::std::make_shared<ChassisObserveOdometryStreamConnection>(shared_from_this(), stub_, runtime_,
                                                                                request_, token);
        connection_ = connection;
    }
    if (retired)
        retired->cancel();
    if (isClosing()) {
        sink_.close();
        finish(connection.get());
        return;
    }
    if (!runtime_->begin_client_stream()) {
        transportFailure(TransportFailure(runtime_->stopping() ? ::rosa::TransportError::kCancelled
                                                               : ::rosa::TransportError::kResourceExhausted,
                                          runtime_->stopping() ? 1 : 8, "client stream admission rejected"),
                         token);
        close(token);
        finish(connection.get());
        return;
    }
    runtime_->retain_handler(connection);
    connection->start();
}

inline void ChassisObserveOdometryStream::stop(uint64_t token) {
    ::std::shared_ptr<ChassisObserveOdometryStreamConnection> retired;
    {
        ::std::lock_guard<::std::mutex> lock(mutex_);
        if (!connection_ || (token && connection_->token() != token))
            return;
        retired = ::std::move(connection_);
    }
    retired->cancel();
}

inline void ChassisObserveOdometryStream::close() noexcept {
    closed_.store(true);
    ::std::shared_ptr<ChassisObserveOdometryStreamConnection> active;
    {
        ::std::lock_guard<::std::mutex> lock(mutex_);
        active = connection_;
    }
    // Existing observations complete on the callback executor after cancellation.
    if (active)
        active->cancel();
    else
        sink_.close();
}

} // namespace

// Everything one proxy owns: the connection it was given, the stub built
// from it, the runtime its completions arrive on, and one shared state per
// capability.  Capability members are prefixed so that a capability cannot
// be named into a collision with the three fixed ones.
struct ChassisGrpcProxy::Impl final {
    Impl(::std::shared_ptr<::grpc::Channel> channel, ::std::shared_ptr<RemoteRuntime> runtime,
         ::std::shared_ptr<ClientResources> calls)
        : channel_(::std::move(channel)),
          stub_(::rosa::hardware::grpc::Chassis::NewStub(channel_)),
          runtime_(::std::move(runtime)),
          calls_(::std::move(calls)) {
    }

    ::std::shared_ptr<::grpc::Channel> channel_;
    ::std::shared_ptr<::rosa::hardware::grpc::Chassis::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    ::std::shared_ptr<ClientResources> calls_;
};

ChassisGrpcProxy::ChassisGrpcProxy(::std::shared_ptr<::grpc::Channel> channel, ::std::shared_ptr<RemoteRuntime> runtime)
    : ChassisGrpcProxy(channel, runtime, ::std::make_shared<ClientResources>(runtime->max_client_unary())) {
}

ChassisGrpcProxy::ChassisGrpcProxy(::std::shared_ptr<::grpc::Channel> channel, ::std::shared_ptr<RemoteRuntime> runtime,
                                   ::std::shared_ptr<ClientResources> calls)
    : impl_(::std::make_unique<Impl>(::std::move(channel), ::std::move(runtime), ::std::move(calls))) {
    if (impl_->runtime_->client_queue() == nullptr) {
        throw ::std::invalid_argument("a proxy needs a runtime with a client completion queue");
    }
}

// The capabilities are owned by the shared states this drops, and each of
// those cancels its own connection on the way out.
ChassisGrpcProxy::~ChassisGrpcProxy() {
    impl_->calls_->close_unary();
}

::async::task<::tl::expected<::rosa::hardware::ChassisDeviceInfo, ::rosa::Failure<::rosa::TransportError>>>
ChassisGrpcProxy::getDeviceInfo() {
    const ChassisGetDeviceInfoRequestArguments arguments;
    auto call = ::std::make_shared<ChassisGetDeviceInfoCall>(
        impl_->stub_, impl_->runtime_, encodeChassisGetDeviceInfoRequest(arguments), impl_->calls_);
    impl_->runtime_->retain_handler(call);
    return call->start();
}

::async::task<::tl::expected<void, ::rosa::Failure<::rosa::hardware::DriveError, ::rosa::TransportError>>>
ChassisGrpcProxy::drive(::rosa::hardware::ChassisVelocity velocity,
                        ::tl::optional<::std::chrono::duration<int64_t, ::std::nano>> watchdogTimeout) {
    ChassisDriveRequestArguments arguments;
    arguments.velocity = velocity;
    arguments.watchdogTimeout = watchdogTimeout;
    auto call = ::std::make_shared<ChassisDriveCall>(impl_->stub_, impl_->runtime_,
                                                     encodeChassisDriveRequest(arguments), impl_->calls_);
    impl_->runtime_->retain_handler(call);
    return call->start();
}

::async::task<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>> ChassisGrpcProxy::stop() {
    const ChassisStopRequestArguments arguments;
    auto call = ::std::make_shared<ChassisStopCall>(impl_->stub_, impl_->runtime_, encodeChassisStopRequest(arguments),
                                                    impl_->calls_);
    impl_->runtime_->retain_handler(call);
    return call->start();
}

::async::task<::tl::expected<void, ::rosa::Failure<::rosa::hardware::FreeDriveError, ::rosa::TransportError>>>
ChassisGrpcProxy::enterFreeDrive() {
    const ChassisEnterFreeDriveRequestArguments arguments;
    auto call = ::std::make_shared<ChassisEnterFreeDriveCall>(
        impl_->stub_, impl_->runtime_, encodeChassisEnterFreeDriveRequest(arguments), impl_->calls_);
    impl_->runtime_->retain_handler(call);
    return call->start();
}

::async::task<::tl::expected<void, ::rosa::Failure<::rosa::hardware::ParkError, ::rosa::TransportError>>>
ChassisGrpcProxy::park() {
    const ChassisParkRequestArguments arguments;
    auto call = ::std::make_shared<ChassisParkCall>(impl_->stub_, impl_->runtime_, encodeChassisParkRequest(arguments),
                                                    impl_->calls_);
    impl_->runtime_->retain_handler(call);
    return call->start();
}

::async::task<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>> ChassisGrpcProxy::estop() {
    const ChassisEstopRequestArguments arguments;
    auto call = ::std::make_shared<ChassisEstopCall>(impl_->stub_, impl_->runtime_,
                                                     encodeChassisEstopRequest(arguments), impl_->calls_);
    impl_->runtime_->retain_handler(call);
    return call->start();
}

::async::task<::tl::expected<void, ::rosa::Failure<::rosa::hardware::ResetEstopError, ::rosa::TransportError>>>
ChassisGrpcProxy::resetEstop() {
    const ChassisResetEstopRequestArguments arguments;
    auto call = ::std::make_shared<ChassisResetEstopCall>(impl_->stub_, impl_->runtime_,
                                                          encodeChassisResetEstopRequest(arguments), impl_->calls_);
    impl_->runtime_->retain_handler(call);
    return call->start();
}

::async::task<::tl::expected<void, ::rosa::Failure<::rosa::hardware::ResetOdometryError, ::rosa::TransportError>>>
ChassisGrpcProxy::resetOdometry(::tl::optional<::rosa::geometry::Pose> newPose) {
    ChassisResetOdometryRequestArguments arguments;
    arguments.newPose = newPose;
    auto call = ::std::make_shared<ChassisResetOdometryCall>(
        impl_->stub_, impl_->runtime_, encodeChassisResetOdometryRequest(arguments), impl_->calls_);
    impl_->runtime_->retain_handler(call);
    return call->start();
}

::rosa::StateView<::rosa::hardware::ChassisStatus, ::rosa::Issue<::rosa::TransportError>>
ChassisGrpcProxy::observeStatus() {
    auto state = ::std::make_shared<ChassisObserveStatusStream>(impl_->stub_, impl_->runtime_, impl_->calls_);
    state->attach();
    return state->handle();
}

::rosa::StateView<::rosa::hardware::Odometry, ::rosa::Issue<::rosa::TransportError>>
ChassisGrpcProxy::observeOdometry() {
    auto state = ::std::make_shared<ChassisObserveOdometryStream>(impl_->stub_, impl_->runtime_, impl_->calls_);
    state->attach();
    return state->handle();
}
} // namespace rosa::hardware::detail
