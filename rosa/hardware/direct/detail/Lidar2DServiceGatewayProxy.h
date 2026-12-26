#pragma once

#include <rosa/context/ServiceSelector.h>
#include <rosa/context/detail/ContextRuntime.h>
#include <rosa/hardware/direct/Lidar2d.h>

#include <memory>
#include <mutex>
#include <string>
#include <string_view>
#include <vector>

namespace rosa::hardware::direct::detail {

inline constexpr ::std::string_view kDirectLidarServiceNamespace = "hardware.direct";
inline constexpr ::std::string_view kDirectLidarServiceName = "Lidar2DService";

inline ::rosa::service::ServiceKey directLidar2DServiceKey() {
    return {::std::string(kDirectLidarServiceNamespace), ::std::string(kDirectLidarServiceName), {}};
}

class Lidar2DServiceGatewayProxy final : public ::rosa::hardware::direct::Lidar2DService {
   public:
    Lidar2DServiceGatewayProxy(::std::shared_ptr<::rosa::context::detail::ContextRuntime> runtime,
                               ::rosa::service::ServiceKey key, ::rosa::context::ServiceSelector selector);
    ~Lidar2DServiceGatewayProxy() override;

    Lidar2DServiceGatewayProxy(const Lidar2DServiceGatewayProxy&) = delete;
    Lidar2DServiceGatewayProxy& operator=(const Lidar2DServiceGatewayProxy&) = delete;

    ::tl::expected<::std::vector<Lidar2DDescriptor>, FailureType> listDescriptors() const override;
    ::tl::expected<::tl::optional<Lidar2DDescriptor>, FailureType> queryDescriptor(
        ::std::string_view lidarId) const override;
    ::tl::expected<::rosa::hardware::direct::Reader<LaserScan>, OpFailureType> observeScans(
        ::std::string_view lidarId) const override;
    ::tl::expected<Lidar2DStatusView, OpFailureType> observeStatus(::std::string_view lidarId) const override;
    Lidar2DResult setScanFrequency(::std::string_view lidarId, double frequencyHz) override;

   private:
    ::tl::expected<::std::shared_ptr<Lidar2DService>, ::rosa::context::ServiceGatewayFailure> target() const;
    template <typename Result, typename Fn>
    Result invoke(Fn&& fn) const {
        auto service = target();
        if (!service)
            return ::tl::make_unexpected(
                ::rosa::context::makeEnvelopeFailure<typename Result::error_type>(service.error()));
        return fn(**service);
    }

    ::std::shared_ptr<::rosa::context::detail::ContextRuntime> runtime_;
    ::rosa::service::ServiceKey key_;
    ::rosa::context::ServiceSelector selector_;
    mutable ::std::mutex mutex_;
    mutable ::std::shared_ptr<Lidar2DService> target_;
};

} // namespace rosa::hardware::direct::detail
