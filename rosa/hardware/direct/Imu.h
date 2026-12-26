#pragma once

#include <stdint.h>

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
#include "rosa/spatial/direct/Geometry.h"

// On-board IMUs with zero-copy measurements in transport-owned memory.
// Same vocabulary as rosa/hardware/Imu.h (the cross-board RPC contract),
// without depending on it: every call is synchronous, measurements arrive as
// leases the unit wrote in place, low-rate descriptors are copied, and status
// is a StateView.
namespace rosa::hardware::direct {

// Same names and values as in rosa/hardware/Imu.h; checked by the contract tests.
enum class ImuError {
    kImuNotFound = 0,
};
inline constexpr std::string_view toString(ImuError value) noexcept {
    switch (value) {
    case ImuError::kImuNotFound:
        return "ImuNotFound";
    }
    return {};
}

enum class ImuState {
    kHealthy = 0,
    kCalibrating = 1,
    kFaulted = 2,
};
inline constexpr std::string_view toString(ImuState value) noexcept {
    switch (value) {
    case ImuState::kHealthy:
        return "Healthy";
    case ImuState::kCalibrating:
        return "Calibrating";
    case ImuState::kFaulted:
        return "Faulted";
    }
    return {};
}

enum class ImuCapability {
    kOrientation = 0,
    kMagnetometer = 1,
};
inline constexpr std::string_view toString(ImuCapability value) noexcept {
    switch (value) {
    case ImuCapability::kOrientation:
        return "Orientation";
    case ImuCapability::kMagnetometer:
        return "Magnetometer";
    }
    return {};
}

struct ImuDescriptor {
    std::string imuId{};
    std::string frameId{};
    ::tl::optional<std::string> vendor{};
    ::tl::optional<std::string> model{};
    double nominalRateHz{};
    std::unordered_set<ImuCapability> supportedCapabilities{};
};

struct ImuStatus {
    std::string imuId{};
    Uptime sampledAt{};
    ImuState state{};
};

// One inertial measurement in transport memory (REP-103 / REP-145).
struct ImuMeasurement {
    ImuMeasurement() noexcept {
    }
    SensorId imuId{};
    FrameId frameId{};
    uint64_t sequence{};
    Uptime sampledAt{};
    ::rosa::spatial::direct::Vector3 linearAccelerationMeterPerSecSq{};
    ::rosa::spatial::direct::Vector3 angularVelocityRadPerSec{};
    ::rosa::direct::InlineOptional<::rosa::spatial::direct::Quaternion> orientation{};
    ::rosa::direct::InlineOptional<::rosa::spatial::direct::Vector3> magneticFieldTesla{};

    // imuId set, frameId valid, non-negative sampledAt, all numbers finite,
    // and optional flags well formed.
    bool valid() const noexcept;
};

using ImuFailure = ::rosa::ErrorInfo<::rosa::remote::TransportError>;
using ImuOpFailure = ::rosa::ErrorInfo<::rosa::ErrorSet<ImuError, ::rosa::remote::TransportError>>;
using ImuStatusView = ::rosa::StateView<ImuStatus, ::rosa::remote::TransportError>;

// The on-board IMUs. Thread-safe. Readers, leases and views stay valid after
// the service is destroyed.
class ImuService {
   protected:
    ImuService() = default;

   public:
    using FailureType = ImuFailure;
    using OpFailureType = ImuOpFailure;
    ImuService(const ImuService&) = delete;
    ImuService& operator=(const ImuService&) = delete;
    ImuService(ImuService&&) = delete;
    ImuService& operator=(ImuService&&) = delete;
    virtual ~ImuService() = default;

    virtual ::tl::expected<std::vector<ImuDescriptor>, FailureType> listDescriptors() const = 0;
    virtual ::tl::expected<::tl::optional<ImuDescriptor>, FailureType> queryDescriptor(
        std::string_view imuId) const = 0;
    virtual ::tl::expected<::rosa::hardware::direct::Reader<ImuMeasurement>, OpFailureType> observeMeasurements(
        std::string_view imuId) const = 0;
    virtual ::tl::expected<ImuStatusView, OpFailureType> observeStatus(std::string_view imuId) const = 0;
};

// One IMU; the on-board counterpart of ::rosa::hardware::Imu.
class Imu final {
   public:
    using FailureType = ImuFailure;
    using OpFailureType = ImuOpFailure;
    Imu(std::shared_ptr<ImuService> service, std::string imuId);
    Imu(const Imu&) = delete;
    Imu& operator=(const Imu&) = delete;
    Imu(Imu&&) = delete;
    Imu& operator=(Imu&&) = delete;
    ~Imu();

    const std::string& imuId() const noexcept;
    ::tl::expected<::rosa::hardware::direct::Reader<ImuMeasurement>, OpFailureType> measurements() const;
    ::tl::expected<ImuStatusView, OpFailureType> status() const;
    ::tl::expected<ImuDescriptor, OpFailureType> queryDescriptor() const;

   private:
    const std::shared_ptr<ImuService> service_;
    const std::string imuId_;
};

} // namespace rosa::hardware::direct

namespace rosa::direct {
template <>
struct LayoutTraits<::rosa::hardware::direct::ImuMeasurement> {
    static constexpr uint64_t id = 0x524f534100150004ULL;
};
} // namespace rosa::direct
static_assert(std::is_trivially_copyable_v<::rosa::hardware::direct::ImuMeasurement>);
