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

template <typename Service, typename Adapter, typename DataHost>
class GrpcPublicationHost final : public ::rosa::detail::HostedService {
   public:
    GrpcPublicationHost(::std::shared_ptr<Adapter> adapter, ::std::shared_ptr<DataHost> dataHost,
                        ::std::function<bool()> startAdapter = {}, ::std::function<void()> stopAdapter = {})
        : adapter_(::std::move(adapter)),
          dataHost_(::std::move(dataHost)),
          startAdapter_(::std::move(startAdapter)),
          stopAdapter_(::std::move(stopAdapter)),
          grpc_(::rosa::detail::ServiceHostFactory<Service>::create(adapter_)) {
    }

    ::tl::expected<::rosa::service::Endpoint, ::rosa::RegisterFailure> start(const ::std::string& ip) override {
        auto started = dataHost_->acquire();
        if (!started)
            return ::tl::make_unexpected(started.error());
        acquired_ = true;
        adapterStarted_ = static_cast<bool>(startAdapter_);
        if (startAdapter_ && !startAdapter_()) {
            stop();
            return ::tl::make_unexpected(
                ::rosa::RegisterFailure(::rosa::RegisterError::kUnavailable, 0, "direct service stream unavailable"));
        }
        auto endpoint = grpc_->start(ip);
        if (!endpoint)
            stop();
        return endpoint;
    }

    ::tl::expected<void, ::rosa::RegisterFailure> openBusinessAdmission() override {
        return grpc_->openBusinessAdmission();
    }

    void stop() noexcept override {
        if (grpc_)
            grpc_->stop();
        if (adapterStarted_ && stopAdapter_) {
            stopAdapter_();
            adapterStarted_ = false;
        }
        if (acquired_) {
            dataHost_->release();
            acquired_ = false;
        }
    }

   private:
    ::std::shared_ptr<Adapter> adapter_;
    ::std::shared_ptr<DataHost> dataHost_;
    ::std::function<bool()> startAdapter_;
    ::std::function<void()> stopAdapter_;
    ::std::unique_ptr<::rosa::detail::HostedService> grpc_;
    bool acquired_{false};
    bool adapterStarted_{false};
};

template <typename Service, typename Servant, typename IceHost, typename Adapter, bool AdapterNeedsStart = false>
::tl::expected<::rosa::detail::HostedServices, ::rosa::RegisterFailure> makeHardwarePublication(
    ::std::shared_ptr<Servant> servant, ::std::string /*serviceName*/,
    ::std::function<::std::shared_ptr<Adapter>(const ::std::shared_ptr<Servant>&)> makeAdapter,
    typename HardwareDataHost<IceHost, Servant>::Factory makeDataHost = {}) {
    if (!servant)
        return ::tl::make_unexpected(::rosa::RegisterFailure(::rosa::RegisterError::kInvalidArgument));
    if constexpr (::std::is_constructible_v<IceHost, ::std::shared_ptr<Servant>>) {
        if (!makeDataHost)
            makeDataHost = [](const ::std::shared_ptr<Servant>& owned) { return ::std::make_unique<IceHost>(owned); };
    }
    if (!makeDataHost)
        return ::tl::make_unexpected(::rosa::RegisterFailure(::rosa::RegisterError::kInvalidArgument));
    using DataHost = HardwareDataHost<IceHost, Servant>;
    auto dataHost = ::std::make_shared<DataHost>(servant, ::std::move(makeDataHost));

    // The gRPC type publishes only its own channel. A direct host may remain
    // an internal dependency of the adapter; it is not another endpoint of T.
    ::rosa::detail::HostedServices hosts;
    auto adapter = makeAdapter(servant);
    ::std::function<bool()> start;
    ::std::function<void()> stop;
    if constexpr (AdapterNeedsStart) {
        start = [adapter] { return adapter->start(); };
        stop = [adapter] { adapter->stop(); };
    }
    hosts.push_back(::std::make_unique<GrpcPublicationHost<Service, Adapter, DataHost>>(
        ::std::move(adapter), dataHost, ::std::move(start), ::std::move(stop)));
    return hosts;
}

} // namespace rosa::hardware::detail
