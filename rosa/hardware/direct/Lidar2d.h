#pragma once

#include <stdint.h>

#include <chrono>
#include <gsl/span>
#include <memory>
#include <string>
#include <string_view>
#include <tl/expected.hpp>
#include <tl/optional.hpp>
#include <type_traits>
#include <unordered_set>
#include <vector>

#include "rosa/ErrorHandling.h"
#include "rosa/StateView.h"
#include "rosa/direct/Layout.h"
#include "rosa/direct/Payload.h"
#include "rosa/hardware/direct/Common.h"
#include "rosa/hardware/direct/DirectChannel.h"
#include "rosa/remote/TransportError.h"

// On-board 2D lidars with scans kept in transport-owned memory end to end.
// Same vocabulary as rosa/hardware/Lidar2d.h (the cross-board RPC contract),
// without depending on it.
namespace rosa::hardware::direct {

namespace detail {
class LaserScanBinder;
} // namespace detail

// Same names and values as in rosa/hardware/Lidar2d.h; checked by the contract tests.
enum class Lidar2DError {
    kLidar2DNotFound = 0,
    kUnsupportedCapability = 1,
    kInvalidParameters = 2,
    kParameterOutOfRange = 3,
    kHardwareFault = 4,
    kUnknown = 5,
};
inline constexpr std::string_view toString(Lidar2DError value) noexcept {
    switch (value) {
    case Lidar2DError::kLidar2DNotFound:
        return "Lidar2DNotFound";
    case Lidar2DError::kUnsupportedCapability:
        return "UnsupportedCapability";
    case Lidar2DError::kInvalidParameters:
        return "InvalidParameters";
    case Lidar2DError::kParameterOutOfRange:
        return "ParameterOutOfRange";
    case Lidar2DError::kHardwareFault:
        return "HardwareFault";
    case Lidar2DError::kUnknown:
        return "Unknown";
    }
    return {};
}

enum class Lidar2DState {
    kStandby = 0,
    kScanning = 1,
    kFaulted = 2,
};
inline constexpr std::string_view toString(Lidar2DState value) noexcept {
    switch (value) {
    case Lidar2DState::kStandby:
        return "Standby";
    case Lidar2DState::kScanning:
        return "Scanning";
    case Lidar2DState::kFaulted:
        return "Faulted";
    }
    return {};
}

enum class Lidar2DCapability {
    kIntensity = 0,
    kFrequencyConfig = 1,
};
inline constexpr std::string_view toString(Lidar2DCapability value) noexcept {
    switch (value) {
    case Lidar2DCapability::kIntensity:
        return "Intensity";
    case Lidar2DCapability::kFrequencyConfig:
        return "FrequencyConfig";
    }
    return {};
}

struct Lidar2DDescriptor {
    std::string lidarId{};
    std::string frameId{};
    ::tl::optional<std::string> vendor{};
    ::tl::optional<std::string> model{};
    double minFrequencyHz{};
    double maxFrequencyHz{};
    double minRangeMeter{};
    double maxRangeMeter{};
    double minAngleRad{};
    double maxAngleRad{};
    std::unordered_set<Lidar2DCapability> supportedCapabilities{};
};

struct Lidar2DStatus {
    std::string lidarId{};
    Uptime sampledAt{};
    Lidar2DState state{};
    ::tl::optional<double> currentFrequencyHz{};
};

// One planar 2D laser scan in transport memory (ROS REP-103 and REP-117).
// Readers get `const LaserScan` through a Lease; the driver fills ranges and
// intensities in place through a Loan. Non-finite REP-117 sentinels (-Inf,
// +Inf, NaN) are valid in rangesMeter().
struct LaserScan {
    SensorId lidarId{};
    FrameId frameId{};
    uint64_t sequence{};
    Uptime sampledAt{};
    double startAngleRad{};
    double endAngleRad{};
    double angleIncrementRad{};
    std::chrono::nanoseconds rayTimeIncrement{};
    std::chrono::nanoseconds scanDuration{};
    double minRangeMeter{};
    double maxRangeMeter{};

    LaserScan() = default;
    LaserScan(const LaserScan&) = default;
    LaserScan& operator=(const LaserScan&) = default;
    LaserScan(LaserScan&&) noexcept = default;
    LaserScan& operator=(LaserScan&&) noexcept = default;

    gsl::span<const float> rangesMeter() const noexcept {
        return ranges_;
    }
    gsl::span<float> rangesMeter() noexcept {
        return ranges_;
    }
    // Empty when Lidar2DCapability::kIntensity is unsupported.
    gsl::span<const float> intensities() const noexcept {
        return intensities_;
    }
    gsl::span<float> intensities() noexcept {
        return intensities_;
    }
    bool valid() const noexcept;

   private:
    friend class detail::LaserScanBinder;
    gsl::span<float> ranges_{};
    gsl::span<float> intensities_{};
};

using Lidar2DFailure = ::rosa::ErrorInfo<::rosa::remote::TransportError>;
using Lidar2DOpFailure = ::rosa::ErrorInfo<::rosa::ErrorSet<Lidar2DError, ::rosa::remote::TransportError>>;
using Lidar2DResult = ::tl::expected<void, Lidar2DOpFailure>;
using Lidar2DStatusView = ::rosa::StateView<Lidar2DStatus, ::rosa::remote::TransportError>;

// The on-board 2D lidars. Thread-safe. Readers, leases and views stay valid
// after the service is destroyed.
class Lidar2DService {
   protected:
    Lidar2DService() = default;

   public:
    using FailureType = Lidar2DFailure;
    using OpFailureType = Lidar2DOpFailure;
    Lidar2DService(const Lidar2DService&) = delete;
    Lidar2DService& operator=(const Lidar2DService&) = delete;
    Lidar2DService(Lidar2DService&&) = delete;
    Lidar2DService& operator=(Lidar2DService&&) = delete;
    virtual ~Lidar2DService() = default;

    virtual ::tl::expected<std::vector<Lidar2DDescriptor>, FailureType> listDescriptors() const = 0;
    virtual ::tl::expected<::tl::optional<Lidar2DDescriptor>, FailureType> queryDescriptor(
        std::string_view lidarId) const = 0;
    virtual ::tl::expected<::rosa::hardware::direct::Reader<LaserScan>, OpFailureType> observeScans(
        std::string_view lidarId) const = 0;
    virtual ::tl::expected<Lidar2DStatusView, OpFailureType> observeStatus(std::string_view lidarId) const = 0;
    virtual Lidar2DResult setScanFrequency(std::string_view lidarId, double frequencyHz) = 0;
};

// One 2D lidar; the on-board counterpart of ::rosa::hardware::Lidar2D.
class Lidar2D final {
   public:
    using FailureType = Lidar2DFailure;
    using OpFailureType = Lidar2DOpFailure;
    Lidar2D(std::shared_ptr<Lidar2DService> service, std::string lidarId);
    Lidar2D(const Lidar2D&) = delete;
    Lidar2D& operator=(const Lidar2D&) = delete;
    Lidar2D(Lidar2D&&) = delete;
    Lidar2D& operator=(Lidar2D&&) = delete;
    ~Lidar2D();

    const std::string& lidarId() const noexcept;
    ::tl::expected<::rosa::hardware::direct::Reader<LaserScan>, OpFailureType> scans() const;
    ::tl::expected<Lidar2DStatusView, OpFailureType> status() const;
    ::tl::expected<Lidar2DDescriptor, OpFailureType> queryDescriptor() const;
    Lidar2DResult setScanFrequency(double frequencyHz);

   private:
    const std::shared_ptr<Lidar2DService> service_;
    const std::string lidarId_;
};

} // namespace rosa::hardware::direct

namespace rosa::direct {
template <>
struct IsReadView<::rosa::hardware::direct::LaserScan> : std::true_type {};
} // namespace rosa::direct
static_assert(std::is_trivially_copyable_v<::rosa::hardware::direct::LaserScan>);
