#pragma once

#include <grpcpp/grpcpp.h>

#include <algorithm>
#include <charconv>
#include <cstdlib>
#include <numeric>
#include <random>
#include <string>
#include <string_view>
#include <vector>

namespace rosa::detail {

inline constexpr int kGrpcDynamicPortAttempts = 16;

inline bool parseGrpcPort(::std::string_view value, int& port) {
    if (value.empty()) {
        return false;
    }
    const auto* end = value.data() + value.size();
    const auto result = ::std::from_chars(value.data(), end, port);
    return result.ec == ::std::errc{} && result.ptr == end && port > 0 && port <= 65535;
}

inline ::std::vector<int> grpcDynamicPortCandidates(::std::string_view reservedPorts) {
    // Use the IANA dynamic/private port range for dynamic listeners.
    constexpr int kFirstDynamicPort = 49152;
    constexpr int kLastDynamicPort = 65535;
    ::std::vector<int> candidates(kLastDynamicPort - kFirstDynamicPort + 1);
    ::std::iota(candidates.begin(), candidates.end(), kFirstDynamicPort);

    while (!reservedPorts.empty()) {
        const auto comma = reservedPorts.find(',');
        const auto entry = reservedPorts.substr(0, comma);
        const auto dash = entry.find('-');
        int first = 0;
        int last = 0;
        if (!parseGrpcPort(entry.substr(0, dash), first)) {
            return {};
        }
        last = first;
        if (dash != ::std::string_view::npos && (!parseGrpcPort(entry.substr(dash + 1), last) || last < first)) {
            return {};
        }
        candidates.erase(::std::lower_bound(candidates.begin(), candidates.end(), first),
                         ::std::upper_bound(candidates.begin(), candidates.end(), last));
        if (comma == ::std::string_view::npos) {
            break;
        }
        reservedPorts.remove_prefix(comma + 1);
        if (reservedPorts.empty()) {
            return {};
        }
    }
    return candidates;
}

inline bool addGrpcDynamicListeningPort(::grpc::ServerBuilder& builder, int& boundPort) {
    // Set ROSA_GRPC_RESERVED_PORTS before process startup (e.g. "50051,50060-50065").
    static const auto candidates = [] {
        const auto* reservedPorts = ::std::getenv("ROSA_GRPC_RESERVED_PORTS");
        return grpcDynamicPortCandidates(reservedPorts ? reservedPorts : "");
    }();
    if (candidates.empty()) {
        return false;
    }
    static thread_local ::std::mt19937 generator{::std::random_device{}()};
    ::std::uniform_int_distribution<::std::size_t> distribution(0, candidates.size() - 1);
    const int port = candidates[distribution(generator)];

    builder.AddChannelArgument(GRPC_ARG_ALLOW_REUSEPORT, 0);
    builder.AddListeningPort("0.0.0.0:" + ::std::to_string(port), ::grpc::InsecureServerCredentials(), &boundPort);
    return true;
}

} // namespace rosa::detail
