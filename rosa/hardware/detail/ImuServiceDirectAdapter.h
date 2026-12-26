#pragma once

#include <atomic>
#include <memory>
#include <mutex>
#include <string>

#include "rosa/EventEmitter.h"
#include "rosa/Subscription.h"
#include "rosa/hardware/Imu.h"
#include "rosa/hardware/detail/StatePublisher.h"
#include "rosa/hardware/direct/Imu.h"

namespace rosa::hardware::detail {

// Bridges a direct::ImuService to the cross-board async rosa::hardware::ImuService.
class ImuServiceDirectAdapter final : public ::rosa::hardware::ImuService,
                                      public ::std::enable_shared_from_this<ImuServiceDirectAdapter> {
   public:
    ImuServiceDirectAdapter(::std::shared_ptr<::rosa::hardware::direct::ImuService> direct, ::std::string imuId);
    ~ImuServiceDirectAdapter() override;

    bool start();
    void stop() noexcept;

    ::async::task<::tl::expected<::std::vector<::rosa::hardware::ImuDescriptor>,
                                 ::rosa::ErrorInfo<::rosa::remote::TransportError>>>
    listDescriptors() const override;

    ::async::task<::tl::expected<::tl::optional<::rosa::hardware::ImuDescriptor>,
                                 ::rosa::ErrorInfo<::rosa::remote::TransportError>>>
    queryDescriptor(::rosa::hardware::ImuId imuId) const override;

    ::rosa::EventStream<::rosa::hardware::ImuMeasurement,
                        ::rosa::ErrorSet<::rosa::hardware::ImuError, ::rosa::remote::TransportError>>
    observeMeasurements(::rosa::hardware::ImuId imuId) const override;

    ::rosa::StateView<::rosa::hardware::ImuStatus,
                      ::rosa::ErrorSet<::rosa::hardware::ImuError, ::rosa::remote::TransportError>>
    observeStatus(::rosa::hardware::ImuId imuId) const override;

   private:
    using OpError = ::rosa::ErrorSet<::rosa::hardware::ImuError, ::rosa::remote::TransportError>;
    using DirectStatus = ::rosa::StateSnapshot<::rosa::hardware::direct::ImuStatus, ::rosa::remote::TransportError>;

    void publishStatus(const DirectStatus& snapshot);
    void resetResources() noexcept;

    ::std::shared_ptr<::rosa::hardware::direct::ImuService> direct_;
    ::std::string imuId_;
    ::rosa::EventEmitter<::rosa::hardware::ImuMeasurement, OpError> measurements_;
    ::rosa::hardware::detail::StatePublisher<::rosa::hardware::ImuStatus, OpError> status_;
    ::rosa::hardware::direct::Reader<::rosa::hardware::direct::ImuMeasurement> reader_;
    ::rosa::hardware::direct::Listener listener_;
    ::rosa::hardware::direct::ImuStatusView directStatus_;
    ::rosa::Subscription statusSubscription_;
    ::std::atomic<bool> started_{false};
    ::std::mutex mutex_;
};

} // namespace rosa::hardware::detail
