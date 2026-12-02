#pragma once

#include <atomic>
#include <memory>
#include <mutex>
#include <string>

#include "rosa/EventEmitter.h"
#include "rosa/Subscription.h"
#include "rosa/detail/RemoteStateSource.h"
#include "rosa/hardware/Lidar2d.h"
#include "rosa/hardware/direct/Lidar2d.h"
#include "rosa/hardware/direct/Lidar2dServant.h"

namespace rosa::hardware::detail {

// Bridges the on-board direct servant to the cross-board gRPC service.
// The direct servant remains the single owner of device state; this adapter
// only maps types, turns synchronous calls into tasks and copies scan leases.
class Lidar2DDirectAdapter final : public ::rosa::hardware::Lidar2DSensorService,
                                   public ::std::enable_shared_from_this<Lidar2DDirectAdapter> {
   public:
    // Takes the device half of the direct service so the direct servant can
    // remain the single owner of device state.
    Lidar2DDirectAdapter(::std::shared_ptr<::rosa::hardware::direct::Lidar2DSensorService> servant,
                         ::std::string sensorId);
    ~Lidar2DDirectAdapter() override;

    Lidar2DDirectAdapter(const Lidar2DDirectAdapter&) = delete;
    Lidar2DDirectAdapter& operator=(const Lidar2DDirectAdapter&) = delete;

    // Must be called after the direct iceoryx2 host has started. Opens the
    // single shared Reader used by every standard scan subscriber.
    bool start();
    // Closes the scan stream and the status view for good: the standard
    // streams are one-shot, so an adapter is started once and then stopped.
    void stop() noexcept;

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
    void publishScan(const ::rosa::hardware::direct::LaserScan& scan);
    void publishTransportIssue(const ::rosa::Failure<::rosa::TransportError>& failure);
    void publishStatus(const ::rosa::StateSnapshot<::rosa::hardware::direct::Lidar2DStatus,
                                                   ::rosa::Issue<::rosa::TransportError>>& snapshot);
    void resetResources() noexcept;

    ::std::shared_ptr<::rosa::hardware::direct::Lidar2DSensorService> servant_;
    const ::std::string sensorId_;

    ::rosa::EventEmitter<::rosa::hardware::LaserScan, ::rosa::Issue<::rosa::TransportError>> scans_;
    ::rosa::detail::RemoteStateSource<::rosa::hardware::Lidar2DStatus, ::rosa::Issue<::rosa::TransportError>> status_;
    // The adapter watches upstream even when no application is observing it.
    // Keep this session open so its latest complete snapshot remains available.
    ::rosa::Subscription statusKeepAlive_;

    ::rosa::direct::Reader<::rosa::hardware::direct::LaserScan> scanReader_;
    ::rosa::direct::Listener scanListener_;
    ::rosa::hardware::direct::Lidar2DStatusView directStatusView_;
    ::rosa::Subscription statusSubscription_;

    ::std::atomic<bool> started_{false};
    ::std::mutex lifecycleMutex_;
};

} // namespace rosa::hardware::detail
