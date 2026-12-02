#pragma once

#include <rosa/context/detail/ServiceHosting.h>

#include <string>
#include <tl/expected.hpp>
#include <tl/optional.hpp>
#include <vector>

namespace rosa::context::detail {

// Chooses the single IPv4 address a gRPC Host advertises.
//
// An explicitly configured address is used only after it is proven to be an
// enabled, non-loopback local IPv4 address. Without one, the enabled
// non-loopback local candidates are enumerated: none fails, exactly one is
// used, and several are resolved by the system route to the Registry host.
// There is no synthetic fallback address.
class AdvertiseAddressResolver final {
   public:
    ::tl::expected<::std::string, ::rosa::RegisterFailure> resolve(const ::std::string& advertiseIp,
                                                                   const ::std::string& registryAddress) const;

    // Policy separated from OS enumeration/routing. localAddresses contains
    // addresses on UP interfaces; invalid IPv4 and loopback entries are ignored.
    static ::tl::expected<::std::string, ::rosa::RegisterFailure> select(
        const ::std::vector<::std::string>& localAddresses, const ::std::string& advertiseIp,
        const ::tl::optional<::std::string>& routedAddress = {});
};

} // namespace rosa::context::detail
