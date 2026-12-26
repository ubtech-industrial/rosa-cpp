#pragma once

#include <async++.h>
#include <rosa/hardware/Imu.h>

#include <memory>
#include <stdexcept>
#include <string>
#include <utility>

namespace rosa::hardware::detail {

class ImuEntity final : public ::rosa::hardware::Imu {
   public:
    ImuEntity(::std::shared_ptr<::rosa::hardware::ImuService> service, ::std::string imuId)
        : service_(::std::move(service)), imuId_(::std::move(imuId)) {
        if (!service_ || imuId_.empty()) {
            throw ::std::invalid_argument("ImuEntity needs a service and an imu id");
        }
    }

    ::rosa::hardware::ImuId imuId() const override {
        return imuId_;
    }

    ::rosa::EventStream<::rosa::hardware::ImuMeasurement,
                        ::rosa::ErrorSet<::rosa::hardware::ImuError, ::rosa::remote::TransportError>>
    measurements() const override {
        return service_->observeMeasurements(imuId_);
    }

    ::rosa::StateView<::rosa::hardware::ImuStatus,
                      ::rosa::ErrorSet<::rosa::hardware::ImuError, ::rosa::remote::TransportError>>
    status() const override {
        return service_->observeStatus(imuId_);
    }

    ::async::task<
        ::tl::expected<::rosa::hardware::ImuDescriptor,
                       ::rosa::ErrorInfo<::rosa::ErrorSet<::rosa::hardware::ImuError, ::rosa::remote::TransportError>>>>
    queryDescriptor() const override {
        using ServiceResult = ::tl::expected<::tl::optional<::rosa::hardware::ImuDescriptor>,
                                             ::rosa::ErrorInfo<::rosa::remote::TransportError>>;
        using EntityFailure =
            ::rosa::ErrorInfo<::rosa::ErrorSet<::rosa::hardware::ImuError, ::rosa::remote::TransportError>>;
        using EntityResult = ::tl::expected<::rosa::hardware::ImuDescriptor, EntityFailure>;
        return service_->queryDescriptor(imuId_).then([id = imuId_](ServiceResult result) -> EntityResult {
            if (!result) {
                auto reason = result.error().getIf<::rosa::remote::TransportError>();
                return ::tl::make_unexpected(EntityFailure(reason ? *reason : ::rosa::remote::TransportError::kUnknown,
                                                           result.error().code(), result.error().message()));
            }
            if (!*result) {
                return ::tl::make_unexpected(
                    EntityFailure(::rosa::hardware::ImuError::kImuNotFound, 0, "unknown imu: " + id));
            }
            return ::std::move(**result);
        });
    }

   private:
    ::std::shared_ptr<::rosa::hardware::ImuService> service_;
    ::std::string imuId_;
};

} // namespace rosa::hardware::detail
