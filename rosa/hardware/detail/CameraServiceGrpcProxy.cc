// ts2x-generated: DO NOT EDIT.
#include "rosa/hardware/detail/CameraServiceGrpcProxy.h"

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
class CameraServiceListCamerasCall final : public CompletionHandler {
   public:
    CameraServiceListCamerasCall(const ::std::shared_ptr<::rosa::hardware::grpc::CameraService::Stub>& stub,
                                 const ::std::shared_ptr<RemoteRuntime>& runtime,
                                 ::rosa::hardware::grpc::CameraServiceListCamerasRequest request,
                                 ::std::shared_ptr<ClientResources> calls)
        : stub_(stub), runtime_(runtime), calls_(::std::move(calls)), request_(::std::move(request)) {
    }

    ::async::task<
        ::tl::expected<::std::vector<::rosa::hardware::CameraDeviceInfo>, ::rosa::Failure<::rosa::TransportError>>>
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
            event_.set(::tl::expected<::std::vector<::rosa::hardware::CameraDeviceInfo>,
                                      ::rosa::Failure<::rosa::TransportError>>(
                ::tl::unexpected(as_failure<::rosa::Failure<::rosa::TransportError>>(TransportFailure(
                    exhausted ? ::rosa::TransportError::kResourceExhausted : ::rosa::TransportError::kCancelled,
                    exhausted ? 8 : 1, exhausted ? "client unary capacity exceeded" : "client closed")))));
            return task;
        }
        runtime_->configure_unary(context_);
        reader_ = stub_->AsyncListCameras(&context_, request_, runtime_->client_queue());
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
                auto decoded = decodeCameraServiceListCamerasResponse(response_);
                if (decoded) {
                    event_.set(::std::move(*decoded));
                } else {
                    event_.set(::tl::expected<::std::vector<::rosa::hardware::CameraDeviceInfo>,
                                              ::rosa::Failure<::rosa::TransportError>>(
                        ::tl::unexpected(as_failure<::rosa::Failure<::rosa::TransportError>>(decoded.error()))));
                }
            } else {
                event_.set(::tl::expected<::std::vector<::rosa::hardware::CameraDeviceInfo>,
                                          ::rosa::Failure<::rosa::TransportError>>(
                    ::tl::unexpected(as_failure<::rosa::Failure<::rosa::TransportError>>(
                        map_transport_status(status_.error_code(), status_.error_message())))));
            }
        } catch (...) {
            event_.set_exception(::std::current_exception());
        }
    }

   private:
    ::std::shared_ptr<::rosa::hardware::grpc::CameraService::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    // The event that completes the task `start` handed out.
    ::async::event_task<
        ::tl::expected<::std::vector<::rosa::hardware::CameraDeviceInfo>, ::rosa::Failure<::rosa::TransportError>>>
        event_;
    ::std::shared_ptr<ClientResources> calls_;
    ::grpc::ClientContext context_;
    ::rosa::hardware::grpc::CameraServiceListCamerasRequest request_;
    ::rosa::hardware::grpc::CameraServiceListCamerasResponse response_;
    ::grpc::Status status_;
    ::std::unique_ptr<::grpc::ClientAsyncResponseReader<::rosa::hardware::grpc::CameraServiceListCamerasResponse>>
        reader_;
};

// One unary call.
//
// The Domain value is fulfilled from the call's own completion event, so
// the event is owned here rather than by the caller's stack.
class CameraServiceListCameraIdsCall final : public CompletionHandler {
   public:
    CameraServiceListCameraIdsCall(const ::std::shared_ptr<::rosa::hardware::grpc::CameraService::Stub>& stub,
                                   const ::std::shared_ptr<RemoteRuntime>& runtime,
                                   ::rosa::hardware::grpc::CameraServiceListCameraIdsRequest request,
                                   ::std::shared_ptr<ClientResources> calls)
        : stub_(stub), runtime_(runtime), calls_(::std::move(calls)), request_(::std::move(request)) {
    }

    ::async::task<::tl::expected<::std::vector<::std::string>, ::rosa::Failure<::rosa::TransportError>>> start() {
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
            event_.set(::tl::expected<::std::vector<::std::string>, ::rosa::Failure<::rosa::TransportError>>(
                ::tl::unexpected(as_failure<::rosa::Failure<::rosa::TransportError>>(TransportFailure(
                    exhausted ? ::rosa::TransportError::kResourceExhausted : ::rosa::TransportError::kCancelled,
                    exhausted ? 8 : 1, exhausted ? "client unary capacity exceeded" : "client closed")))));
            return task;
        }
        runtime_->configure_unary(context_);
        reader_ = stub_->AsyncListCameraIds(&context_, request_, runtime_->client_queue());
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
                auto decoded = decodeCameraServiceListCameraIdsResponse(response_);
                if (decoded) {
                    event_.set(::std::move(*decoded));
                } else {
                    event_.set(::tl::expected<::std::vector<::std::string>, ::rosa::Failure<::rosa::TransportError>>(
                        ::tl::unexpected(as_failure<::rosa::Failure<::rosa::TransportError>>(decoded.error()))));
                }
            } else {
                event_.set(::tl::expected<::std::vector<::std::string>, ::rosa::Failure<::rosa::TransportError>>(
                    ::tl::unexpected(as_failure<::rosa::Failure<::rosa::TransportError>>(
                        map_transport_status(status_.error_code(), status_.error_message())))));
            }
        } catch (...) {
            event_.set_exception(::std::current_exception());
        }
    }

   private:
    ::std::shared_ptr<::rosa::hardware::grpc::CameraService::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    // The event that completes the task `start` handed out.
    ::async::event_task<::tl::expected<::std::vector<::std::string>, ::rosa::Failure<::rosa::TransportError>>> event_;
    ::std::shared_ptr<ClientResources> calls_;
    ::grpc::ClientContext context_;
    ::rosa::hardware::grpc::CameraServiceListCameraIdsRequest request_;
    ::rosa::hardware::grpc::CameraServiceListCameraIdsResponse response_;
    ::grpc::Status status_;
    ::std::unique_ptr<::grpc::ClientAsyncResponseReader<::rosa::hardware::grpc::CameraServiceListCameraIdsResponse>>
        reader_;
};

// One unary call.
//
// The Domain value is fulfilled from the call's own completion event, so
// the event is owned here rather than by the caller's stack.
class CameraServiceGetDeviceInfoCall final : public CompletionHandler {
   public:
    CameraServiceGetDeviceInfoCall(const ::std::shared_ptr<::rosa::hardware::grpc::CameraService::Stub>& stub,
                                   const ::std::shared_ptr<RemoteRuntime>& runtime,
                                   ::rosa::hardware::grpc::CameraServiceGetDeviceInfoRequest request,
                                   ::std::shared_ptr<ClientResources> calls)
        : stub_(stub), runtime_(runtime), calls_(::std::move(calls)), request_(::std::move(request)) {
    }

    ::async::task<
        ::tl::expected<::tl::optional<::rosa::hardware::CameraDeviceInfo>, ::rosa::Failure<::rosa::TransportError>>>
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
            event_.set(::tl::expected<::tl::optional<::rosa::hardware::CameraDeviceInfo>,
                                      ::rosa::Failure<::rosa::TransportError>>(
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
                auto decoded = decodeCameraServiceGetDeviceInfoResponse(response_);
                if (decoded) {
                    event_.set(::std::move(*decoded));
                } else {
                    event_.set(::tl::expected<::tl::optional<::rosa::hardware::CameraDeviceInfo>,
                                              ::rosa::Failure<::rosa::TransportError>>(
                        ::tl::unexpected(as_failure<::rosa::Failure<::rosa::TransportError>>(decoded.error()))));
                }
            } else {
                event_.set(::tl::expected<::tl::optional<::rosa::hardware::CameraDeviceInfo>,
                                          ::rosa::Failure<::rosa::TransportError>>(
                    ::tl::unexpected(as_failure<::rosa::Failure<::rosa::TransportError>>(
                        map_transport_status(status_.error_code(), status_.error_message())))));
            }
        } catch (...) {
            event_.set_exception(::std::current_exception());
        }
    }

   private:
    ::std::shared_ptr<::rosa::hardware::grpc::CameraService::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    // The event that completes the task `start` handed out.
    ::async::event_task<
        ::tl::expected<::tl::optional<::rosa::hardware::CameraDeviceInfo>, ::rosa::Failure<::rosa::TransportError>>>
        event_;
    ::std::shared_ptr<ClientResources> calls_;
    ::grpc::ClientContext context_;
    ::rosa::hardware::grpc::CameraServiceGetDeviceInfoRequest request_;
    ::rosa::hardware::grpc::CameraServiceGetDeviceInfoResponse response_;
    ::grpc::Status status_;
    ::std::unique_ptr<::grpc::ClientAsyncResponseReader<::rosa::hardware::grpc::CameraServiceGetDeviceInfoResponse>>
        reader_;
};

// One unary call.
//
// The Domain value is fulfilled from the call's own completion event, so
// the event is owned here rather than by the caller's stack.
class CameraServiceOpenCall final : public CompletionHandler {
   public:
    CameraServiceOpenCall(const ::std::shared_ptr<::rosa::hardware::grpc::CameraService::Stub>& stub,
                          const ::std::shared_ptr<RemoteRuntime>& runtime,
                          ::rosa::hardware::grpc::CameraServiceOpenRequest request,
                          ::std::shared_ptr<ClientResources> calls)
        : stub_(stub), runtime_(runtime), calls_(::std::move(calls)), request_(::std::move(request)) {
    }

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::hardware::CameraControlError, ::rosa::TransportError>>>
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
                ::tl::expected<void, ::rosa::Failure<::rosa::hardware::CameraControlError, ::rosa::TransportError>>(
                    ::tl::unexpected(
                        as_failure<::rosa::Failure<::rosa::hardware::CameraControlError, ::rosa::TransportError>>(
                            TransportFailure(exhausted ? ::rosa::TransportError::kResourceExhausted
                                                       : ::rosa::TransportError::kCancelled,
                                             exhausted ? 8 : 1,
                                             exhausted ? "client unary capacity exceeded" : "client closed")))));
            return task;
        }
        runtime_->configure_unary(context_);
        reader_ = stub_->AsyncOpen(&context_, request_, runtime_->client_queue());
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
                auto decoded = decodeCameraServiceOpenResponse(response_);
                if (decoded) {
                    event_.set(::std::move(*decoded));
                } else {
                    event_.set(::tl::expected<
                               void, ::rosa::Failure<::rosa::hardware::CameraControlError, ::rosa::TransportError>>(
                        ::tl::unexpected(
                            as_failure<::rosa::Failure<::rosa::hardware::CameraControlError, ::rosa::TransportError>>(
                                decoded.error()))));
                }
            } else {
                event_.set(
                    ::tl::expected<void, ::rosa::Failure<::rosa::hardware::CameraControlError, ::rosa::TransportError>>(
                        ::tl::unexpected(
                            as_failure<::rosa::Failure<::rosa::hardware::CameraControlError, ::rosa::TransportError>>(
                                map_transport_status(status_.error_code(), status_.error_message())))));
            }
        } catch (...) {
            event_.set_exception(::std::current_exception());
        }
    }

   private:
    ::std::shared_ptr<::rosa::hardware::grpc::CameraService::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    // The event that completes the task `start` handed out.
    ::async::event_task<
        ::tl::expected<void, ::rosa::Failure<::rosa::hardware::CameraControlError, ::rosa::TransportError>>>
        event_;
    ::std::shared_ptr<ClientResources> calls_;
    ::grpc::ClientContext context_;
    ::rosa::hardware::grpc::CameraServiceOpenRequest request_;
    ::rosa::hardware::grpc::CameraServiceOpenResponse response_;
    ::grpc::Status status_;
    ::std::unique_ptr<::grpc::ClientAsyncResponseReader<::rosa::hardware::grpc::CameraServiceOpenResponse>> reader_;
};

// One unary call.
//
// The Domain value is fulfilled from the call's own completion event, so
// the event is owned here rather than by the caller's stack.
class CameraServiceCloseCall final : public CompletionHandler {
   public:
    CameraServiceCloseCall(const ::std::shared_ptr<::rosa::hardware::grpc::CameraService::Stub>& stub,
                           const ::std::shared_ptr<RemoteRuntime>& runtime,
                           ::rosa::hardware::grpc::CameraServiceCloseRequest request,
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
        reader_ = stub_->AsyncClose(&context_, request_, runtime_->client_queue());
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
                auto decoded = decodeCameraServiceCloseResponse(response_);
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
    ::std::shared_ptr<::rosa::hardware::grpc::CameraService::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    // The event that completes the task `start` handed out.
    ::async::event_task<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>> event_;
    ::std::shared_ptr<ClientResources> calls_;
    ::grpc::ClientContext context_;
    ::rosa::hardware::grpc::CameraServiceCloseRequest request_;
    ::rosa::hardware::grpc::CameraServiceCloseResponse response_;
    ::grpc::Status status_;
    ::std::unique_ptr<::grpc::ClientAsyncResponseReader<::rosa::hardware::grpc::CameraServiceCloseResponse>> reader_;
};

// One unary call.
//
// The Domain value is fulfilled from the call's own completion event, so
// the event is owned here rather than by the caller's stack.
class CameraServiceStartStreamsCall final : public CompletionHandler {
   public:
    CameraServiceStartStreamsCall(const ::std::shared_ptr<::rosa::hardware::grpc::CameraService::Stub>& stub,
                                  const ::std::shared_ptr<RemoteRuntime>& runtime,
                                  ::rosa::hardware::grpc::CameraServiceStartStreamsRequest request,
                                  ::std::shared_ptr<ClientResources> calls)
        : stub_(stub), runtime_(runtime), calls_(::std::move(calls)), request_(::std::move(request)) {
    }

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::hardware::StreamControlError, ::rosa::TransportError>>>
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
                ::tl::expected<void, ::rosa::Failure<::rosa::hardware::StreamControlError, ::rosa::TransportError>>(
                    ::tl::unexpected(
                        as_failure<::rosa::Failure<::rosa::hardware::StreamControlError, ::rosa::TransportError>>(
                            TransportFailure(exhausted ? ::rosa::TransportError::kResourceExhausted
                                                       : ::rosa::TransportError::kCancelled,
                                             exhausted ? 8 : 1,
                                             exhausted ? "client unary capacity exceeded" : "client closed")))));
            return task;
        }
        runtime_->configure_unary(context_);
        reader_ = stub_->AsyncStartStreams(&context_, request_, runtime_->client_queue());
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
                auto decoded = decodeCameraServiceStartStreamsResponse(response_);
                if (decoded) {
                    event_.set(::std::move(*decoded));
                } else {
                    event_.set(::tl::expected<
                               void, ::rosa::Failure<::rosa::hardware::StreamControlError, ::rosa::TransportError>>(
                        ::tl::unexpected(
                            as_failure<::rosa::Failure<::rosa::hardware::StreamControlError, ::rosa::TransportError>>(
                                decoded.error()))));
                }
            } else {
                event_.set(
                    ::tl::expected<void, ::rosa::Failure<::rosa::hardware::StreamControlError, ::rosa::TransportError>>(
                        ::tl::unexpected(
                            as_failure<::rosa::Failure<::rosa::hardware::StreamControlError, ::rosa::TransportError>>(
                                map_transport_status(status_.error_code(), status_.error_message())))));
            }
        } catch (...) {
            event_.set_exception(::std::current_exception());
        }
    }

   private:
    ::std::shared_ptr<::rosa::hardware::grpc::CameraService::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    // The event that completes the task `start` handed out.
    ::async::event_task<
        ::tl::expected<void, ::rosa::Failure<::rosa::hardware::StreamControlError, ::rosa::TransportError>>>
        event_;
    ::std::shared_ptr<ClientResources> calls_;
    ::grpc::ClientContext context_;
    ::rosa::hardware::grpc::CameraServiceStartStreamsRequest request_;
    ::rosa::hardware::grpc::CameraServiceStartStreamsResponse response_;
    ::grpc::Status status_;
    ::std::unique_ptr<::grpc::ClientAsyncResponseReader<::rosa::hardware::grpc::CameraServiceStartStreamsResponse>>
        reader_;
};

// One unary call.
//
// The Domain value is fulfilled from the call's own completion event, so
// the event is owned here rather than by the caller's stack.
class CameraServiceStopStreamsCall final : public CompletionHandler {
   public:
    CameraServiceStopStreamsCall(const ::std::shared_ptr<::rosa::hardware::grpc::CameraService::Stub>& stub,
                                 const ::std::shared_ptr<RemoteRuntime>& runtime,
                                 ::rosa::hardware::grpc::CameraServiceStopStreamsRequest request,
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
        reader_ = stub_->AsyncStopStreams(&context_, request_, runtime_->client_queue());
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
                auto decoded = decodeCameraServiceStopStreamsResponse(response_);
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
    ::std::shared_ptr<::rosa::hardware::grpc::CameraService::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    // The event that completes the task `start` handed out.
    ::async::event_task<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>> event_;
    ::std::shared_ptr<ClientResources> calls_;
    ::grpc::ClientContext context_;
    ::rosa::hardware::grpc::CameraServiceStopStreamsRequest request_;
    ::rosa::hardware::grpc::CameraServiceStopStreamsResponse response_;
    ::grpc::Status status_;
    ::std::unique_ptr<::grpc::ClientAsyncResponseReader<::rosa::hardware::grpc::CameraServiceStopStreamsResponse>>
        reader_;
};

// One unary call.
//
// The Domain value is fulfilled from the call's own completion event, so
// the event is owned here rather than by the caller's stack.
class CameraServiceStopAllStreamsCall final : public CompletionHandler {
   public:
    CameraServiceStopAllStreamsCall(const ::std::shared_ptr<::rosa::hardware::grpc::CameraService::Stub>& stub,
                                    const ::std::shared_ptr<RemoteRuntime>& runtime,
                                    ::rosa::hardware::grpc::CameraServiceStopAllStreamsRequest request,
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
        reader_ = stub_->AsyncStopAllStreams(&context_, request_, runtime_->client_queue());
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
                auto decoded = decodeCameraServiceStopAllStreamsResponse(response_);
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
    ::std::shared_ptr<::rosa::hardware::grpc::CameraService::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    // The event that completes the task `start` handed out.
    ::async::event_task<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>> event_;
    ::std::shared_ptr<ClientResources> calls_;
    ::grpc::ClientContext context_;
    ::rosa::hardware::grpc::CameraServiceStopAllStreamsRequest request_;
    ::rosa::hardware::grpc::CameraServiceStopAllStreamsResponse response_;
    ::grpc::Status status_;
    ::std::unique_ptr<::grpc::ClientAsyncResponseReader<::rosa::hardware::grpc::CameraServiceStopAllStreamsResponse>>
        reader_;
};

// One unary call.
//
// The Domain value is fulfilled from the call's own completion event, so
// the event is owned here rather than by the caller's stack.
class CameraServiceCaptureFrameCall final : public CompletionHandler {
   public:
    CameraServiceCaptureFrameCall(const ::std::shared_ptr<::rosa::hardware::grpc::CameraService::Stub>& stub,
                                  const ::std::shared_ptr<RemoteRuntime>& runtime,
                                  ::rosa::hardware::grpc::CameraServiceCaptureFrameRequest request,
                                  ::std::shared_ptr<ClientResources> calls)
        : stub_(stub), runtime_(runtime), calls_(::std::move(calls)), request_(::std::move(request)) {
    }

    ::async::task<::tl::expected<::rosa::hardware::CameraFrame,
                                 ::rosa::Failure<::rosa::hardware::CaptureError, ::rosa::TransportError>>>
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
            event_.set(::tl::expected<::rosa::hardware::CameraFrame,
                                      ::rosa::Failure<::rosa::hardware::CaptureError, ::rosa::TransportError>>(
                ::tl::unexpected(as_failure<::rosa::Failure<::rosa::hardware::CaptureError, ::rosa::TransportError>>(
                    TransportFailure(
                        exhausted ? ::rosa::TransportError::kResourceExhausted : ::rosa::TransportError::kCancelled,
                        exhausted ? 8 : 1, exhausted ? "client unary capacity exceeded" : "client closed")))));
            return task;
        }
        runtime_->configure_unary(context_);
        reader_ = stub_->AsyncCaptureFrame(&context_, request_, runtime_->client_queue());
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
                auto decoded = decodeCameraServiceCaptureFrameResponse(response_);
                if (decoded) {
                    event_.set(::std::move(*decoded));
                } else {
                    event_.set(::tl::expected<::rosa::hardware::CameraFrame,
                                              ::rosa::Failure<::rosa::hardware::CaptureError, ::rosa::TransportError>>(
                        ::tl::unexpected(
                            as_failure<::rosa::Failure<::rosa::hardware::CaptureError, ::rosa::TransportError>>(
                                decoded.error()))));
                }
            } else {
                event_.set(::tl::expected<::rosa::hardware::CameraFrame,
                                          ::rosa::Failure<::rosa::hardware::CaptureError, ::rosa::TransportError>>(
                    ::tl::unexpected(
                        as_failure<::rosa::Failure<::rosa::hardware::CaptureError, ::rosa::TransportError>>(
                            map_transport_status(status_.error_code(), status_.error_message())))));
            }
        } catch (...) {
            event_.set_exception(::std::current_exception());
        }
    }

   private:
    ::std::shared_ptr<::rosa::hardware::grpc::CameraService::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    // The event that completes the task `start` handed out.
    ::async::event_task<::tl::expected<::rosa::hardware::CameraFrame,
                                       ::rosa::Failure<::rosa::hardware::CaptureError, ::rosa::TransportError>>>
        event_;
    ::std::shared_ptr<ClientResources> calls_;
    ::grpc::ClientContext context_;
    ::rosa::hardware::grpc::CameraServiceCaptureFrameRequest request_;
    ::rosa::hardware::grpc::CameraServiceCaptureFrameResponse response_;
    ::grpc::Status status_;
    ::std::unique_ptr<::grpc::ClientAsyncResponseReader<::rosa::hardware::grpc::CameraServiceCaptureFrameResponse>>
        reader_;
};

// One unary call.
//
// The Domain value is fulfilled from the call's own completion event, so
// the event is owned here rather than by the caller's stack.
class CameraServiceCaptureFramesCall final : public CompletionHandler {
   public:
    CameraServiceCaptureFramesCall(const ::std::shared_ptr<::rosa::hardware::grpc::CameraService::Stub>& stub,
                                   const ::std::shared_ptr<RemoteRuntime>& runtime,
                                   ::rosa::hardware::grpc::CameraServiceCaptureFramesRequest request,
                                   ::std::shared_ptr<ClientResources> calls)
        : stub_(stub), runtime_(runtime), calls_(::std::move(calls)), request_(::std::move(request)) {
    }

    ::async::task<::tl::expected<::std::vector<::rosa::hardware::CameraFrame>,
                                 ::rosa::Failure<::rosa::hardware::CaptureError, ::rosa::TransportError>>>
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
            event_.set(::tl::expected<::std::vector<::rosa::hardware::CameraFrame>,
                                      ::rosa::Failure<::rosa::hardware::CaptureError, ::rosa::TransportError>>(
                ::tl::unexpected(as_failure<::rosa::Failure<::rosa::hardware::CaptureError, ::rosa::TransportError>>(
                    TransportFailure(
                        exhausted ? ::rosa::TransportError::kResourceExhausted : ::rosa::TransportError::kCancelled,
                        exhausted ? 8 : 1, exhausted ? "client unary capacity exceeded" : "client closed")))));
            return task;
        }
        runtime_->configure_unary(context_);
        reader_ = stub_->AsyncCaptureFrames(&context_, request_, runtime_->client_queue());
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
                auto decoded = decodeCameraServiceCaptureFramesResponse(response_);
                if (decoded) {
                    event_.set(::std::move(*decoded));
                } else {
                    event_.set(::tl::expected<::std::vector<::rosa::hardware::CameraFrame>,
                                              ::rosa::Failure<::rosa::hardware::CaptureError, ::rosa::TransportError>>(
                        ::tl::unexpected(
                            as_failure<::rosa::Failure<::rosa::hardware::CaptureError, ::rosa::TransportError>>(
                                decoded.error()))));
                }
            } else {
                event_.set(::tl::expected<::std::vector<::rosa::hardware::CameraFrame>,
                                          ::rosa::Failure<::rosa::hardware::CaptureError, ::rosa::TransportError>>(
                    ::tl::unexpected(
                        as_failure<::rosa::Failure<::rosa::hardware::CaptureError, ::rosa::TransportError>>(
                            map_transport_status(status_.error_code(), status_.error_message())))));
            }
        } catch (...) {
            event_.set_exception(::std::current_exception());
        }
    }

   private:
    ::std::shared_ptr<::rosa::hardware::grpc::CameraService::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    // The event that completes the task `start` handed out.
    ::async::event_task<::tl::expected<::std::vector<::rosa::hardware::CameraFrame>,
                                       ::rosa::Failure<::rosa::hardware::CaptureError, ::rosa::TransportError>>>
        event_;
    ::std::shared_ptr<ClientResources> calls_;
    ::grpc::ClientContext context_;
    ::rosa::hardware::grpc::CameraServiceCaptureFramesRequest request_;
    ::rosa::hardware::grpc::CameraServiceCaptureFramesResponse response_;
    ::grpc::Status status_;
    ::std::unique_ptr<::grpc::ClientAsyncResponseReader<::rosa::hardware::grpc::CameraServiceCaptureFramesResponse>>
        reader_;
};

// One unary call.
//
// The Domain value is fulfilled from the call's own completion event, so
// the event is owned here rather than by the caller's stack.
class CameraServiceListSupportedStreamProfilesCall final : public CompletionHandler {
   public:
    CameraServiceListSupportedStreamProfilesCall(
        const ::std::shared_ptr<::rosa::hardware::grpc::CameraService::Stub>& stub,
        const ::std::shared_ptr<RemoteRuntime>& runtime,
        ::rosa::hardware::grpc::CameraServiceListSupportedStreamProfilesRequest request,
        ::std::shared_ptr<ClientResources> calls)
        : stub_(stub), runtime_(runtime), calls_(::std::move(calls)), request_(::std::move(request)) {
    }

    ::async::task<
        ::tl::expected<::std::vector<::rosa::hardware::StreamProfile>, ::rosa::Failure<::rosa::TransportError>>>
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
                ::tl::expected<::std::vector<::rosa::hardware::StreamProfile>, ::rosa::Failure<::rosa::TransportError>>(
                    ::tl::unexpected(as_failure<::rosa::Failure<::rosa::TransportError>>(TransportFailure(
                        exhausted ? ::rosa::TransportError::kResourceExhausted : ::rosa::TransportError::kCancelled,
                        exhausted ? 8 : 1, exhausted ? "client unary capacity exceeded" : "client closed")))));
            return task;
        }
        runtime_->configure_unary(context_);
        reader_ = stub_->AsyncListSupportedStreamProfiles(&context_, request_, runtime_->client_queue());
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
                auto decoded = decodeCameraServiceListSupportedStreamProfilesResponse(response_);
                if (decoded) {
                    event_.set(::std::move(*decoded));
                } else {
                    event_.set(::tl::expected<::std::vector<::rosa::hardware::StreamProfile>,
                                              ::rosa::Failure<::rosa::TransportError>>(
                        ::tl::unexpected(as_failure<::rosa::Failure<::rosa::TransportError>>(decoded.error()))));
                }
            } else {
                event_.set(::tl::expected<::std::vector<::rosa::hardware::StreamProfile>,
                                          ::rosa::Failure<::rosa::TransportError>>(
                    ::tl::unexpected(as_failure<::rosa::Failure<::rosa::TransportError>>(
                        map_transport_status(status_.error_code(), status_.error_message())))));
            }
        } catch (...) {
            event_.set_exception(::std::current_exception());
        }
    }

   private:
    ::std::shared_ptr<::rosa::hardware::grpc::CameraService::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    // The event that completes the task `start` handed out.
    ::async::event_task<
        ::tl::expected<::std::vector<::rosa::hardware::StreamProfile>, ::rosa::Failure<::rosa::TransportError>>>
        event_;
    ::std::shared_ptr<ClientResources> calls_;
    ::grpc::ClientContext context_;
    ::rosa::hardware::grpc::CameraServiceListSupportedStreamProfilesRequest request_;
    ::rosa::hardware::grpc::CameraServiceListSupportedStreamProfilesResponse response_;
    ::grpc::Status status_;
    ::std::unique_ptr<
        ::grpc::ClientAsyncResponseReader<::rosa::hardware::grpc::CameraServiceListSupportedStreamProfilesResponse>>
        reader_;
};

// One unary call.
//
// The Domain value is fulfilled from the call's own completion event, so
// the event is owned here rather than by the caller's stack.
class CameraServiceGetStreamProfileCall final : public CompletionHandler {
   public:
    CameraServiceGetStreamProfileCall(const ::std::shared_ptr<::rosa::hardware::grpc::CameraService::Stub>& stub,
                                      const ::std::shared_ptr<RemoteRuntime>& runtime,
                                      ::rosa::hardware::grpc::CameraServiceGetStreamProfileRequest request,
                                      ::std::shared_ptr<ClientResources> calls)
        : stub_(stub), runtime_(runtime), calls_(::std::move(calls)), request_(::std::move(request)) {
    }

    ::async::task<
        ::tl::expected<::tl::optional<::rosa::hardware::StreamProfile>, ::rosa::Failure<::rosa::TransportError>>>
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
            event_.set(::tl::expected<::tl::optional<::rosa::hardware::StreamProfile>,
                                      ::rosa::Failure<::rosa::TransportError>>(
                ::tl::unexpected(as_failure<::rosa::Failure<::rosa::TransportError>>(TransportFailure(
                    exhausted ? ::rosa::TransportError::kResourceExhausted : ::rosa::TransportError::kCancelled,
                    exhausted ? 8 : 1, exhausted ? "client unary capacity exceeded" : "client closed")))));
            return task;
        }
        runtime_->configure_unary(context_);
        reader_ = stub_->AsyncGetStreamProfile(&context_, request_, runtime_->client_queue());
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
                auto decoded = decodeCameraServiceGetStreamProfileResponse(response_);
                if (decoded) {
                    event_.set(::std::move(*decoded));
                } else {
                    event_.set(::tl::expected<::tl::optional<::rosa::hardware::StreamProfile>,
                                              ::rosa::Failure<::rosa::TransportError>>(
                        ::tl::unexpected(as_failure<::rosa::Failure<::rosa::TransportError>>(decoded.error()))));
                }
            } else {
                event_.set(::tl::expected<::tl::optional<::rosa::hardware::StreamProfile>,
                                          ::rosa::Failure<::rosa::TransportError>>(
                    ::tl::unexpected(as_failure<::rosa::Failure<::rosa::TransportError>>(
                        map_transport_status(status_.error_code(), status_.error_message())))));
            }
        } catch (...) {
            event_.set_exception(::std::current_exception());
        }
    }

   private:
    ::std::shared_ptr<::rosa::hardware::grpc::CameraService::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    // The event that completes the task `start` handed out.
    ::async::event_task<
        ::tl::expected<::tl::optional<::rosa::hardware::StreamProfile>, ::rosa::Failure<::rosa::TransportError>>>
        event_;
    ::std::shared_ptr<ClientResources> calls_;
    ::grpc::ClientContext context_;
    ::rosa::hardware::grpc::CameraServiceGetStreamProfileRequest request_;
    ::rosa::hardware::grpc::CameraServiceGetStreamProfileResponse response_;
    ::grpc::Status status_;
    ::std::unique_ptr<::grpc::ClientAsyncResponseReader<::rosa::hardware::grpc::CameraServiceGetStreamProfileResponse>>
        reader_;
};

// One unary call.
//
// The Domain value is fulfilled from the call's own completion event, so
// the event is owned here rather than by the caller's stack.
class CameraServiceSetStreamProfileCall final : public CompletionHandler {
   public:
    CameraServiceSetStreamProfileCall(const ::std::shared_ptr<::rosa::hardware::grpc::CameraService::Stub>& stub,
                                      const ::std::shared_ptr<RemoteRuntime>& runtime,
                                      ::rosa::hardware::grpc::CameraServiceSetStreamProfileRequest request,
                                      ::std::shared_ptr<ClientResources> calls)
        : stub_(stub), runtime_(runtime), calls_(::std::move(calls)), request_(::std::move(request)) {
    }

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::hardware::StreamProfileError, ::rosa::TransportError>>>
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
                ::tl::expected<void, ::rosa::Failure<::rosa::hardware::StreamProfileError, ::rosa::TransportError>>(
                    ::tl::unexpected(
                        as_failure<::rosa::Failure<::rosa::hardware::StreamProfileError, ::rosa::TransportError>>(
                            TransportFailure(exhausted ? ::rosa::TransportError::kResourceExhausted
                                                       : ::rosa::TransportError::kCancelled,
                                             exhausted ? 8 : 1,
                                             exhausted ? "client unary capacity exceeded" : "client closed")))));
            return task;
        }
        runtime_->configure_unary(context_);
        reader_ = stub_->AsyncSetStreamProfile(&context_, request_, runtime_->client_queue());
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
                auto decoded = decodeCameraServiceSetStreamProfileResponse(response_);
                if (decoded) {
                    event_.set(::std::move(*decoded));
                } else {
                    event_.set(::tl::expected<
                               void, ::rosa::Failure<::rosa::hardware::StreamProfileError, ::rosa::TransportError>>(
                        ::tl::unexpected(
                            as_failure<::rosa::Failure<::rosa::hardware::StreamProfileError, ::rosa::TransportError>>(
                                decoded.error()))));
                }
            } else {
                event_.set(
                    ::tl::expected<void, ::rosa::Failure<::rosa::hardware::StreamProfileError, ::rosa::TransportError>>(
                        ::tl::unexpected(
                            as_failure<::rosa::Failure<::rosa::hardware::StreamProfileError, ::rosa::TransportError>>(
                                map_transport_status(status_.error_code(), status_.error_message())))));
            }
        } catch (...) {
            event_.set_exception(::std::current_exception());
        }
    }

   private:
    ::std::shared_ptr<::rosa::hardware::grpc::CameraService::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    // The event that completes the task `start` handed out.
    ::async::event_task<
        ::tl::expected<void, ::rosa::Failure<::rosa::hardware::StreamProfileError, ::rosa::TransportError>>>
        event_;
    ::std::shared_ptr<ClientResources> calls_;
    ::grpc::ClientContext context_;
    ::rosa::hardware::grpc::CameraServiceSetStreamProfileRequest request_;
    ::rosa::hardware::grpc::CameraServiceSetStreamProfileResponse response_;
    ::grpc::Status status_;
    ::std::unique_ptr<::grpc::ClientAsyncResponseReader<::rosa::hardware::grpc::CameraServiceSetStreamProfileResponse>>
        reader_;
};

// One unary call.
//
// The Domain value is fulfilled from the call's own completion event, so
// the event is owned here rather than by the caller's stack.
class CameraServiceSetStreamSettingsCall final : public CompletionHandler {
   public:
    CameraServiceSetStreamSettingsCall(const ::std::shared_ptr<::rosa::hardware::grpc::CameraService::Stub>& stub,
                                       const ::std::shared_ptr<RemoteRuntime>& runtime,
                                       ::rosa::hardware::grpc::CameraServiceSetStreamSettingsRequest request,
                                       ::std::shared_ptr<ClientResources> calls)
        : stub_(stub), runtime_(runtime), calls_(::std::move(calls)), request_(::std::move(request)) {
    }

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::hardware::StreamSettingsError, ::rosa::TransportError>>>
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
                ::tl::expected<void, ::rosa::Failure<::rosa::hardware::StreamSettingsError, ::rosa::TransportError>>(
                    ::tl::unexpected(
                        as_failure<::rosa::Failure<::rosa::hardware::StreamSettingsError, ::rosa::TransportError>>(
                            TransportFailure(exhausted ? ::rosa::TransportError::kResourceExhausted
                                                       : ::rosa::TransportError::kCancelled,
                                             exhausted ? 8 : 1,
                                             exhausted ? "client unary capacity exceeded" : "client closed")))));
            return task;
        }
        runtime_->configure_unary(context_);
        reader_ = stub_->AsyncSetStreamSettings(&context_, request_, runtime_->client_queue());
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
                auto decoded = decodeCameraServiceSetStreamSettingsResponse(response_);
                if (decoded) {
                    event_.set(::std::move(*decoded));
                } else {
                    event_.set(::tl::expected<
                               void, ::rosa::Failure<::rosa::hardware::StreamSettingsError, ::rosa::TransportError>>(
                        ::tl::unexpected(
                            as_failure<::rosa::Failure<::rosa::hardware::StreamSettingsError, ::rosa::TransportError>>(
                                decoded.error()))));
                }
            } else {
                event_.set(
                    ::tl::expected<void,
                                   ::rosa::Failure<::rosa::hardware::StreamSettingsError, ::rosa::TransportError>>(
                        ::tl::unexpected(
                            as_failure<::rosa::Failure<::rosa::hardware::StreamSettingsError, ::rosa::TransportError>>(
                                map_transport_status(status_.error_code(), status_.error_message())))));
            }
        } catch (...) {
            event_.set_exception(::std::current_exception());
        }
    }

   private:
    ::std::shared_ptr<::rosa::hardware::grpc::CameraService::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    // The event that completes the task `start` handed out.
    ::async::event_task<
        ::tl::expected<void, ::rosa::Failure<::rosa::hardware::StreamSettingsError, ::rosa::TransportError>>>
        event_;
    ::std::shared_ptr<ClientResources> calls_;
    ::grpc::ClientContext context_;
    ::rosa::hardware::grpc::CameraServiceSetStreamSettingsRequest request_;
    ::rosa::hardware::grpc::CameraServiceSetStreamSettingsResponse response_;
    ::grpc::Status status_;
    ::std::unique_ptr<::grpc::ClientAsyncResponseReader<::rosa::hardware::grpc::CameraServiceSetStreamSettingsResponse>>
        reader_;
};

// One unary call.
//
// The Domain value is fulfilled from the call's own completion event, so
// the event is owned here rather than by the caller's stack.
class CameraServiceListCalibrationsCall final : public CompletionHandler {
   public:
    CameraServiceListCalibrationsCall(const ::std::shared_ptr<::rosa::hardware::grpc::CameraService::Stub>& stub,
                                      const ::std::shared_ptr<RemoteRuntime>& runtime,
                                      ::rosa::hardware::grpc::CameraServiceListCalibrationsRequest request,
                                      ::std::shared_ptr<ClientResources> calls)
        : stub_(stub), runtime_(runtime), calls_(::std::move(calls)), request_(::std::move(request)) {
    }

    ::async::task<
        ::tl::expected<::std::vector<::rosa::hardware::CameraCalibration>, ::rosa::Failure<::rosa::TransportError>>>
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
            event_.set(::tl::expected<::std::vector<::rosa::hardware::CameraCalibration>,
                                      ::rosa::Failure<::rosa::TransportError>>(
                ::tl::unexpected(as_failure<::rosa::Failure<::rosa::TransportError>>(TransportFailure(
                    exhausted ? ::rosa::TransportError::kResourceExhausted : ::rosa::TransportError::kCancelled,
                    exhausted ? 8 : 1, exhausted ? "client unary capacity exceeded" : "client closed")))));
            return task;
        }
        runtime_->configure_unary(context_);
        reader_ = stub_->AsyncListCalibrations(&context_, request_, runtime_->client_queue());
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
                auto decoded = decodeCameraServiceListCalibrationsResponse(response_);
                if (decoded) {
                    event_.set(::std::move(*decoded));
                } else {
                    event_.set(::tl::expected<::std::vector<::rosa::hardware::CameraCalibration>,
                                              ::rosa::Failure<::rosa::TransportError>>(
                        ::tl::unexpected(as_failure<::rosa::Failure<::rosa::TransportError>>(decoded.error()))));
                }
            } else {
                event_.set(::tl::expected<::std::vector<::rosa::hardware::CameraCalibration>,
                                          ::rosa::Failure<::rosa::TransportError>>(
                    ::tl::unexpected(as_failure<::rosa::Failure<::rosa::TransportError>>(
                        map_transport_status(status_.error_code(), status_.error_message())))));
            }
        } catch (...) {
            event_.set_exception(::std::current_exception());
        }
    }

   private:
    ::std::shared_ptr<::rosa::hardware::grpc::CameraService::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    // The event that completes the task `start` handed out.
    ::async::event_task<
        ::tl::expected<::std::vector<::rosa::hardware::CameraCalibration>, ::rosa::Failure<::rosa::TransportError>>>
        event_;
    ::std::shared_ptr<ClientResources> calls_;
    ::grpc::ClientContext context_;
    ::rosa::hardware::grpc::CameraServiceListCalibrationsRequest request_;
    ::rosa::hardware::grpc::CameraServiceListCalibrationsResponse response_;
    ::grpc::Status status_;
    ::std::unique_ptr<::grpc::ClientAsyncResponseReader<::rosa::hardware::grpc::CameraServiceListCalibrationsResponse>>
        reader_;
};

// One unary call.
//
// The Domain value is fulfilled from the call's own completion event, so
// the event is owned here rather than by the caller's stack.
class CameraServiceSetCalibrationCall final : public CompletionHandler {
   public:
    CameraServiceSetCalibrationCall(const ::std::shared_ptr<::rosa::hardware::grpc::CameraService::Stub>& stub,
                                    const ::std::shared_ptr<RemoteRuntime>& runtime,
                                    ::rosa::hardware::grpc::CameraServiceSetCalibrationRequest request,
                                    ::std::shared_ptr<ClientResources> calls)
        : stub_(stub), runtime_(runtime), calls_(::std::move(calls)), request_(::std::move(request)) {
    }

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::hardware::CalibrationError, ::rosa::TransportError>>>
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
                ::tl::expected<void, ::rosa::Failure<::rosa::hardware::CalibrationError, ::rosa::TransportError>>(
                    ::tl::unexpected(
                        as_failure<::rosa::Failure<::rosa::hardware::CalibrationError, ::rosa::TransportError>>(
                            TransportFailure(exhausted ? ::rosa::TransportError::kResourceExhausted
                                                       : ::rosa::TransportError::kCancelled,
                                             exhausted ? 8 : 1,
                                             exhausted ? "client unary capacity exceeded" : "client closed")))));
            return task;
        }
        runtime_->configure_unary(context_);
        reader_ = stub_->AsyncSetCalibration(&context_, request_, runtime_->client_queue());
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
                auto decoded = decodeCameraServiceSetCalibrationResponse(response_);
                if (decoded) {
                    event_.set(::std::move(*decoded));
                } else {
                    event_.set(
                        ::tl::expected<void,
                                       ::rosa::Failure<::rosa::hardware::CalibrationError, ::rosa::TransportError>>(
                            ::tl::unexpected(
                                as_failure<::rosa::Failure<::rosa::hardware::CalibrationError, ::rosa::TransportError>>(
                                    decoded.error()))));
                }
            } else {
                event_.set(
                    ::tl::expected<void, ::rosa::Failure<::rosa::hardware::CalibrationError, ::rosa::TransportError>>(
                        ::tl::unexpected(
                            as_failure<::rosa::Failure<::rosa::hardware::CalibrationError, ::rosa::TransportError>>(
                                map_transport_status(status_.error_code(), status_.error_message())))));
            }
        } catch (...) {
            event_.set_exception(::std::current_exception());
        }
    }

   private:
    ::std::shared_ptr<::rosa::hardware::grpc::CameraService::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    // The event that completes the task `start` handed out.
    ::async::event_task<
        ::tl::expected<void, ::rosa::Failure<::rosa::hardware::CalibrationError, ::rosa::TransportError>>>
        event_;
    ::std::shared_ptr<ClientResources> calls_;
    ::grpc::ClientContext context_;
    ::rosa::hardware::grpc::CameraServiceSetCalibrationRequest request_;
    ::rosa::hardware::grpc::CameraServiceSetCalibrationResponse response_;
    ::grpc::Status status_;
    ::std::unique_ptr<::grpc::ClientAsyncResponseReader<::rosa::hardware::grpc::CameraServiceSetCalibrationResponse>>
        reader_;
};

class CameraServiceObserveStatusStreamConnection;
class CameraServiceStreamFramesStreamConnection;
class CameraServiceObserveStreamSettingsStreamConnection;
class CameraServiceObserveCalibrationStreamConnection;

// One capability of one proxy.
//
// The Domain handle is created once and outlives every connection made
// through it, so a subscriber that arrives after the previous stream
// ended is served by a new one.  The connection itself is opened by the
// first subscriber and cancelled by the last, which is what makes an
// unwatched capability cost nothing.
class CameraServiceObserveStatusStream final : public ::std::enable_shared_from_this<CameraServiceObserveStatusStream>,
                                               public ClientResource {
   public:
    using decltype_issue = ::rosa::Issue<::rosa::TransportError>;
    CameraServiceObserveStatusStream(const ::std::shared_ptr<::rosa::hardware::grpc::CameraService::Stub>& stub,
                                     const ::std::shared_ptr<RemoteRuntime>& runtime,
                                     const ::std::shared_ptr<ClientResources>& calls, ::std::string cameraId)
        : stub_(stub),
          runtime_(runtime),
          calls_(calls),
          request_(encodeCameraServiceObserveStatusRequest(CameraServiceObserveStatusRequestArguments{cameraId})) {
    }

    // A handle that goes away takes its stream with it: a connection left
    // open would outlive the Domain handle it was feeding, and the
    // operation that reads it would still be holding a subscriber that is
    // gone.
    ~CameraServiceObserveStatusStream() {
        stop();
    }

    // Installs the observer that opens and closes the connection.  It is a
    // separate step because it needs a shared pointer to this state, which
    // a constructor does not have.
    void attach() {
        sink_.onSessionSubscribers([weak = ::std::weak_ptr<CameraServiceObserveStatusStream>(shared_from_this())](
                                       size_t count, uint64_t token) {
            if (auto self = weak.lock())
                self->onSubscribers(count, token);
        });
        calls_->add_resource(shared_from_this());
    }

    // The handle keeps this state alive: a capability a method
    // returned has no other owner once the call that built it returned,
    // and a handle whose state died under it would be a handle that
    // silently stopped delivering.
    ::rosa::StateView<::rosa::hardware::CameraStatus, ::rosa::Issue<::rosa::TransportError>> handle() {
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

    void publish(::rosa::StateSnapshot<::rosa::hardware::CameraStatus, ::rosa::Issue<::rosa::TransportError>> snapshot,
                 uint64_t token) {
        sink_.publish(::std::move(snapshot), token);
    }

    // Whether `connection` is still the one this handle is fed from.  A
    // frame that arrives for a replaced connection is dropped rather than
    // delivered to the subscribers of its successor.
    bool isCurrent(const CameraServiceObserveStatusStreamConnection* connection) {
        ::std::lock_guard<::std::mutex> lock(mutex_);
        return connection_.get() == connection;
    }

    // Drops the connection a completed or cancelled stream leaves behind.
    void finish(const CameraServiceObserveStatusStreamConnection* connection) {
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
    ::std::shared_ptr<::rosa::hardware::grpc::CameraService::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    ::std::shared_ptr<ClientResources> calls_;
    ::std::atomic<bool> closed_{false};
    ::rosa::hardware::grpc::CameraServiceObserveStatusRequest request_;
    ::rosa::detail::RemoteStateSource<::rosa::hardware::CameraStatus, ::rosa::Issue<::rosa::TransportError>> sink_;
    ::std::mutex mutex_;
    ::std::shared_ptr<CameraServiceObserveStatusStreamConnection> connection_;
};

// One connection of one capability.
//
// It is registered with the runtime for as long as it is in flight, so a
// completion always finds it, and it only writes to the Domain handle
// while it is still the connection that handle is fed from.
class CameraServiceObserveStatusStreamConnection final
    : public CompletionHandler,
      public ::rosa::detail::RemoteDispatch<::rosa::hardware::grpc::CameraServiceObserveStatusNotification> {
   public:
    CameraServiceObserveStatusStreamConnection(
        const ::std::shared_ptr<CameraServiceObserveStatusStream>& owner,
        const ::std::shared_ptr<::rosa::hardware::grpc::CameraService::Stub>& stub,
        const ::std::shared_ptr<RemoteRuntime>& runtime,
        ::rosa::hardware::grpc::CameraServiceObserveStatusRequest request, uint64_t token)
        : ::rosa::detail::RemoteDispatch<::rosa::hardware::grpc::CameraServiceObserveStatusNotification>(false),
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
    void deliver(::rosa::hardware::grpc::CameraServiceObserveStatusNotification notification) override {
        // A frame this side cannot represent is a lost frame, not the end of
        // the stream: the frames after it are still readable, so only the loss
        // is reported.
        auto owner = owner_.lock();
        if (!owner || !owner->isCurrent(this) || owner->isClosing())
            return;
        auto decoded = decodeCameraServiceObserveStatusNotification(notification);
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
        auto self = ::std::static_pointer_cast<CameraServiceObserveStatusStreamConnection>(shared_from_this());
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

    ::std::weak_ptr<CameraServiceObserveStatusStream> owner_;
    ::std::shared_ptr<::rosa::hardware::grpc::CameraService::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    Phase phase_ = Phase::kStarting;
    bool delivered_ = false;
    const uint64_t token_;
    ::grpc::ClientContext context_;
    ::rosa::hardware::grpc::CameraServiceObserveStatusRequest request_;
    ::rosa::hardware::grpc::CameraServiceObserveStatusNotification notification_;
    ::grpc::Status status_;
    ::std::unique_ptr<::grpc::ClientAsyncReader<::rosa::hardware::grpc::CameraServiceObserveStatusNotification>>
        reader_;
};

inline void CameraServiceObserveStatusStream::start(uint64_t token) {
    if (isClosing()) {
        close();
        return;
    }
    ::std::shared_ptr<CameraServiceObserveStatusStreamConnection> connection, retired;
    {
        ::std::lock_guard<::std::mutex> lock(mutex_);
        if (sink_.session() != token)
            return;
        if (connection_ && connection_->token() == token)
            return;
        retired = ::std::move(connection_);
        connection = ::std::make_shared<CameraServiceObserveStatusStreamConnection>(shared_from_this(), stub_, runtime_,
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

inline void CameraServiceObserveStatusStream::stop(uint64_t token) {
    ::std::shared_ptr<CameraServiceObserveStatusStreamConnection> retired;
    {
        ::std::lock_guard<::std::mutex> lock(mutex_);
        if (!connection_ || (token && connection_->token() != token))
            return;
        retired = ::std::move(connection_);
    }
    retired->cancel();
}

inline void CameraServiceObserveStatusStream::close() noexcept {
    closed_.store(true);
    ::std::shared_ptr<CameraServiceObserveStatusStreamConnection> active;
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
class CameraServiceStreamFramesStream final : public ::std::enable_shared_from_this<CameraServiceStreamFramesStream>,
                                              public ClientResource {
   public:
    using decltype_issue = ::rosa::Issue<::rosa::TransportError>;
    CameraServiceStreamFramesStream(const ::std::shared_ptr<::rosa::hardware::grpc::CameraService::Stub>& stub,
                                    const ::std::shared_ptr<RemoteRuntime>& runtime,
                                    const ::std::shared_ptr<ClientResources>& calls, ::std::string cameraId,
                                    ::std::string streamId)
        : stub_(stub),
          runtime_(runtime),
          calls_(calls),
          request_(
              encodeCameraServiceStreamFramesRequest(CameraServiceStreamFramesRequestArguments{cameraId, streamId})) {
    }

    // A handle that goes away takes its stream with it: a connection left
    // open would outlive the Domain handle it was feeding, and the
    // operation that reads it would still be holding a subscriber that is
    // gone.
    ~CameraServiceStreamFramesStream() {
        stop();
    }

    // Installs the observer that opens and closes the connection.  It is a
    // separate step because it needs a shared pointer to this state, which
    // a constructor does not have.
    void attach() {
        sink_.onSessionSubscribers([weak = ::std::weak_ptr<CameraServiceStreamFramesStream>(shared_from_this())](
                                       size_t count, uint64_t token) {
            if (auto self = weak.lock())
                self->onSubscribers(count, token);
        });
        calls_->add_resource(shared_from_this());
    }

    // The handle keeps this state alive: a capability a method
    // returned has no other owner once the call that built it returned,
    // and a handle whose state died under it would be a handle that
    // silently stopped delivering.
    ::rosa::EventStream<::rosa::hardware::CameraFrame, ::rosa::Issue<::rosa::TransportError>> handle() {
        return sink_.stream(shared_from_this());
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
    // Reports a gap between frames, which is what a failure that followed
    // a delivered value leaves behind.
    void gap(uint64_t token) {
        sink_.discontinuity(token);
    }

    void emit(::rosa::hardware::CameraFrame value, uint64_t token) {
        sink_.emit(::std::move(value), token);
    }

    void issue(const ::rosa::Issue<::rosa::TransportError>& issue, uint64_t token) {
        sink_.issue(issue, token);
    }

    // Whether `connection` is still the one this handle is fed from.  A
    // frame that arrives for a replaced connection is dropped rather than
    // delivered to the subscribers of its successor.
    bool isCurrent(const CameraServiceStreamFramesStreamConnection* connection) {
        ::std::lock_guard<::std::mutex> lock(mutex_);
        return connection_.get() == connection;
    }

    // Drops the connection a completed or cancelled stream leaves behind.
    void finish(const CameraServiceStreamFramesStreamConnection* connection) {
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
    ::std::shared_ptr<::rosa::hardware::grpc::CameraService::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    ::std::shared_ptr<ClientResources> calls_;
    ::std::atomic<bool> closed_{false};
    ::rosa::hardware::grpc::CameraServiceStreamFramesRequest request_;
    ::rosa::detail::RemoteEventSource<::rosa::hardware::CameraFrame, ::rosa::Issue<::rosa::TransportError>> sink_;
    ::std::mutex mutex_;
    ::std::shared_ptr<CameraServiceStreamFramesStreamConnection> connection_;
};

// One connection of one capability.
//
// It is registered with the runtime for as long as it is in flight, so a
// completion always finds it, and it only writes to the Domain handle
// while it is still the connection that handle is fed from.
class CameraServiceStreamFramesStreamConnection final
    : public CompletionHandler,
      public ::rosa::detail::RemoteDispatch<::rosa::hardware::grpc::CameraServiceStreamFramesNotification> {
   public:
    CameraServiceStreamFramesStreamConnection(
        const ::std::shared_ptr<CameraServiceStreamFramesStream>& owner,
        const ::std::shared_ptr<::rosa::hardware::grpc::CameraService::Stub>& stub,
        const ::std::shared_ptr<RemoteRuntime>& runtime,
        ::rosa::hardware::grpc::CameraServiceStreamFramesRequest request, uint64_t token)
        : ::rosa::detail::RemoteDispatch<::rosa::hardware::grpc::CameraServiceStreamFramesNotification>(true),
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
        reader_ = stub_->PrepareAsyncStreamFrames(&context_, request_, runtime_->client_queue());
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
    void deliver(::rosa::hardware::grpc::CameraServiceStreamFramesNotification notification) override {
        // A frame this side cannot represent is a lost frame, not the end of
        // the stream: the frames after it are still readable, so only the loss
        // is reported.
        auto owner = owner_.lock();
        if (!owner || !owner->isCurrent(this) || owner->isClosing())
            return;
        if (is_CameraServiceStreamFramesNotification_gap(notification)) {
            owner->gap(token_);
            return;
        }
        auto decoded = decodeCameraServiceStreamFramesNotification(notification);
        if (!decoded) {
            owner->gap(token_);
            return;
        }
        if (decoded->has_value()) {
            delivered_ = true;
            owner->emit(::std::move(**decoded), token_);
            return;
        }
        owner->issue(decoded->error(), token_);
    }

    // Ends the logical stream.  A failure the transport reported is an issue
    // like any other, so the Domain reads why the stream ended rather than
    // only that it did.
    void schedule() noexcept override {
        auto self = ::std::static_pointer_cast<CameraServiceStreamFramesStreamConnection>(shared_from_this());
        runtime_->post_callbacks(::std::shared_ptr<::rosa::detail::CallbackTask>(self, self.get()));
    }
    void cancelTransport() noexcept override {
        context_.TryCancel();
    }
    void deliverGap() override {
        if (auto owner = owner_.lock())
            if (!owner->isClosing())
                owner->gap(token_);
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
                    if (delivered_)
                        owner->gap(token_);
                } else if (!owner->isClosing() && !status_.ok()) {
                    owner->transportFailure(map_transport_status(status_.error_code(), status_.error_message()),
                                            token_);
                    if (delivered_)
                        owner->gap(token_);
                }
            });
            owner->close(token_);
            owner->finish(this);
        }
    }

    ::std::weak_ptr<CameraServiceStreamFramesStream> owner_;
    ::std::shared_ptr<::rosa::hardware::grpc::CameraService::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    Phase phase_ = Phase::kStarting;
    bool delivered_ = false;
    const uint64_t token_;
    ::grpc::ClientContext context_;
    ::rosa::hardware::grpc::CameraServiceStreamFramesRequest request_;
    ::rosa::hardware::grpc::CameraServiceStreamFramesNotification notification_;
    ::grpc::Status status_;
    ::std::unique_ptr<::grpc::ClientAsyncReader<::rosa::hardware::grpc::CameraServiceStreamFramesNotification>> reader_;
};

inline void CameraServiceStreamFramesStream::start(uint64_t token) {
    if (isClosing()) {
        close();
        return;
    }
    ::std::shared_ptr<CameraServiceStreamFramesStreamConnection> connection, retired;
    {
        ::std::lock_guard<::std::mutex> lock(mutex_);
        if (sink_.session() != token)
            return;
        if (connection_ && connection_->token() == token)
            return;
        retired = ::std::move(connection_);
        connection = ::std::make_shared<CameraServiceStreamFramesStreamConnection>(shared_from_this(), stub_, runtime_,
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

inline void CameraServiceStreamFramesStream::stop(uint64_t token) {
    ::std::shared_ptr<CameraServiceStreamFramesStreamConnection> retired;
    {
        ::std::lock_guard<::std::mutex> lock(mutex_);
        if (!connection_ || (token && connection_->token() != token))
            return;
        retired = ::std::move(connection_);
    }
    retired->cancel();
}

inline void CameraServiceStreamFramesStream::close() noexcept {
    closed_.store(true);
    ::std::shared_ptr<CameraServiceStreamFramesStreamConnection> active;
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
class CameraServiceObserveStreamSettingsStream final
    : public ::std::enable_shared_from_this<CameraServiceObserveStreamSettingsStream>,
      public ClientResource {
   public:
    using decltype_issue = ::rosa::Issue<::rosa::TransportError>;
    CameraServiceObserveStreamSettingsStream(const ::std::shared_ptr<::rosa::hardware::grpc::CameraService::Stub>& stub,
                                             const ::std::shared_ptr<RemoteRuntime>& runtime,
                                             const ::std::shared_ptr<ClientResources>& calls, ::std::string cameraId,
                                             ::std::string streamId)
        : stub_(stub),
          runtime_(runtime),
          calls_(calls),
          request_(encodeCameraServiceObserveStreamSettingsRequest(
              CameraServiceObserveStreamSettingsRequestArguments{cameraId, streamId})) {
    }

    // A handle that goes away takes its stream with it: a connection left
    // open would outlive the Domain handle it was feeding, and the
    // operation that reads it would still be holding a subscriber that is
    // gone.
    ~CameraServiceObserveStreamSettingsStream() {
        stop();
    }

    // Installs the observer that opens and closes the connection.  It is a
    // separate step because it needs a shared pointer to this state, which
    // a constructor does not have.
    void attach() {
        sink_.onSessionSubscribers([weak = ::std::weak_ptr<CameraServiceObserveStreamSettingsStream>(
                                        shared_from_this())](size_t count, uint64_t token) {
            if (auto self = weak.lock())
                self->onSubscribers(count, token);
        });
        calls_->add_resource(shared_from_this());
    }

    // The handle keeps this state alive: a capability a method
    // returned has no other owner once the call that built it returned,
    // and a handle whose state died under it would be a handle that
    // silently stopped delivering.
    ::rosa::StateView<::rosa::hardware::StreamSettings, ::rosa::Issue<::rosa::TransportError>> handle() {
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

    void publish(
        ::rosa::StateSnapshot<::rosa::hardware::StreamSettings, ::rosa::Issue<::rosa::TransportError>> snapshot,
        uint64_t token) {
        sink_.publish(::std::move(snapshot), token);
    }

    // Whether `connection` is still the one this handle is fed from.  A
    // frame that arrives for a replaced connection is dropped rather than
    // delivered to the subscribers of its successor.
    bool isCurrent(const CameraServiceObserveStreamSettingsStreamConnection* connection) {
        ::std::lock_guard<::std::mutex> lock(mutex_);
        return connection_.get() == connection;
    }

    // Drops the connection a completed or cancelled stream leaves behind.
    void finish(const CameraServiceObserveStreamSettingsStreamConnection* connection) {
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
    ::std::shared_ptr<::rosa::hardware::grpc::CameraService::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    ::std::shared_ptr<ClientResources> calls_;
    ::std::atomic<bool> closed_{false};
    ::rosa::hardware::grpc::CameraServiceObserveStreamSettingsRequest request_;
    ::rosa::detail::RemoteStateSource<::rosa::hardware::StreamSettings, ::rosa::Issue<::rosa::TransportError>> sink_;
    ::std::mutex mutex_;
    ::std::shared_ptr<CameraServiceObserveStreamSettingsStreamConnection> connection_;
};

// One connection of one capability.
//
// It is registered with the runtime for as long as it is in flight, so a
// completion always finds it, and it only writes to the Domain handle
// while it is still the connection that handle is fed from.
class CameraServiceObserveStreamSettingsStreamConnection final
    : public CompletionHandler,
      public ::rosa::detail::RemoteDispatch<::rosa::hardware::grpc::CameraServiceObserveStreamSettingsNotification> {
   public:
    CameraServiceObserveStreamSettingsStreamConnection(
        const ::std::shared_ptr<CameraServiceObserveStreamSettingsStream>& owner,
        const ::std::shared_ptr<::rosa::hardware::grpc::CameraService::Stub>& stub,
        const ::std::shared_ptr<RemoteRuntime>& runtime,
        ::rosa::hardware::grpc::CameraServiceObserveStreamSettingsRequest request, uint64_t token)
        : ::rosa::detail::RemoteDispatch<::rosa::hardware::grpc::CameraServiceObserveStreamSettingsNotification>(false),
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
        reader_ = stub_->PrepareAsyncObserveStreamSettings(&context_, request_, runtime_->client_queue());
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
    void deliver(::rosa::hardware::grpc::CameraServiceObserveStreamSettingsNotification notification) override {
        // A frame this side cannot represent is a lost frame, not the end of
        // the stream: the frames after it are still readable, so only the loss
        // is reported.
        auto owner = owner_.lock();
        if (!owner || !owner->isCurrent(this) || owner->isClosing())
            return;
        auto decoded = decodeCameraServiceObserveStreamSettingsNotification(notification);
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
        auto self = ::std::static_pointer_cast<CameraServiceObserveStreamSettingsStreamConnection>(shared_from_this());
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

    ::std::weak_ptr<CameraServiceObserveStreamSettingsStream> owner_;
    ::std::shared_ptr<::rosa::hardware::grpc::CameraService::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    Phase phase_ = Phase::kStarting;
    bool delivered_ = false;
    const uint64_t token_;
    ::grpc::ClientContext context_;
    ::rosa::hardware::grpc::CameraServiceObserveStreamSettingsRequest request_;
    ::rosa::hardware::grpc::CameraServiceObserveStreamSettingsNotification notification_;
    ::grpc::Status status_;
    ::std::unique_ptr<::grpc::ClientAsyncReader<::rosa::hardware::grpc::CameraServiceObserveStreamSettingsNotification>>
        reader_;
};

inline void CameraServiceObserveStreamSettingsStream::start(uint64_t token) {
    if (isClosing()) {
        close();
        return;
    }
    ::std::shared_ptr<CameraServiceObserveStreamSettingsStreamConnection> connection, retired;
    {
        ::std::lock_guard<::std::mutex> lock(mutex_);
        if (sink_.session() != token)
            return;
        if (connection_ && connection_->token() == token)
            return;
        retired = ::std::move(connection_);
        connection = ::std::make_shared<CameraServiceObserveStreamSettingsStreamConnection>(shared_from_this(), stub_,
                                                                                            runtime_, request_, token);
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

inline void CameraServiceObserveStreamSettingsStream::stop(uint64_t token) {
    ::std::shared_ptr<CameraServiceObserveStreamSettingsStreamConnection> retired;
    {
        ::std::lock_guard<::std::mutex> lock(mutex_);
        if (!connection_ || (token && connection_->token() != token))
            return;
        retired = ::std::move(connection_);
    }
    retired->cancel();
}

inline void CameraServiceObserveStreamSettingsStream::close() noexcept {
    closed_.store(true);
    ::std::shared_ptr<CameraServiceObserveStreamSettingsStreamConnection> active;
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
class CameraServiceObserveCalibrationStream final
    : public ::std::enable_shared_from_this<CameraServiceObserveCalibrationStream>,
      public ClientResource {
   public:
    using decltype_issue = ::rosa::Issue<::rosa::TransportError>;
    CameraServiceObserveCalibrationStream(const ::std::shared_ptr<::rosa::hardware::grpc::CameraService::Stub>& stub,
                                          const ::std::shared_ptr<RemoteRuntime>& runtime,
                                          const ::std::shared_ptr<ClientResources>& calls, ::std::string cameraId,
                                          ::std::string streamId)
        : stub_(stub),
          runtime_(runtime),
          calls_(calls),
          request_(encodeCameraServiceObserveCalibrationRequest(
              CameraServiceObserveCalibrationRequestArguments{cameraId, streamId})) {
    }

    // A handle that goes away takes its stream with it: a connection left
    // open would outlive the Domain handle it was feeding, and the
    // operation that reads it would still be holding a subscriber that is
    // gone.
    ~CameraServiceObserveCalibrationStream() {
        stop();
    }

    // Installs the observer that opens and closes the connection.  It is a
    // separate step because it needs a shared pointer to this state, which
    // a constructor does not have.
    void attach() {
        sink_.onSessionSubscribers([weak = ::std::weak_ptr<CameraServiceObserveCalibrationStream>(shared_from_this())](
                                       size_t count, uint64_t token) {
            if (auto self = weak.lock())
                self->onSubscribers(count, token);
        });
        calls_->add_resource(shared_from_this());
    }

    // The handle keeps this state alive: a capability a method
    // returned has no other owner once the call that built it returned,
    // and a handle whose state died under it would be a handle that
    // silently stopped delivering.
    ::rosa::StateView<::rosa::hardware::CameraCalibration, ::rosa::Issue<::rosa::TransportError>> handle() {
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

    void publish(
        ::rosa::StateSnapshot<::rosa::hardware::CameraCalibration, ::rosa::Issue<::rosa::TransportError>> snapshot,
        uint64_t token) {
        sink_.publish(::std::move(snapshot), token);
    }

    // Whether `connection` is still the one this handle is fed from.  A
    // frame that arrives for a replaced connection is dropped rather than
    // delivered to the subscribers of its successor.
    bool isCurrent(const CameraServiceObserveCalibrationStreamConnection* connection) {
        ::std::lock_guard<::std::mutex> lock(mutex_);
        return connection_.get() == connection;
    }

    // Drops the connection a completed or cancelled stream leaves behind.
    void finish(const CameraServiceObserveCalibrationStreamConnection* connection) {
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
    ::std::shared_ptr<::rosa::hardware::grpc::CameraService::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    ::std::shared_ptr<ClientResources> calls_;
    ::std::atomic<bool> closed_{false};
    ::rosa::hardware::grpc::CameraServiceObserveCalibrationRequest request_;
    ::rosa::detail::RemoteStateSource<::rosa::hardware::CameraCalibration, ::rosa::Issue<::rosa::TransportError>> sink_;
    ::std::mutex mutex_;
    ::std::shared_ptr<CameraServiceObserveCalibrationStreamConnection> connection_;
};

// One connection of one capability.
//
// It is registered with the runtime for as long as it is in flight, so a
// completion always finds it, and it only writes to the Domain handle
// while it is still the connection that handle is fed from.
class CameraServiceObserveCalibrationStreamConnection final
    : public CompletionHandler,
      public ::rosa::detail::RemoteDispatch<::rosa::hardware::grpc::CameraServiceObserveCalibrationNotification> {
   public:
    CameraServiceObserveCalibrationStreamConnection(
        const ::std::shared_ptr<CameraServiceObserveCalibrationStream>& owner,
        const ::std::shared_ptr<::rosa::hardware::grpc::CameraService::Stub>& stub,
        const ::std::shared_ptr<RemoteRuntime>& runtime,
        ::rosa::hardware::grpc::CameraServiceObserveCalibrationRequest request, uint64_t token)
        : ::rosa::detail::RemoteDispatch<::rosa::hardware::grpc::CameraServiceObserveCalibrationNotification>(false),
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
        reader_ = stub_->PrepareAsyncObserveCalibration(&context_, request_, runtime_->client_queue());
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
    void deliver(::rosa::hardware::grpc::CameraServiceObserveCalibrationNotification notification) override {
        // A frame this side cannot represent is a lost frame, not the end of
        // the stream: the frames after it are still readable, so only the loss
        // is reported.
        auto owner = owner_.lock();
        if (!owner || !owner->isCurrent(this) || owner->isClosing())
            return;
        auto decoded = decodeCameraServiceObserveCalibrationNotification(notification);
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
        auto self = ::std::static_pointer_cast<CameraServiceObserveCalibrationStreamConnection>(shared_from_this());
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

    ::std::weak_ptr<CameraServiceObserveCalibrationStream> owner_;
    ::std::shared_ptr<::rosa::hardware::grpc::CameraService::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    Phase phase_ = Phase::kStarting;
    bool delivered_ = false;
    const uint64_t token_;
    ::grpc::ClientContext context_;
    ::rosa::hardware::grpc::CameraServiceObserveCalibrationRequest request_;
    ::rosa::hardware::grpc::CameraServiceObserveCalibrationNotification notification_;
    ::grpc::Status status_;
    ::std::unique_ptr<::grpc::ClientAsyncReader<::rosa::hardware::grpc::CameraServiceObserveCalibrationNotification>>
        reader_;
};

inline void CameraServiceObserveCalibrationStream::start(uint64_t token) {
    if (isClosing()) {
        close();
        return;
    }
    ::std::shared_ptr<CameraServiceObserveCalibrationStreamConnection> connection, retired;
    {
        ::std::lock_guard<::std::mutex> lock(mutex_);
        if (sink_.session() != token)
            return;
        if (connection_ && connection_->token() == token)
            return;
        retired = ::std::move(connection_);
        connection = ::std::make_shared<CameraServiceObserveCalibrationStreamConnection>(shared_from_this(), stub_,
                                                                                         runtime_, request_, token);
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

inline void CameraServiceObserveCalibrationStream::stop(uint64_t token) {
    ::std::shared_ptr<CameraServiceObserveCalibrationStreamConnection> retired;
    {
        ::std::lock_guard<::std::mutex> lock(mutex_);
        if (!connection_ || (token && connection_->token() != token))
            return;
        retired = ::std::move(connection_);
    }
    retired->cancel();
}

inline void CameraServiceObserveCalibrationStream::close() noexcept {
    closed_.store(true);
    ::std::shared_ptr<CameraServiceObserveCalibrationStreamConnection> active;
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
struct CameraServiceGrpcProxy::Impl final {
    Impl(::std::shared_ptr<::grpc::Channel> channel, ::std::shared_ptr<RemoteRuntime> runtime,
         ::std::shared_ptr<ClientResources> calls)
        : channel_(::std::move(channel)),
          stub_(::rosa::hardware::grpc::CameraService::NewStub(channel_)),
          runtime_(::std::move(runtime)),
          calls_(::std::move(calls)) {
    }

    ::std::shared_ptr<::grpc::Channel> channel_;
    ::std::shared_ptr<::rosa::hardware::grpc::CameraService::Stub> stub_;
    ::std::shared_ptr<RemoteRuntime> runtime_;
    ::std::shared_ptr<ClientResources> calls_;
};

CameraServiceGrpcProxy::CameraServiceGrpcProxy(::std::shared_ptr<::grpc::Channel> channel,
                                               ::std::shared_ptr<RemoteRuntime> runtime)
    : CameraServiceGrpcProxy(channel, runtime, ::std::make_shared<ClientResources>(runtime->max_client_unary())) {
}

CameraServiceGrpcProxy::CameraServiceGrpcProxy(::std::shared_ptr<::grpc::Channel> channel,
                                               ::std::shared_ptr<RemoteRuntime> runtime,
                                               ::std::shared_ptr<ClientResources> calls)
    : impl_(::std::make_unique<Impl>(::std::move(channel), ::std::move(runtime), ::std::move(calls))) {
    if (impl_->runtime_->client_queue() == nullptr) {
        throw ::std::invalid_argument("a proxy needs a runtime with a client completion queue");
    }
}

// The capabilities are owned by the shared states this drops, and each of
// those cancels its own connection on the way out.
CameraServiceGrpcProxy::~CameraServiceGrpcProxy() {
    impl_->calls_->close_unary();
}

::async::task<
    ::tl::expected<::std::vector<::rosa::hardware::CameraDeviceInfo>, ::rosa::Failure<::rosa::TransportError>>>
CameraServiceGrpcProxy::listCameras() {
    const CameraServiceListCamerasRequestArguments arguments;
    auto call = ::std::make_shared<CameraServiceListCamerasCall>(
        impl_->stub_, impl_->runtime_, encodeCameraServiceListCamerasRequest(arguments), impl_->calls_);
    impl_->runtime_->retain_handler(call);
    return call->start();
}

::async::task<::tl::expected<::std::vector<::std::string>, ::rosa::Failure<::rosa::TransportError>>>
CameraServiceGrpcProxy::listCameraIds() {
    const CameraServiceListCameraIdsRequestArguments arguments;
    auto call = ::std::make_shared<CameraServiceListCameraIdsCall>(
        impl_->stub_, impl_->runtime_, encodeCameraServiceListCameraIdsRequest(arguments), impl_->calls_);
    impl_->runtime_->retain_handler(call);
    return call->start();
}

::async::task<
    ::tl::expected<::tl::optional<::rosa::hardware::CameraDeviceInfo>, ::rosa::Failure<::rosa::TransportError>>>
CameraServiceGrpcProxy::getDeviceInfo(::std::string cameraId) {
    CameraServiceGetDeviceInfoRequestArguments arguments;
    arguments.cameraId = cameraId;
    auto call = ::std::make_shared<CameraServiceGetDeviceInfoCall>(
        impl_->stub_, impl_->runtime_, encodeCameraServiceGetDeviceInfoRequest(arguments), impl_->calls_);
    impl_->runtime_->retain_handler(call);
    return call->start();
}

::async::task<::tl::expected<void, ::rosa::Failure<::rosa::hardware::CameraControlError, ::rosa::TransportError>>>
CameraServiceGrpcProxy::open(::std::string cameraId) {
    CameraServiceOpenRequestArguments arguments;
    arguments.cameraId = cameraId;
    auto call = ::std::make_shared<CameraServiceOpenCall>(impl_->stub_, impl_->runtime_,
                                                          encodeCameraServiceOpenRequest(arguments), impl_->calls_);
    impl_->runtime_->retain_handler(call);
    return call->start();
}

::async::task<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>> CameraServiceGrpcProxy::close(
    ::std::string cameraId) {
    CameraServiceCloseRequestArguments arguments;
    arguments.cameraId = cameraId;
    auto call = ::std::make_shared<CameraServiceCloseCall>(impl_->stub_, impl_->runtime_,
                                                           encodeCameraServiceCloseRequest(arguments), impl_->calls_);
    impl_->runtime_->retain_handler(call);
    return call->start();
}

::rosa::StateView<::rosa::hardware::CameraStatus, ::rosa::Issue<::rosa::TransportError>>
CameraServiceGrpcProxy::observeStatus(::std::string cameraId) {
    auto state =
        ::std::make_shared<CameraServiceObserveStatusStream>(impl_->stub_, impl_->runtime_, impl_->calls_, cameraId);
    state->attach();
    return state->handle();
}

::async::task<::tl::expected<void, ::rosa::Failure<::rosa::hardware::StreamControlError, ::rosa::TransportError>>>
CameraServiceGrpcProxy::startStreams(::std::string cameraId, ::std::vector<::std::string> streamIds) {
    CameraServiceStartStreamsRequestArguments arguments;
    arguments.cameraId = cameraId;
    arguments.streamIds = streamIds;
    auto call = ::std::make_shared<CameraServiceStartStreamsCall>(
        impl_->stub_, impl_->runtime_, encodeCameraServiceStartStreamsRequest(arguments), impl_->calls_);
    impl_->runtime_->retain_handler(call);
    return call->start();
}

::async::task<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>> CameraServiceGrpcProxy::stopStreams(
    ::std::string cameraId, ::std::vector<::std::string> streamIds) {
    CameraServiceStopStreamsRequestArguments arguments;
    arguments.cameraId = cameraId;
    arguments.streamIds = streamIds;
    auto call = ::std::make_shared<CameraServiceStopStreamsCall>(
        impl_->stub_, impl_->runtime_, encodeCameraServiceStopStreamsRequest(arguments), impl_->calls_);
    impl_->runtime_->retain_handler(call);
    return call->start();
}

::async::task<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>> CameraServiceGrpcProxy::stopAllStreams(
    ::std::string cameraId) {
    CameraServiceStopAllStreamsRequestArguments arguments;
    arguments.cameraId = cameraId;
    auto call = ::std::make_shared<CameraServiceStopAllStreamsCall>(
        impl_->stub_, impl_->runtime_, encodeCameraServiceStopAllStreamsRequest(arguments), impl_->calls_);
    impl_->runtime_->retain_handler(call);
    return call->start();
}

::async::task<::tl::expected<::rosa::hardware::CameraFrame,
                             ::rosa::Failure<::rosa::hardware::CaptureError, ::rosa::TransportError>>>
CameraServiceGrpcProxy::captureFrame(::std::string cameraId, ::std::string streamId) {
    CameraServiceCaptureFrameRequestArguments arguments;
    arguments.cameraId = cameraId;
    arguments.streamId = streamId;
    auto call = ::std::make_shared<CameraServiceCaptureFrameCall>(
        impl_->stub_, impl_->runtime_, encodeCameraServiceCaptureFrameRequest(arguments), impl_->calls_);
    impl_->runtime_->retain_handler(call);
    return call->start();
}

::async::task<::tl::expected<::std::vector<::rosa::hardware::CameraFrame>,
                             ::rosa::Failure<::rosa::hardware::CaptureError, ::rosa::TransportError>>>
CameraServiceGrpcProxy::captureFrames(::std::string cameraId, ::std::vector<::std::string> streamIds) {
    CameraServiceCaptureFramesRequestArguments arguments;
    arguments.cameraId = cameraId;
    arguments.streamIds = streamIds;
    auto call = ::std::make_shared<CameraServiceCaptureFramesCall>(
        impl_->stub_, impl_->runtime_, encodeCameraServiceCaptureFramesRequest(arguments), impl_->calls_);
    impl_->runtime_->retain_handler(call);
    return call->start();
}

::rosa::EventStream<::rosa::hardware::CameraFrame, ::rosa::Issue<::rosa::TransportError>>
CameraServiceGrpcProxy::streamFrames(::std::string cameraId, ::std::string streamId) {
    auto state = ::std::make_shared<CameraServiceStreamFramesStream>(impl_->stub_, impl_->runtime_, impl_->calls_,
                                                                     cameraId, streamId);
    state->attach();
    return state->handle();
}

::async::task<::tl::expected<::std::vector<::rosa::hardware::StreamProfile>, ::rosa::Failure<::rosa::TransportError>>>
CameraServiceGrpcProxy::listSupportedStreamProfiles(::std::string cameraId) {
    CameraServiceListSupportedStreamProfilesRequestArguments arguments;
    arguments.cameraId = cameraId;
    auto call = ::std::make_shared<CameraServiceListSupportedStreamProfilesCall>(
        impl_->stub_, impl_->runtime_, encodeCameraServiceListSupportedStreamProfilesRequest(arguments), impl_->calls_);
    impl_->runtime_->retain_handler(call);
    return call->start();
}

::async::task<::tl::expected<::tl::optional<::rosa::hardware::StreamProfile>, ::rosa::Failure<::rosa::TransportError>>>
CameraServiceGrpcProxy::getStreamProfile(::std::string cameraId, ::std::string streamId) {
    CameraServiceGetStreamProfileRequestArguments arguments;
    arguments.cameraId = cameraId;
    arguments.streamId = streamId;
    auto call = ::std::make_shared<CameraServiceGetStreamProfileCall>(
        impl_->stub_, impl_->runtime_, encodeCameraServiceGetStreamProfileRequest(arguments), impl_->calls_);
    impl_->runtime_->retain_handler(call);
    return call->start();
}

::async::task<::tl::expected<void, ::rosa::Failure<::rosa::hardware::StreamProfileError, ::rosa::TransportError>>>
CameraServiceGrpcProxy::setStreamProfile(::std::string cameraId, ::rosa::hardware::StreamProfile profile) {
    CameraServiceSetStreamProfileRequestArguments arguments;
    arguments.cameraId = cameraId;
    arguments.profile = profile;
    auto call = ::std::make_shared<CameraServiceSetStreamProfileCall>(
        impl_->stub_, impl_->runtime_, encodeCameraServiceSetStreamProfileRequest(arguments), impl_->calls_);
    impl_->runtime_->retain_handler(call);
    return call->start();
}

::rosa::StateView<::rosa::hardware::StreamSettings, ::rosa::Issue<::rosa::TransportError>>
CameraServiceGrpcProxy::observeStreamSettings(::std::string cameraId, ::std::string streamId) {
    auto state = ::std::make_shared<CameraServiceObserveStreamSettingsStream>(impl_->stub_, impl_->runtime_,
                                                                              impl_->calls_, cameraId, streamId);
    state->attach();
    return state->handle();
}

::async::task<::tl::expected<void, ::rosa::Failure<::rosa::hardware::StreamSettingsError, ::rosa::TransportError>>>
CameraServiceGrpcProxy::setStreamSettings(::std::string cameraId, ::rosa::hardware::StreamSettings settings) {
    CameraServiceSetStreamSettingsRequestArguments arguments;
    arguments.cameraId = cameraId;
    arguments.settings = settings;
    auto call = ::std::make_shared<CameraServiceSetStreamSettingsCall>(
        impl_->stub_, impl_->runtime_, encodeCameraServiceSetStreamSettingsRequest(arguments), impl_->calls_);
    impl_->runtime_->retain_handler(call);
    return call->start();
}

::async::task<
    ::tl::expected<::std::vector<::rosa::hardware::CameraCalibration>, ::rosa::Failure<::rosa::TransportError>>>
CameraServiceGrpcProxy::listCalibrations(::std::string cameraId) {
    CameraServiceListCalibrationsRequestArguments arguments;
    arguments.cameraId = cameraId;
    auto call = ::std::make_shared<CameraServiceListCalibrationsCall>(
        impl_->stub_, impl_->runtime_, encodeCameraServiceListCalibrationsRequest(arguments), impl_->calls_);
    impl_->runtime_->retain_handler(call);
    return call->start();
}

::rosa::StateView<::rosa::hardware::CameraCalibration, ::rosa::Issue<::rosa::TransportError>>
CameraServiceGrpcProxy::observeCalibration(::std::string cameraId, ::std::string streamId) {
    auto state = ::std::make_shared<CameraServiceObserveCalibrationStream>(impl_->stub_, impl_->runtime_, impl_->calls_,
                                                                           cameraId, streamId);
    state->attach();
    return state->handle();
}

::async::task<::tl::expected<void, ::rosa::Failure<::rosa::hardware::CalibrationError, ::rosa::TransportError>>>
CameraServiceGrpcProxy::setCalibration(::std::string cameraId, ::rosa::hardware::CameraCalibration calibration) {
    CameraServiceSetCalibrationRequestArguments arguments;
    arguments.cameraId = cameraId;
    arguments.calibration = calibration;
    auto call = ::std::make_shared<CameraServiceSetCalibrationCall>(
        impl_->stub_, impl_->runtime_, encodeCameraServiceSetCalibrationRequest(arguments), impl_->calls_);
    impl_->runtime_->retain_handler(call);
    return call->start();
}

} // namespace rosa::hardware::detail
