#pragma once

#include <stdint.h>

#include <memory>
#include <string>
#include <string_view>
#include <tl/expected.hpp>
#include <tl/optional.hpp>
#include <vector>

#include "rosa/direct/Loan.h"
#include "rosa/hardware/direct/Lidar2d.h"

namespace rosa::hardware::direct {

namespace detail {
class Lidar2DServantPort;
class ServantAccess;
} // namespace detail

// The device half of Lidar2DSensorService for one scanner, independent of
// the transport. The base keeps the scanner's state, checks every call
// against it and the device's limits and publishes the status; a driver
// derives from it, acts on the device in the apply hooks, reports its
// rotation and faults, and writes each scan in place through
// loanScan/writeScan. Users in the driver's process call it as a
// Lidar2DSensorService; a host (for example
// detail::Lidar2DSensorServiceIceoryx2Host) serves the same scans and status
// to other processes. Scans are never copied; the low-rate values are.
//
//              start ok
//   Standby ─────────────► Scanning
//     ▲  ◄──────────────────  │
//     │        stop           │ writeFault() (from any state)
//     └──── stop ──── Faulted ◄┘
//
// Everything but the scans works without a host: subscribeScans,
// getLatestScan, loanScan and writeScan fail with kUnavailable until a host
// is started on it.
class Lidar2DSensorServant : public Lidar2DSensorService {
   public:
    struct Description {
        Lidar2DDeviceInfo info;
        // The most rays one scan holds.
        uint32_t maxBeams{};
    };

    ~Lidar2DSensorServant() override;

    const std::string& sensorId() const noexcept;
    const Description& description() const noexcept;

    // This scanner only; another id is kNotFound (nullopt for getDeviceInfo).
    ::tl::expected<std::vector<Lidar2DDeviceInfo>, FailureType> listSensors() final;
    ::tl::expected<std::vector<std::string>, FailureType> listSensorIds() final;
    ::tl::expected<::tl::optional<Lidar2DDeviceInfo>, FailureType> getDeviceInfo(std::string_view sensorId) final;
    ScanControlResult startScanning(std::string_view sensorId) final;
    ::tl::expected<void, FailureType> stopScanning(std::string_view sensorId) final;
    ScanFrequencyResult setScanFrequency(std::string_view sensorId, double frequencyHz) final;
    ::tl::expected<::rosa::direct::Lease<LaserScan>, FailureType> getLatestScan(std::string_view sensorId) final;
    ::tl::expected<::rosa::direct::Reader<LaserScan>, FailureType> subscribeScans(std::string_view sensorId) final;
    ::tl::expected<Lidar2DStatusView, FailureType> observeStatus(std::string_view sensorId) final;

   protected:
    explicit Lidar2DSensorServant(Description description);

    // A scan of beams rays in transport memory, with as many intensities when
    // the device measures them, its sensor id set. kOutOfRange when beams is
    // zero or above maxBeams, kFailedPrecondition while not scanning.
    ::tl::expected<::rosa::direct::Loan<LaserScan>, FailureType> loanScan(uint32_t beams);
    // Restores the sensor id and stamps the timestamp when unset.
    // kInvalidArgument unless the scan is valid(); kFailedPrecondition when
    // scanning stopped.
    ::tl::expected<void, FailureType> writeScan(::rosa::direct::Loan<LaserScan>&& scan);
    // The scanner failed: the state becomes Faulted and no scan is accepted
    // until stopScanning clears it.
    ::tl::expected<void, FailureType> writeFault();
    ::tl::expected<void, FailureType> writeFault(int32_t code, std::string message);
    // The rotation the device measures. kInvalidArgument for a value that is
    // negative or not finite.
    ::tl::expected<void, FailureType> writeRotation(double frequencyHz, ::tl::optional<double> motorRpm);

    // The apply hooks act on input the base has checked against the state: in
    // the caller's thread for a local call, in the host's request thread for a
    // remote one, never two at once. They may call writeFault and
    // writeRotation, but not this servant's Lidar2DSensorService methods.
    // Status changes are published after the call releases its locks, in the
    // order they happened, so observe callbacks of local views may call the
    // servant.
    //
    // Hooks return complete failures, including optional port diagnostics.
    // Scans are accepted once start succeeds; loanScan fails until then.
    virtual ScanControlResult applyStartScanning() = 0;
    // From Scanning or Faulted. A rejected stop leaves the device Faulted.
    virtual ::tl::expected<void, FailureType> applyStopScanning() = 0;
    // A finite frequency within the device's range.
    virtual ScanFrequencyResult applyScanFrequency(double frequencyHz) = 0;

   private:
    friend class detail::ServantAccess;
    struct State;
    std::unique_ptr<State> state_;
};

} // namespace rosa::hardware::direct
