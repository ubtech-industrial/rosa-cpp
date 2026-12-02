#pragma once

#include <unistd.h>

#include <array>
#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <tl/expected.hpp>
#include <tl/optional.hpp>
#include <utility>

#include "rosa/context/detail/BorrowedServicePublication.h"

namespace rosa::hardware::detail {

// Builds a borrowed publication for an iceoryx2 data plane the device layer
// keeps running. The endpoint source reports the real locator only while the
// owner says it is serving; registration never starts or stops that host.
// `serviceName` is the prefix the device host actually serves and the proxy
// reopens, not the Registry service name.
inline ::std::shared_ptr<::rosa::detail::BorrowedServicePublication> makeBorrowedIceoryx2Publication(
    ::std::shared_ptr<void> owner, ::std::function<bool()> running, ::std::string_view serviceName) {
    using PlaneEndpoint = ::rosa::detail::PlaneEndpoint;
    ::std::string name(serviceName);
    return ::std::make_shared<::rosa::detail::BorrowedServicePublication>(
        ::std::move(owner),
        [running = ::std::move(running),
         name = ::std::move(name)]() -> ::tl::expected<::tl::optional<PlaneEndpoint>, ::rosa::RegisterFailure> {
            if (!running())
                return ::tl::optional<PlaneEndpoint>{};
            ::std::array<char, 256> hostname{};
            if (::gethostname(hostname.data(), hostname.size()) != 0)
                return ::tl::make_unexpected(
                    ::rosa::RegisterFailure(::rosa::RegisterError::kUnavailable, 0, "cannot resolve local hostname"));
            hostname.back() = '\0';
            ::rosa::service::Endpoint endpoint;
            endpoint.id = "iceoryx2:" + name;
            endpoint.kind = ::rosa::service::EndpointKind::kIceoryx2;
            endpoint.scope = ::rosa::service::EndpointScope::kIntraHost;
            endpoint.iceoryx2 = ::rosa::service::Iceoryx2Locator{::std::string(hostname.data()), name};
            return ::tl::optional<PlaneEndpoint>{PlaneEndpoint{::std::move(endpoint), 0}};
        });
}

// Device owners expose running(); callers need not spell the probe out.
template <typename Owner>
::std::shared_ptr<::rosa::detail::BorrowedServicePublication> makeBorrowedIceoryx2Publication(
    const ::std::shared_ptr<Owner>& owner, ::std::string_view serviceName) {
    return makeBorrowedIceoryx2Publication(
        ::std::shared_ptr<void>(owner), [owner] { return owner->running(); }, serviceName);
}

} // namespace rosa::hardware::detail
