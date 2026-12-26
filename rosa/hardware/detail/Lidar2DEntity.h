#pragma once

#include <async++.h>
#include <rosa/hardware/Lidar2d.h>

#include <memory>
#include <stdexcept>
#include <string>
#include <utility>

namespace rosa::hardware::detail {

class Lidar2DEntity final : public ::rosa::hardware::Lidar2D {
   public:
    Lidar2DEntity(::std::shared_ptr<::rosa::hardware::Lidar2DService> service, ::std::string lidarId)
        : service_(::std::move(service)), lidarId_(::std::move(lidarId)) {
        if (!service_ || lidarId_.empty()) {
            throw ::std::invalid_argument("Lidar2DEntity needs a service and a lidar id");
        }
    }

    ::rosa::hardware::Lidar2DId lidarId() const override {
        return lidarId_;
    }

    ::rosa::EventStream<::rosa::hardware::LaserScan,
                        ::rosa::ErrorSet<::rosa::hardware::Lidar2DError, ::rosa::remote::TransportError>>
    scans() const override {
        return service_->observeScans(lidarId_);
    }

    ::rosa::StateView<::rosa::hardware::Lidar2DStatus,
                      ::rosa::ErrorSet<::rosa::hardware::Lidar2DError, ::rosa::remote::TransportError>>
    status() const override {
        return service_->observeStatus(lidarId_);
    }

    ::async::task<::tl::expected<
        ::rosa::hardware::Lidar2DDescriptor,
        ::rosa::ErrorInfo<::rosa::ErrorSet<::rosa::hardware::Lidar2DError, ::rosa::remote::TransportError>>>>
    queryDescriptor() const override {
        using ServiceResult = ::tl::expected<::tl::optional<::rosa::hardware::Lidar2DDescriptor>,
                                             ::rosa::ErrorInfo<::rosa::remote::TransportError>>;
        using EntityFailure =
            ::rosa::ErrorInfo<::rosa::ErrorSet<::rosa::hardware::Lidar2DError, ::rosa::remote::TransportError>>;
        using EntityResult = ::tl::expected<::rosa::hardware::Lidar2DDescriptor, EntityFailure>;
        return service_->queryDescriptor(lidarId_).then([id = lidarId_](ServiceResult result) -> EntityResult {
            if (!result) {
                auto reason = result.error().getIf<::rosa::remote::TransportError>();
                return ::tl::make_unexpected(EntityFailure(reason ? *reason : ::rosa::remote::TransportError::kUnknown,
                                                           result.error().code(), result.error().message()));
            }
            if (!*result) {
                return ::tl::make_unexpected(
                    EntityFailure(::rosa::hardware::Lidar2DError::kLidar2DNotFound, 0, "unknown lidar: " + id));
            }
            return ::std::move(**result);
        });
    }

    ::async::task<::tl::expected<
        void, ::rosa::ErrorInfo<::rosa::ErrorSet<::rosa::hardware::Lidar2DError, ::rosa::remote::TransportError>>>>
    setScanFrequency(double frequencyHz) override {
        return service_->setScanFrequency(lidarId_, frequencyHz);
    }

   private:
    ::std::shared_ptr<::rosa::hardware::Lidar2DService> service_;
    ::std::string lidarId_;
};

} // namespace rosa::hardware::detail
