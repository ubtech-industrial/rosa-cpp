#pragma once

#include <rosa/service/ServiceTypes.h>

#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <tl/expected.hpp>
#include <utility>
#include <vector>

#include "rosa/context/detail/ServiceHosting.h"

namespace rosa::detail {

// An endpoint the device layer is serving, with the version of its state the
// snapshot was taken from.
struct PlaneEndpoint {
    ::rosa::service::Endpoint endpoint;
    ::std::uint64_t generation{0};
};

// Publication that borrows a data plane the device layer keeps running. The
// owner supplies the real endpoint while its Host is serving; registration
// advertises that endpoint and never starts or stops the external Host.
// "Borrowed" means the owner keeps Host start/stop authority; it is not a
// non-owning reference (the publication holds the owner shared_ptr).
//
// The endpoint source runs on activate/ready, so it must be cheap and free of
// side effects. It returns nullopt while the Host is not serving.
class BorrowedServicePublication final : public ServicePublication {
   public:
    using EndpointSource = ::std::function<::tl::expected<::tl::optional<PlaneEndpoint>, RegisterFailure>()>;

    BorrowedServicePublication(::std::shared_ptr<void> owner, EndpointSource source)
        : owner_(::std::move(owner)), source_(::std::move(source)) {
    }

    ::tl::expected<::std::vector<::rosa::service::Endpoint>, RegisterFailure> activate(const ::std::string&) override {
        if (!source_) {
            return ::tl::make_unexpected(
                RegisterFailure(RegisterError::kInvalidArgument, 0, "a device endpoint source is required"));
        }
        auto snapshot = source_();
        if (!snapshot) {
            return ::tl::make_unexpected(::std::move(snapshot.error()));
        }
        if (!*snapshot) {
            return ::tl::make_unexpected(
                RegisterFailure(RegisterError::kUnavailable, 0, "device-owned data plane is not running"));
        }
        remember((*snapshot)->generation);
        return ::std::vector<::rosa::service::Endpoint>{::std::move((*snapshot)->endpoint)};
    }

    // Borrowed publication: withdrawing the advertisement must not stop the
    // device-owned Host.
    void deactivate() noexcept override {
    }

    bool ready() const noexcept override {
        if (!source_) {
            return false;
        }
        auto snapshot = source_();
        return snapshot && *snapshot;
    }

    // The state version observed when the publication was last activated.
    ::std::uint64_t generation() const noexcept {
        ::std::lock_guard<::std::mutex> lock(mutex_);
        return generation_;
    }

   private:
    void remember(::std::uint64_t generation) const {
        ::std::lock_guard<::std::mutex> lock(mutex_);
        generation_ = generation;
    }

    ::std::shared_ptr<void> owner_;
    EndpointSource source_;
    mutable ::std::mutex mutex_;
    mutable ::std::uint64_t generation_{0};
};

} // namespace rosa::detail
