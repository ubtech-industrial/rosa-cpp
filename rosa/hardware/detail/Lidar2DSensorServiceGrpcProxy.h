// ts2x-generated: DO NOT EDIT.
#pragma once

#include <grpcpp/grpcpp.h>

#include <memory>
#include <utility>

#include "rosa/hardware/Lidar2d.h"
#include "rosa/hardware/detail/HardwareRemoteRuntime.h"

namespace rosa::hardware::detail {

class Lidar2DSensorServiceGrpcClient;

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
class Lidar2DSensorServiceGrpcProxy final : public ::rosa::hardware::Lidar2DSensorService {
   public:
    Lidar2DSensorServiceGrpcProxy(::std::shared_ptr<::grpc::Channel> channel, ::std::shared_ptr<RemoteRuntime> runtime);
    Lidar2DSensorServiceGrpcProxy(const Lidar2DSensorServiceGrpcProxy&) = delete;
    Lidar2DSensorServiceGrpcProxy& operator=(const Lidar2DSensorServiceGrpcProxy&) = delete;
    Lidar2DSensorServiceGrpcProxy(Lidar2DSensorServiceGrpcProxy&&) = delete;
    Lidar2DSensorServiceGrpcProxy& operator=(Lidar2DSensorServiceGrpcProxy&&) = delete;
    ~Lidar2DSensorServiceGrpcProxy() override;

    ::async::task<
        ::tl::expected<::std::vector<::rosa::hardware::Lidar2DDeviceInfo>, ::rosa::Failure<::rosa::TransportError>>>
    listSensors() override;

    ::async::task<::tl::expected<::std::vector<::std::string>, ::rosa::Failure<::rosa::TransportError>>> listSensorIds()
        override;

    ::async::task<
        ::tl::expected<::tl::optional<::rosa::hardware::Lidar2DDeviceInfo>, ::rosa::Failure<::rosa::TransportError>>>
    getDeviceInfo(::std::string sensorId) override;

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::hardware::ScanControlError, ::rosa::TransportError>>>
    startScanning(::std::string sensorId) override;

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>> stopScanning(
        ::std::string sensorId) override;

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::hardware::ScanFrequencyError, ::rosa::TransportError>>>
    setScanFrequency(::std::string sensorId, double frequencyHz) override;

    ::async::task<::tl::expected<::tl::optional<::rosa::hardware::LaserScan>, ::rosa::Failure<::rosa::TransportError>>>
    getLatestScan(::std::string sensorId) override;

    ::rosa::EventStream<::rosa::hardware::LaserScan, ::rosa::Issue<::rosa::TransportError>> subscribeScans(
        ::std::string sensorId) override;

    ::rosa::StateView<::rosa::hardware::Lidar2DStatus, ::rosa::Issue<::rosa::TransportError>> observeStatus(
        ::std::string sensorId) override;

   private:
    friend class Lidar2DSensorServiceGrpcClient;
    Lidar2DSensorServiceGrpcProxy(::std::shared_ptr<::grpc::Channel> channel, ::std::shared_ptr<RemoteRuntime> runtime,
                                  ::std::shared_ptr<ClientResources> calls);

    // One shared state per capability, each of which owns the Domain handle
    // a subscriber holds and the connection that feeds it.
    struct Impl;
    ::std::unique_ptr<Impl> impl_;
};

// Owns calls and capability sources while borrowing host resources. Retained proxies remain safe after close.
class Lidar2DSensorServiceGrpcClient final {
   public:
    Lidar2DSensorServiceGrpcClient(::std::shared_ptr<::grpc::Channel> channel, ::std::shared_ptr<RemoteRuntime> runtime)
        : calls_(::std::make_shared<ClientResources>(runtime->max_client_unary())),
          proxy_(new Lidar2DSensorServiceGrpcProxy(::std::move(channel), ::std::move(runtime), calls_)) {
    }
    ~Lidar2DSensorServiceGrpcClient() {
        close();
    }
    Lidar2DSensorServiceGrpcClient(const Lidar2DSensorServiceGrpcClient&) = delete;
    Lidar2DSensorServiceGrpcClient& operator=(const Lidar2DSensorServiceGrpcClient&) = delete;
    ::std::shared_ptr<Lidar2DSensorServiceGrpcProxy> proxy() const {
        return proxy_;
    }
    void close() noexcept {
        calls_->close();
    }

   private:
    ::std::shared_ptr<ClientResources> calls_;
    ::std::shared_ptr<Lidar2DSensorServiceGrpcProxy> proxy_;
};

} // namespace rosa::hardware::detail
