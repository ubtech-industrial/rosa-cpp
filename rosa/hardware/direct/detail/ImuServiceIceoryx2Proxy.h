#pragma once

#include <chrono>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "rosa/hardware/direct/Imu.h"

namespace rosa::hardware::direct::detail {

struct ImuProxyOptions {
    std::chrono::milliseconds replyTimeout{1000};
};

// Client half of the iceoryx2 direct IMU binding (pure pub-sub, no RPCs).
class ImuServiceIceoryx2Proxy final : public ImuService {
   public:
    explicit ImuServiceIceoryx2Proxy(ImuProxyOptions options = {});
    ~ImuServiceIceoryx2Proxy() override;

    ::tl::expected<std::vector<ImuDescriptor>, FailureType> listDescriptors() const override;
    ::tl::expected<::tl::optional<ImuDescriptor>, FailureType> queryDescriptor(std::string_view imuId) const override;
    ::tl::expected<::rosa::hardware::direct::Reader<ImuMeasurement>, OpFailureType> observeMeasurements(
        std::string_view imuId) const override;
    ::tl::expected<ImuStatusView, OpFailureType> observeStatus(std::string_view imuId) const override;

   private:
    struct Impl;
    std::shared_ptr<Impl> impl_;
};

} // namespace rosa::hardware::direct::detail
