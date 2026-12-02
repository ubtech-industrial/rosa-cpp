#include "rosa/context/detail/AdvertiseAddressResolver.h"

#include <arpa/inet.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <netdb.h>
#include <sys/socket.h>
#include <unistd.h>

#include <set>
#include <string>
#include <tl/optional.hpp>

namespace rosa::context::detail {
namespace {

::tl::optional<::std::string> routeSourceAddress(const ::std::string& host) {
    addrinfo hints{};
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_DGRAM;
    addrinfo* addresses = nullptr;
    if (getaddrinfo(host.c_str(), "9", &hints, &addresses) != 0) {
        return ::tl::nullopt;
    }
    ::tl::optional<::std::string> source;
    for (auto* address = addresses; address != nullptr && !source; address = address->ai_next) {
        const int socketFd = socket(address->ai_family, address->ai_socktype, address->ai_protocol);
        if (socketFd < 0) {
            continue;
        }
        if (connect(socketFd, address->ai_addr, address->ai_addrlen) == 0) {
            sockaddr_in local{};
            socklen_t length = sizeof(local);
            char buffer[INET_ADDRSTRLEN];
            if (getsockname(socketFd, reinterpret_cast<sockaddr*>(&local), &length) == 0 &&
                inet_ntop(AF_INET, &local.sin_addr, buffer, sizeof(buffer))) {
                source = buffer;
            }
        }
        close(socketFd);
    }
    freeaddrinfo(addresses);
    return source;
}

::std::string registryHost(const ::std::string& address) {
    if (!address.empty() && address.front() == '[') {
        const auto end = address.find(']');
        return end == ::std::string::npos ? ::std::string{} : address.substr(1, end - 1);
    }
    const auto separator = address.rfind(':');
    return separator == ::std::string::npos ? address : address.substr(0, separator);
}

bool isLoopback(const ::std::string& address) {
    in_addr parsed{};
    if (inet_pton(AF_INET, address.c_str(), &parsed) != 1) {
        return false;
    }
    // 127.0.0.0/8
    return (ntohl(parsed.s_addr) >> 24) == 127;
}

} // namespace

::tl::expected<::std::string, ::rosa::RegisterFailure> AdvertiseAddressResolver::resolve(
    const ::std::string& advertiseIp, const ::std::string& registryAddress) const {
    ifaddrs* interfaces = nullptr;
    if (getifaddrs(&interfaces) != 0) {
        return ::tl::make_unexpected(
            ::rosa::RegisterFailure(::rosa::RegisterError::kUnavailable, 0, "cannot list network interfaces"));
    }
    ::std::set<::std::string> candidates;
    for (auto* entry = interfaces; entry != nullptr; entry = entry->ifa_next) {
        if (!entry->ifa_addr || entry->ifa_addr->sa_family != AF_INET || !(entry->ifa_flags & IFF_UP) ||
            (entry->ifa_flags & IFF_LOOPBACK)) {
            continue;
        }
        char address[INET_ADDRSTRLEN];
        const auto* ipv4 = reinterpret_cast<const sockaddr_in*>(entry->ifa_addr);
        if (inet_ntop(AF_INET, &ipv4->sin_addr, address, sizeof(address))) {
            candidates.emplace(address);
        }
    }
    freeifaddrs(interfaces);

    const auto routed = advertiseIp.empty() && candidates.size() > 1 ? routeSourceAddress(registryHost(registryAddress))
                                                                     : ::tl::nullopt;
    return select(::std::vector<::std::string>(candidates.begin(), candidates.end()), advertiseIp, routed);
}

::tl::expected<::std::string, ::rosa::RegisterFailure> AdvertiseAddressResolver::select(
    const ::std::vector<::std::string>& localAddresses, const ::std::string& advertiseIp,
    const ::tl::optional<::std::string>& routed) {
    ::std::set<::std::string> candidates;
    for (const auto& address : localAddresses) {
        in_addr parsed{};
        if (inet_pton(AF_INET, address.c_str(), &parsed) == 1 && !isLoopback(address)) {
            candidates.insert(address);
        }
    }
    if (!advertiseIp.empty()) {
        in_addr parsed{};
        if (inet_pton(AF_INET, advertiseIp.c_str(), &parsed) != 1) {
            return ::tl::make_unexpected(::rosa::RegisterFailure(::rosa::RegisterError::kInvalidArgument, 0,
                                                                 "advertise_ip is not a valid IPv4 address"));
        }
        if (isLoopback(advertiseIp)) {
            return ::tl::make_unexpected(::rosa::RegisterFailure(::rosa::RegisterError::kInvalidArgument, 0,
                                                                 "advertise_ip must not be a loopback address"));
        }
        if (candidates.count(advertiseIp) == 0) {
            return ::tl::make_unexpected(
                ::rosa::RegisterFailure(::rosa::RegisterError::kUnavailable, 0,
                                        "advertise_ip is not an enabled local non-loopback IPv4 address"));
        }
        return advertiseIp;
    }

    if (candidates.empty()) {
        return ::tl::make_unexpected(
            ::rosa::RegisterFailure(::rosa::RegisterError::kUnavailable, 0, "no active non-loopback IPv4 address"));
    }
    if (candidates.size() == 1) {
        return *candidates.begin();
    }
    if (routed && candidates.count(*routed) != 0) {
        return *routed;
    }
    return ::tl::make_unexpected(
        ::rosa::RegisterFailure(::rosa::RegisterError::kUnavailable, 0,
                                "cannot select an advertise IPv4 address; configure advertise_ip explicitly"));
}

} // namespace rosa::context::detail
