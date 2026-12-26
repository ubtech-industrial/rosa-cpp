#pragma once

#include <stdint.h>

#include <cstddef>
#include <functional>
#include <string>
#include <utility>

#include "rosa/direct/Access.h"

namespace rosa::direct {
enum class OverflowPolicy : uint8_t {
    kDropOldest,
    kRejectPublish
};
enum class HistoryReplay : uint8_t {
    kNone,
    kRetained
};
struct TopicOptions {
    std::shared_ptr<const AccessPolicy> accessPolicy{};
    CredentialsProvider credentialsProvider{};
    uint32_t queueDepth{8};
    uint32_t historyDepth{0};
    uint32_t maxSubscribers{8};
    uint32_t maxLeasesPerSubscriber{2};
    uint32_t maxLoans{2};
    uint64_t maxElements{0};
    OverflowPolicy overflowPolicy{OverflowPolicy::kDropOldest};
};
struct SubscriberStats {
    uint64_t droppedSamples{};
    uint64_t skippedSamples{};
    uint32_t queuedSamples{};
    bool publisherOpen{};
};
struct SubscriberOptions {
    HistoryReplay historyReplay{HistoryReplay::kNone};
    CredentialsProvider credentialsProvider{};
};
struct RpcOptions {
    std::shared_ptr<const AccessPolicy> accessPolicy{};
    CredentialsProvider credentialsProvider{};
    uint32_t maxClients{16};
    uint32_t maxInFlightPerClient{4};
    uint64_t maxRequestElements{0};
    uint64_t maxResponseElements{0};
};
struct ClientOptions {
    CredentialsProvider credentialsProvider{};
};
struct WaitSetOptions {
    size_t maxRegistrations{128};
};
struct DispatcherOptions {
    using ErrorHandler = std::function<void(const Error&)>;
    uint32_t workerCount{1};
    std::string threadNamePrefix{"direct-disp"};
    WaitSetOptions waitSet{};
    ErrorHandler onFatalError{};
};
} // namespace rosa::direct
