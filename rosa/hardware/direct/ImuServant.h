#pragma once

#include <memory>
#include <string>
#include <string_view>
#include <tl/expected.hpp>
#include <tl/optional.hpp>
#include <vector>

#include "rosa/hardware/direct/DirectChannel.h"
#include "rosa/hardware/direct/Imu.h"

namespace rosa::hardware::direct {

namespace detail {
class ImuServantPort;
class ServantAccess;
} // namespace detail

// The device half of ImuService for one IMU, independent of the transport.
// The base holds the descriptor and status; a driver derives from it and
// writes measurements in place through loanMeasurement/writeMeasurement.
class ImuServant : public ImuService {
   public:
    struct Description {
        ImuDescriptor descriptor;
    };

    ~ImuServant() override;

    const std::string& imuId() const noexcept;
    const Description& description() const noexcept;

    ::tl::expected<std::vector<ImuDescriptor>, FailureType> listDescriptors() const final;
    ::tl::expected<::tl::optional<ImuDescriptor>, FailureType> queryDescriptor(std::string_view imuId) const final;
    ::tl::expected<::rosa::hardware::direct::Reader<ImuMeasurement>, OpFailureType> observeMeasurements(
        std::string_view imuId) const final;
    ::tl::expected<ImuStatusView, OpFailureType> observeStatus(std::string_view imuId) const final;

   protected:
    explicit ImuServant(Description description);

    // A measurement in transport memory, its imuId and frameId pre-filled.
    ::tl::expected<::rosa::hardware::direct::Loan<ImuMeasurement>, FailureType> loanMeasurement();
    // Restores imuId, fills frameId if empty, assigns a monotonic sequence if 0,
    // stamps sampledAt with uptimeNow() if 0, and checks capability alignment.
    ::tl::expected<void, FailureType> writeMeasurement(::rosa::hardware::direct::Loan<ImuMeasurement>&& measurement);
    // Operational state updates.
    ::tl::expected<void, FailureType> writeFault();
    ::tl::expected<void, FailureType> writeCalibrating();
    ::tl::expected<void, FailureType> writeRecovered();

   private:
    friend class detail::ServantAccess;
    struct State;
    std::unique_ptr<State> state_;
};

} // namespace rosa::hardware::direct
