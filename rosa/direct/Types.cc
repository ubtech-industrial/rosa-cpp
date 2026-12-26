#include "rosa/direct/Types.h"

#include <algorithm>

namespace rosa::direct {
namespace {
bool isValidLocalName(std::string_view raw, size_t maxLength) noexcept {
    auto allowed = [](char c) {
        return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '.' || c == '_' ||
               c == '-' || c == '/';
    };
    return !raw.empty() && raw.size() <= maxLength && raw.front() != '/' && raw.back() != '/' &&
           raw.find("//") == raw.npos && raw.find("..") == raw.npos && std::all_of(raw.begin(), raw.end(), allowed);
}
} // namespace
Deadline Deadline::after(Duration duration) noexcept {
    auto now = Clock::now();
    if (duration <= Duration::zero())
        return at(now);
    if (now > Clock::time_point::max() - duration)
        return at(Clock::time_point::max());
    return at(now + duration);
}
Duration Deadline::remaining() const noexcept {
    auto now = Clock::now();
    if (now >= point_)
        return Duration::zero();
    if (now < Clock::time_point{} && point_ > Clock::time_point::max() + now.time_since_epoch()) {
        return Duration::max();
    }
    return point_ - now;
}
tl::expected<ChannelName, Error> ChannelName::parse(std::string_view raw) {
    if (!isValidLocalName(raw, kMaxLength))
        return detail::fail(ErrorReason::kInvalidName);
    return ChannelName(std::string(raw));
}
tl::expected<ScopeName, Error> ScopeName::parse(std::string_view raw) {
    if (!isValidLocalName(raw, kMaxLength))
        return detail::fail(ErrorReason::kInvalidName, "invalid IPC scope");
    return ScopeName(std::string(raw));
}
ScopeName ScopeName::defaultScope() {
    return ScopeName("default");
}
} // namespace rosa::direct
