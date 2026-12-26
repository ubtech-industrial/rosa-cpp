#pragma once

#include <chrono>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "rosa/hardware/direct/Lidar2d.h"

namespace rosa::hardware::direct::detail {

struct Lidar2DProxyOptions {
    std::chrono::milliseconds replyTimeout{1000};
};

class Lidar2DServiceIceoryx2Proxy final : public Lidar2DService {
   public:
    explicit Lidar2DServiceIceoryx2Proxy(Lidar2DProxyOptions options = {});
    ~Lidar2DServiceIceoryx2Proxy() override;

    ::tl::expected<std::vector<Lidar2DDescriptor>, FailureType> listDescriptors() const override;
    ::tl::expected<::tl::optional<Lidar2DDescriptor>, FailureType> queryDescriptor(
        std::string_view lidarId) const override;
    ::tl::expected<::rosa::hardware::direct::Reader<LaserScan>, OpFailureType> observeScans(
        std::string_view lidarId) const override;
    ::tl::expected<Lidar2DStatusView, OpFailureType> observeStatus(std::string_view lidarId) const override;
    Lidar2DResult setScanFrequency(std::string_view lidarId, double frequencyHz) override;

   private:
    struct Impl;
    std::shared_ptr<Impl> impl_;
};

} // namespace rosa::hardware::direct::detail
