// ts2x-generated: DO NOT EDIT.
#pragma once

#include <grpcpp/grpcpp.h>

#include <memory>
#include <utility>

#include "rosa/hardware/Camera.h"
#include "rosa/hardware/detail/HardwareRemoteRuntime.h"

namespace rosa::hardware::detail {

class CameraServiceGrpcClient;

// The client half of a Remote binding.
//
// It implements the Domain interface over the channel it is given and
// the runtime whose event loop delivers its completions.  It creates no
// channel, starts no server and holds no thread: the connection, the
// queues and the executor belong to the caller, and so does driving them.
//
// A capability is opened by its first subscriber and cancelled by its
// last, so a proxy that is built and never subscribed to issues no RPC.
// Destruction cancels this proxy's unary calls. Capability
// handles independently retain their sources and active subscriptions.
class CameraServiceGrpcProxy final : public ::rosa::hardware::CameraService {
   public:
    CameraServiceGrpcProxy(::std::shared_ptr<::grpc::Channel> channel, ::std::shared_ptr<RemoteRuntime> runtime);
    CameraServiceGrpcProxy(const CameraServiceGrpcProxy&) = delete;
    CameraServiceGrpcProxy& operator=(const CameraServiceGrpcProxy&) = delete;
    CameraServiceGrpcProxy(CameraServiceGrpcProxy&&) = delete;
    CameraServiceGrpcProxy& operator=(CameraServiceGrpcProxy&&) = delete;
    ~CameraServiceGrpcProxy() override;

    ::async::task<
        ::tl::expected<::std::vector<::rosa::hardware::CameraDeviceInfo>, ::rosa::Failure<::rosa::TransportError>>>
    listCameras() override;

    ::async::task<::tl::expected<::std::vector<::std::string>, ::rosa::Failure<::rosa::TransportError>>> listCameraIds()
        override;

    ::async::task<
        ::tl::expected<::tl::optional<::rosa::hardware::CameraDeviceInfo>, ::rosa::Failure<::rosa::TransportError>>>
    getDeviceInfo(::std::string cameraId) override;

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::hardware::CameraControlError, ::rosa::TransportError>>>
    open(::std::string cameraId) override;

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>> close(::std::string cameraId) override;

    ::rosa::StateView<::rosa::hardware::CameraStatus, ::rosa::Issue<::rosa::TransportError>> observeStatus(
        ::std::string cameraId) override;

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::hardware::StreamControlError, ::rosa::TransportError>>>
    startStreams(::std::string cameraId, ::std::vector<::std::string> streamIds) override;

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>> stopStreams(
        ::std::string cameraId, ::std::vector<::std::string> streamIds) override;

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>> stopAllStreams(
        ::std::string cameraId) override;

    ::async::task<::tl::expected<::rosa::hardware::CameraFrame,
                                 ::rosa::Failure<::rosa::hardware::CaptureError, ::rosa::TransportError>>>
    captureFrame(::std::string cameraId, ::std::string streamId) override;

    ::async::task<::tl::expected<::std::vector<::rosa::hardware::CameraFrame>,
                                 ::rosa::Failure<::rosa::hardware::CaptureError, ::rosa::TransportError>>>
    captureFrames(::std::string cameraId, ::std::vector<::std::string> streamIds) override;

    ::rosa::EventStream<::rosa::hardware::CameraFrame, ::rosa::Issue<::rosa::TransportError>> streamFrames(
        ::std::string cameraId, ::std::string streamId) override;

    ::async::task<
        ::tl::expected<::std::vector<::rosa::hardware::StreamProfile>, ::rosa::Failure<::rosa::TransportError>>>
    listSupportedStreamProfiles(::std::string cameraId) override;

    ::async::task<
        ::tl::expected<::tl::optional<::rosa::hardware::StreamProfile>, ::rosa::Failure<::rosa::TransportError>>>
    getStreamProfile(::std::string cameraId, ::std::string streamId) override;

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::hardware::StreamProfileError, ::rosa::TransportError>>>
    setStreamProfile(::std::string cameraId, ::rosa::hardware::StreamProfile profile) override;

    ::rosa::StateView<::rosa::hardware::StreamSettings, ::rosa::Issue<::rosa::TransportError>> observeStreamSettings(
        ::std::string cameraId, ::std::string streamId) override;

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::hardware::StreamSettingsError, ::rosa::TransportError>>>
    setStreamSettings(::std::string cameraId, ::rosa::hardware::StreamSettings settings) override;

    ::async::task<
        ::tl::expected<::std::vector<::rosa::hardware::CameraCalibration>, ::rosa::Failure<::rosa::TransportError>>>
    listCalibrations(::std::string cameraId) override;

    ::rosa::StateView<::rosa::hardware::CameraCalibration, ::rosa::Issue<::rosa::TransportError>> observeCalibration(
        ::std::string cameraId, ::std::string streamId) override;

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::hardware::CalibrationError, ::rosa::TransportError>>>
    setCalibration(::std::string cameraId, ::rosa::hardware::CameraCalibration calibration) override;

   private:
    friend class CameraServiceGrpcClient;
    CameraServiceGrpcProxy(::std::shared_ptr<::grpc::Channel> channel, ::std::shared_ptr<RemoteRuntime> runtime,
                           ::std::shared_ptr<ClientResources> calls);

    // One shared state per capability, each of which owns the Domain handle
    // a subscriber holds and the connection that feeds it.
    struct Impl;
    ::std::unique_ptr<Impl> impl_;
};

// Owns calls and capability sources while borrowing host resources. Retained proxies remain safe after close.
class CameraServiceGrpcClient final {
   public:
    CameraServiceGrpcClient(::std::shared_ptr<::grpc::Channel> channel, ::std::shared_ptr<RemoteRuntime> runtime)
        : calls_(::std::make_shared<ClientResources>(runtime->max_client_unary())),
          proxy_(new CameraServiceGrpcProxy(::std::move(channel), ::std::move(runtime), calls_)) {
    }
    ~CameraServiceGrpcClient() {
        close();
    }
    CameraServiceGrpcClient(const CameraServiceGrpcClient&) = delete;
    CameraServiceGrpcClient& operator=(const CameraServiceGrpcClient&) = delete;
    ::std::shared_ptr<CameraServiceGrpcProxy> proxy() const {
        return proxy_;
    }
    void close() noexcept {
        calls_->close();
    }

   private:
    ::std::shared_ptr<ClientResources> calls_;
    ::std::shared_ptr<CameraServiceGrpcProxy> proxy_;
};

} // namespace rosa::hardware::detail
