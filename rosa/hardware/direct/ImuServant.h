#pragma once

#include <chrono>
#include <memory>
#include <string>
#include <string_view>
#include <tl/expected.hpp>
#include <tl/optional.hpp>
#include <vector>

#include "rosa/direct/Loan.h"
#include "rosa/hardware/direct/Imu.h"

namespace rosa::hardware::direct {

namespace detail {
class ImuServantPort;
class ServantAccess;
} // namespace detail

// The device half of ImuSensorService for one unit, independent of the
// transport. The base keeps the unit's state, checks every call against it
// and publishes the status; a driver derives from it, calibrates in the apply
// hook, reports faults, and writes each measurement in place through
// loanMeasurement/writeMeasurement. Users in the driver's process call it as
// an ImuSensorService; a host (for example
// detail::ImuSensorServiceIceoryx2Host) serves the same measurements and
// status to other processes. Measurements are never copied; the low-rate
// values are.
//
//            calibrateZeroBias
//   Healthy ◄────────────────► Calibrating
//      │  ▲ writeRecovered()        │
//      ▼  │                         │ writeFault() (from any state)
//   Faulted ◄───────────────────────┘
//
// Everything but the measurements works without a host:
// subscribeMeasurements, getLatestMeasurement, loanMeasurement and
// writeMeasurement fail with kUnavailable until a host is started on it.
class ImuSensorServant : public ImuSensorService {
   public:
    struct Description {
        ImuDeviceInfo info;
    };

    ~ImuSensorServant() override;

    const std::string& sensorId() const noexcept;
    const Description& description() const noexcept;

    // This unit only; another id is kNotFound (nullopt for getDeviceInfo).
    ::tl::expected<std::vector<ImuDeviceInfo>, FailureType> listSensors() final;
    ::tl::expected<std::vector<std::string>, FailureType> listSensorIds() final;
    ::tl::expected<::tl::optional<ImuDeviceInfo>, FailureType> getDeviceInfo(std::string_view sensorId) final;
    ::tl::expected<::rosa::direct::Reader<ImuMeasurement>, FailureType> subscribeMeasurements(
        std::string_view sensorId) final;
    ::tl::expected<::rosa::direct::Lease<ImuMeasurement>, FailureType> getLatestMeasurement(
        std::string_view sensorId) final;
    ::tl::expected<ImuSensorStatusView, FailureType> observeStatus(std::string_view sensorId) final;
    CalibrateResult calibrateZeroBias(std::string_view sensorId, std::chrono::nanoseconds duration) final;

   protected:
    explicit ImuSensorServant(Description description);

    // A measurement in transport memory, its sensor id set; fill it in place
    // and write it.
    ::tl::expected<::rosa::direct::Loan<ImuMeasurement>, FailureType> loanMeasurement();
    // Restores the sensor id and stamps the timestamp when unset.
    // kInvalidArgument unless the measurement is valid() and carries only the
    // modalities the unit supports. Accepted in every state.
    ::tl::expected<void, FailureType> writeMeasurement(::rosa::direct::Loan<ImuMeasurement>&& measurement);
    // The unit failed: the state becomes Faulted until writeRecovered.
    ::tl::expected<void, FailureType> writeFault();
    // Back to Healthy from Faulted; nothing changes in another state.
    ::tl::expected<void, FailureType> writeRecovered();

    // Calibrates for duration, positive and at most kMaxCalibrationDuration; the state is Calibrating
    // meanwhile. Runs in the caller's thread for a local call and on a thread
    // of the host's for a remote one, so other calls are answered meanwhile;
    // one calibration runs at a time. It may call writeFault and
    // writeMeasurement, but not this servant's ImuSensorService methods.
    virtual ::tl::expected<void, ImuCalibrationError> applyCalibrateZeroBias(std::chrono::nanoseconds duration) = 0;

   private:
    friend class detail::ServantAccess;
    struct State;
    std::unique_ptr<State> state_;
};

} // namespace rosa::hardware::direct
