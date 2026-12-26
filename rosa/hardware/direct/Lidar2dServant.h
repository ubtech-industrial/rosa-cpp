#pragma once

#include <stdint.h>

#include <memory>
#include <string>
#include <string_view>
#include <tl/expected.hpp>
#include <tl/optional.hpp>
#include <vector>

#include "rosa/hardware/direct/DirectChannel.h"
#include "rosa/hardware/direct/Lidar2d.h"

namespace rosa::hardware::direct {

namespace detail {
class Lidar2DServantPort;
class ServantAccess;
} // namespace detail

// The device half of Lidar2DService for one 2D lidar, independent of the
// transport. Resident scanning is driven by the hardware board; scans are
// accepted whenever the lidar is not Faulted.
class Lidar2DServant : public Lidar2DService {
   public:
    struct Description {
        Lidar2DDescriptor descriptor;
        // Largest number of beams per scan.
        uint32_t maxBeams{};
    };

    ~Lidar2DServant() override;

    const std::string& lidarId() const noexcept;
    const Description& description() const noexcept;

    ::tl::expected<std::vector<Lidar2DDescriptor>, FailureType> listDescriptors() const final;
    ::tl::expected<::tl::optional<Lidar2DDescriptor>, FailureType> queryDescriptor(
        std::string_view lidarId) const final;
    ::tl::expected<::rosa::hardware::direct::Reader<LaserScan>, OpFailureType> observeScans(
        std::string_view lidarId) const final;
    ::tl::expected<Lidar2DStatusView, OpFailureType> observeStatus(std::string_view lidarId) const final;
    Lidar2DResult setScanFrequency(std::string_view lidarId, double frequencyHz) final;

   protected:
    explicit Lidar2DServant(Description description);

    // A scan of exactly beams ranges (and as many intensities when kIntensity is
    // supported) in transport memory. Fails with kProtocol when beams is 0 or
    // above maxBeams, or while Faulted.
    ::tl::expected<::rosa::hardware::direct::Loan<LaserScan>, FailureType> loanScan(uint32_t beams);
    // Restores lidarId, fills frameId if empty, assigns monotonic sequence if 0,
    // stamps sampledAt if 0, and publishes the scan. Transitions Standby -> Scanning
    // when frames arrive.
    ::tl::expected<void, FailureType> writeScan(::rosa::hardware::direct::Loan<LaserScan>&& scan);
    // Operational state updates.
    ::tl::expected<void, FailureType> writeState(Lidar2DState state, ::tl::optional<double> currentFrequencyHz);
    ::tl::expected<void, FailureType> writeFault();
    ::tl::expected<void, FailureType> writeScanning(::tl::optional<double> currentFrequencyHz = ::tl::nullopt);
    ::tl::expected<void, FailureType> writeStandby();

    // Called when setScanFrequency passes capability, range and fault checks.
    virtual ::tl::expected<void, Lidar2DError> applyScanFrequency(double frequencyHz) = 0;

   private:
    friend class detail::ServantAccess;
    struct State;
    std::unique_ptr<State> state_;
};

} // namespace rosa::hardware::direct
