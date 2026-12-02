#pragma once

#include <rosa/hardware/detail/BorrowedIceoryx2Publication.h>

#include <memory>
#include <string>
#include <utility>

namespace rosa::hardware::direct::detail {

// The device owner supplies the locator of its running host. An old
// publication is unavailable if the owner restarts with a different locator.
template <typename Owner>
::std::shared_ptr<::rosa::detail::BorrowedServicePublication> makeBorrowedJointControlServicePublication(
    const ::std::shared_ptr<Owner>& owner) {
    const ::std::string locator = owner ? owner->servicePrefix() : ::std::string{};
    return ::rosa::hardware::detail::makeBorrowedIceoryx2Publication(
        ::std::shared_ptr<void>(owner),
        [owner, locator] { return owner && !locator.empty() && owner->running() && owner->servicePrefix() == locator; },
        locator);
}

} // namespace rosa::hardware::direct::detail
