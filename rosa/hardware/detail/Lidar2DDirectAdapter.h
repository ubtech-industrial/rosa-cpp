#pragma once

#include <atomic>
#include <memory>
#include <mutex>
#include <string>

#include "rosa/EventEmitter.h"
#include "rosa/Subscription.h"
#include "rosa/hardware/Lidar2d.h"
#include "rosa/hardware/SensorTiming.h"
#include "rosa/hardware/detail/StatePublisher.h"
#include "rosa/hardware/direct/Lidar2d.h"

namespace rosa::hardware::detail {

// Bridges a direct::Lidar2DService to the cross-board async rosa::hardware::Lidar2DService.
class Lidar2DDirectAdapter final : public ::rosa::hardware::Lidar2DService,
                                   public ::std::enable_shared_from_this<Lidar2DDirectAdapter> {
   public:
    Lidar2DDirectAdapter(::std::shared_ptr<::rosa::hardware::direct::Lidar2DService> servant, ::std::string lidarId);
    ~Lidar2DDirectAdapter() override;

    Lidar2DDirectAdapter(const Lidar2DDirectAdapter&) = delete;
    Lidar2DDirectAdapter& operator=(const Lidar2DDirectAdapter&) = delete;

    bool start();
    void stop() noexcept;

    ::async::task<::tl::expected<::std::vector<::rosa::hardware::Lidar2DDescriptor>,
                                 ::rosa::ErrorInfo<::rosa::remote::TransportError>>>
    listDescriptors() const override;

    ::async::task<::tl::expected<::tl::optional<::rosa::hardware::Lidar2DDescriptor>,
                                 ::rosa::ErrorInfo<::rosa::remote::TransportError>>>
    queryDescriptor(::rosa::hardware::Lidar2DId lidarId) const override;

    ::rosa::EventStream<::rosa::hardware::LaserScan,
                        ::rosa::ErrorSet<::rosa::hardware::Lidar2DError, ::rosa::remote::TransportError>>
    observeScans(::rosa::hardware::Lidar2DId lidarId) const override;

    ::rosa::StateView<::rosa::hardware::Lidar2DStatus,
                      ::rosa::ErrorSet<::rosa::hardware::Lidar2DError, ::rosa::remote::TransportError>>
    observeStatus(::rosa::hardware::Lidar2DId lidarId) const override;

    ::async::task<::tl::expected<
        void, ::rosa::ErrorInfo<::rosa::ErrorSet<::rosa::hardware::Lidar2DError, ::rosa::remote::TransportError>>>>
    setScanFrequency(::rosa::hardware::Lidar2DId lidarId, double frequencyHz) override;

    using TimedScan = ::rosa::hardware::TimedSensorSample<::rosa::hardware::LaserScan>;
    ::rosa::EventStream<TimedScan, ::rosa::remote::TransportError> subscribeScansWithTiming() const {
        return timedScans_.stream();
    }

   private:
    using OpError = ::rosa::ErrorSet<::rosa::hardware::Lidar2DError, ::rosa::remote::TransportError>;
    using DirectStatusSnapshot =
        ::rosa::StateSnapshot<::rosa::hardware::direct::Lidar2DStatus, ::rosa::remote::TransportError>;

    void publishScan(const ::rosa::hardware::direct::LaserScan& scan);
    void publishTransportIssue(const ::rosa::ErrorInfo<::rosa::remote::TransportError>& failure);
    void publishStatus(const DirectStatusSnapshot& snapshot);
    void resetResources() noexcept;

    ::std::shared_ptr<::rosa::hardware::direct::Lidar2DService> servant_;
    const ::std::string lidarId_;

    ::rosa::EventEmitter<::rosa::hardware::LaserScan, OpError> scans_;
    ::rosa::EventEmitter<TimedScan, ::rosa::remote::TransportError> timedScans_;
    ::rosa::hardware::detail::StatePublisher<::rosa::hardware::Lidar2DStatus, OpError> status_;

    ::rosa::hardware::direct::Reader<::rosa::hardware::direct::LaserScan> scanReader_;
    ::rosa::hardware::direct::Listener scanListener_;
    ::rosa::hardware::direct::Lidar2DStatusView directStatusView_;
    ::rosa::Subscription statusSubscription_;

    ::std::atomic<bool> started_{false};
    ::std::mutex lifecycleMutex_;
};

} // namespace rosa::hardware::detail
