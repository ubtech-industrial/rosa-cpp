// ts2x-generated: DO NOT EDIT.
#pragma once

#include <grpcpp/grpcpp.h>

#include <memory>
#include <utility>

#include "rosa/hardware/Chassis.h"
#include "rosa/hardware/detail/HardwareRemoteRuntime.h"

namespace rosa::hardware::detail {

class ChassisGrpcClient;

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
class ChassisGrpcProxy final : public ::rosa::hardware::Chassis {
   public:
    ChassisGrpcProxy(::std::shared_ptr<::grpc::Channel> channel, ::std::shared_ptr<RemoteRuntime> runtime);
    ChassisGrpcProxy(const ChassisGrpcProxy&) = delete;
    ChassisGrpcProxy& operator=(const ChassisGrpcProxy&) = delete;
    ChassisGrpcProxy(ChassisGrpcProxy&&) = delete;
    ChassisGrpcProxy& operator=(ChassisGrpcProxy&&) = delete;
    ~ChassisGrpcProxy() override;

    ::async::task<::tl::expected<::rosa::hardware::ChassisDeviceInfo, ::rosa::Failure<::rosa::TransportError>>>
    getDeviceInfo() override;

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::hardware::DriveError, ::rosa::TransportError>>> drive(
        ::rosa::hardware::ChassisVelocity velocity,
        ::tl::optional<::std::chrono::duration<int64_t, ::std::nano>> watchdogTimeout) override;

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>> stop() override;

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::hardware::FreeDriveError, ::rosa::TransportError>>>
    enterFreeDrive() override;

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::hardware::ParkError, ::rosa::TransportError>>> park()
        override;

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>> estop() override;

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::hardware::ResetEstopError, ::rosa::TransportError>>>
    resetEstop() override;

    ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::hardware::ResetOdometryError, ::rosa::TransportError>>>
    resetOdometry(::tl::optional<::rosa::geometry::Pose> newPose) override;

    ::rosa::StateView<::rosa::hardware::ChassisStatus, ::rosa::Issue<::rosa::TransportError>> observeStatus() override;

    ::rosa::StateView<::rosa::hardware::Odometry, ::rosa::Issue<::rosa::TransportError>> observeOdometry() override;

   private:
    friend class ChassisGrpcClient;
    ChassisGrpcProxy(::std::shared_ptr<::grpc::Channel> channel, ::std::shared_ptr<RemoteRuntime> runtime,
                     ::std::shared_ptr<ClientResources> calls);

    // One shared state per capability, each of which owns the Domain handle
    // a subscriber holds and the connection that feeds it.
    struct Impl;
    ::std::unique_ptr<Impl> impl_;
};

// Owns calls and capability sources while borrowing host resources. Retained proxies remain safe after close.
class ChassisGrpcClient final {
   public:
    ChassisGrpcClient(::std::shared_ptr<::grpc::Channel> channel, ::std::shared_ptr<RemoteRuntime> runtime)
        : calls_(::std::make_shared<ClientResources>(runtime->max_client_unary())),
          proxy_(new ChassisGrpcProxy(::std::move(channel), ::std::move(runtime), calls_)) {
    }
    ~ChassisGrpcClient() {
        close();
    }
    ChassisGrpcClient(const ChassisGrpcClient&) = delete;
    ChassisGrpcClient& operator=(const ChassisGrpcClient&) = delete;
    ::std::shared_ptr<ChassisGrpcProxy> proxy() const {
        return proxy_;
    }
    void close() noexcept {
        calls_->close();
    }

   private:
    ::std::shared_ptr<ClientResources> calls_;
    ::std::shared_ptr<ChassisGrpcProxy> proxy_;
};

} // namespace rosa::hardware::detail
