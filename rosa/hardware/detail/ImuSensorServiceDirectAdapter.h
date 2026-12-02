#pragma once

#include <atomic>
#include <memory>
#include <mutex>
#include <string>

#include "rosa/EventEmitter.h"
#include "rosa/Subscription.h"
#include "rosa/detail/RemoteStateSource.h"
#include "rosa/hardware/Imu.h"
#include "rosa/hardware/direct/Imu.h"

namespace rosa::hardware::detail {

// Copies direct IMU leases into the cross-board service vocabulary. The
// direct Host remains the owner of the measurement stream and device state.
class ImuSensorServiceDirectAdapter final : public ::rosa::hardware::ImuSensorService,
                                            public ::std::enable_shared_from_this<ImuSensorServiceDirectAdapter> {
   public:
    ImuSensorServiceDirectAdapter(::std::shared_ptr<::rosa::hardware::direct::ImuSensorService> direct,
                                  ::std::string sensorId);
    ~ImuSensorServiceDirectAdapter() override;

    bool start();
    void stop() noexcept;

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
    calibrateZeroBias(::std::string sensorId, ::std::chrono::nanoseconds duration) override;

   private:
    using DirectStatus =
        ::rosa::StateSnapshot<::rosa::hardware::direct::ImuSensorStatus, ::rosa::Issue<::rosa::TransportError>>;
    void publishStatus(const DirectStatus& snapshot);
    void resetResources() noexcept;

    ::std::shared_ptr<::rosa::hardware::direct::ImuSensorService> direct_;
    ::std::string sensorId_;
    ::rosa::EventEmitter<::rosa::hardware::ImuMeasurement, ::rosa::Issue<::rosa::TransportError>> measurements_;
    ::rosa::detail::RemoteStateSource<::rosa::hardware::ImuSensorStatus, ::rosa::Issue<::rosa::TransportError>> status_;
    ::rosa::direct::Reader<::rosa::hardware::direct::ImuMeasurement> reader_;
    ::rosa::direct::Listener listener_;
    ::rosa::hardware::direct::ImuSensorStatusView directStatus_;
    ::rosa::Subscription statusSubscription_;
    ::rosa::Subscription statusKeepAlive_;
    ::std::atomic<bool> started_{false};
    ::std::mutex mutex_;
};

} // namespace rosa::hardware::detail
