// ts2x-generated: DO NOT EDIT.
#pragma once

#include <grpcpp/grpcpp.h>

#include <memory>
#include <utility>

#include "rosa/hardware/Imu.h"
#include "rosa/hardware/detail/HardwareRemoteRuntime.h"

namespace rosa::hardware::detail {

class ImuSensorServiceGrpcClient;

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
class ImuSensorServiceGrpcProxy final : public ::rosa::hardware::ImuSensorService {
   public:
    ImuSensorServiceGrpcProxy(::std::shared_ptr<::grpc::Channel> channel, ::std::shared_ptr<RemoteRuntime> runtime);
    ImuSensorServiceGrpcProxy(const ImuSensorServiceGrpcProxy&) = delete;
    ImuSensorServiceGrpcProxy& operator=(const ImuSensorServiceGrpcProxy&) = delete;
    ImuSensorServiceGrpcProxy(ImuSensorServiceGrpcProxy&&) = delete;
    ImuSensorServiceGrpcProxy& operator=(ImuSensorServiceGrpcProxy&&) = delete;
    ~ImuSensorServiceGrpcProxy() override;

    ::async::task<
        ::tl::expected<::std::vector<::rosa::hardware::ImuDeviceInfo>, ::rosa::Failure<::rosa::TransportError>>>
    listSensors() override;

    ::async::task<::tl::expected<::std::vector<::std::string>, ::rosa::Failure<::rosa::TransportError>>> listSensorIds()
        override;

    ::async::task<
        ::tl::expected<::tl::optional<::rosa::hardware::ImuDeviceInfo>, ::rosa::Failure<::rosa::TransportError>>>
    getDeviceInfo(::std::string sensorId) override;

    ::rosa::EventStream<::rosa::hardware::ImuMeasurement, ::rosa::Issue<::rosa::TransportError>> subscribeMeasurements(
        ::std::string sensorId) override;

    ::async::task<
        ::tl::expected<::tl::optional<::rosa::hardware::ImuMeasurement>, ::rosa::Failure<::rosa::TransportError>>>
    getLatestMeasurement(::std::string sensorId) override;

    ::rosa::StateView<::rosa::hardware::ImuSensorStatus, ::rosa::Issue<::rosa::TransportError>> observeStatus(
        ::std::string sensorId) override;

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::hardware::ImuCalibrationError, ::rosa::TransportError>>>
    calibrateZeroBias(::std::string sensorId, ::std::chrono::duration<int64_t, ::std::nano> duration) override;

   private:
    friend class ImuSensorServiceGrpcClient;
    ImuSensorServiceGrpcProxy(::std::shared_ptr<::grpc::Channel> channel, ::std::shared_ptr<RemoteRuntime> runtime,
                              ::std::shared_ptr<ClientResources> calls);

    // One shared state per capability, each of which owns the Domain handle
    // a subscriber holds and the connection that feeds it.
    struct Impl;
    ::std::unique_ptr<Impl> impl_;
};

// Owns calls and capability sources while borrowing host resources. Retained proxies remain safe after close.
class ImuSensorServiceGrpcClient final {
   public:
    ImuSensorServiceGrpcClient(::std::shared_ptr<::grpc::Channel> channel, ::std::shared_ptr<RemoteRuntime> runtime)
        : calls_(::std::make_shared<ClientResources>(runtime->max_client_unary())),
          proxy_(new ImuSensorServiceGrpcProxy(::std::move(channel), ::std::move(runtime), calls_)) {
    }
    ~ImuSensorServiceGrpcClient() {
        close();
    }
    ImuSensorServiceGrpcClient(const ImuSensorServiceGrpcClient&) = delete;
    ImuSensorServiceGrpcClient& operator=(const ImuSensorServiceGrpcClient&) = delete;
    ::std::shared_ptr<ImuSensorServiceGrpcProxy> proxy() const {
        return proxy_;
    }
    void close() noexcept {
        calls_->close();
    }

   private:
    ::std::shared_ptr<ClientResources> calls_;
    ::std::shared_ptr<ImuSensorServiceGrpcProxy> proxy_;
};

} // namespace rosa::hardware::detail
