#pragma once

#include <unistd.h>

#include <algorithm>
#include <array>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#include "rosa/context/detail/ServiceHosting.h"

namespace rosa::hardware::detail {

// Hardware measurements live in the direct iceoryx2 port. Keep exactly one
// port owner for every registration, including registrations that publish only
// a gRPC endpoint. Endpoint publication is separate from this data lifetime.
template <typename Host, typename Servant>
class HardwareDataHost final {
   public:
    using Factory = ::std::function<::std::unique_ptr<Host>(const ::std::shared_ptr<Servant>&)>;

    HardwareDataHost(::std::shared_ptr<Servant> servant, Factory factory)
        : servant_(::std::move(servant)), factory_(::std::move(factory)) {
    }

    ::tl::expected<void, ::rosa::RegisterFailure> acquire() {
        ::std::lock_guard<::std::mutex> lock(mutex_);
        if (users_ == 0) {
            host_ = factory_(servant_);
            if (!host_)
                return ::tl::make_unexpected(::rosa::RegisterFailure(::rosa::RegisterError::kUnavailable, 0,
                                                                     "cannot create hardware data host"));
            auto started = host_->start();
            if (!started) {
                auto error = ::rosa::RegisterFailure(::rosa::RegisterError::kUnavailable, started.error().code(),
                                                     started.error().message());
                host_.reset();
                return ::tl::make_unexpected(::std::move(error));
            }
        }
        ++users_;
        return {};
    }

    void release() noexcept {
        ::std::lock_guard<::std::mutex> lock(mutex_);
        if (users_ > 0 && --users_ == 0) {
            host_->stop();
            host_.reset();
        }
    }

   private:
    ::std::shared_ptr<Servant> servant_;
    Factory factory_;
    ::std::mutex mutex_;
    ::std::unique_ptr<Host> host_;
    ::std::size_t users_{0};
};

// Advertises the data plane this registration owns; DataHost acquires it on
// first use and releases it when the last endpoint stops.
template <typename DataHost>
class Iceoryx2PublicationHost final : public ::rosa::detail::HostedService {
   public:
    Iceoryx2PublicationHost(::std::shared_ptr<DataHost> dataHost, ::std::string serviceName)
        : dataHost_(::std::move(dataHost)), serviceName_(::std::move(serviceName)) {
    }

    ::tl::expected<::rosa::service::Endpoint, ::rosa::RegisterFailure> start(const ::std::string&) override {
        ::std::array<char, 256> hostname{};
        if (::gethostname(hostname.data(), hostname.size()) != 0)
            return ::tl::make_unexpected(
                ::rosa::RegisterFailure(::rosa::RegisterError::kUnavailable, 0, "cannot resolve local hostname"));
        hostname.back() = '\0';
        ::rosa::service::Endpoint endpoint;
        endpoint.id = "iceoryx2:" + serviceName_;
        endpoint.kind = ::rosa::service::EndpointKind::kIceoryx2;
        endpoint.scope = ::rosa::service::EndpointScope::kIntraHost;
        endpoint.iceoryx2 = ::rosa::service::Iceoryx2Locator{::std::string(hostname.data()), serviceName_};
        return endpoint;
    }

    ::tl::expected<void, ::rosa::RegisterFailure> openBusinessAdmission() override {
        if (acquired_) {
            return {};
        }
        auto started = dataHost_->acquire();
        if (!started) {
            return ::tl::make_unexpected(started.error());
        }
        acquired_ = true;
        return {};
    }

    void stop() noexcept override {
        if (acquired_) {
            dataHost_->release();
            acquired_ = false;
        }
    }

   private:
    ::std::shared_ptr<DataHost> dataHost_;
    ::std::string serviceName_;
    bool acquired_{false};
};

} // namespace rosa::hardware::detail
