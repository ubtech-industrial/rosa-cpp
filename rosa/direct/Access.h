#pragma once

#include <memory>
#include <tl/optional.hpp>

#include "rosa/direct/Types.h"

namespace rosa::direct {
struct Principal {
    uint64_t id;
};
struct PeerInfo {
    int32_t processId{};
};
struct Credentials {
    std::string bytes;
};
using CredentialsProvider = std::function<tl::expected<Credentials, Error>()>;
enum class Operation {
    kProvideTopic,
    kPublish,
    kSubscribe,
    kReadHistory,
    kProvideRpc,
    kOpenClient,
    kCall
};
enum class HistoryAccess {
    kAllRetained,
    kSinceAdmission
};

struct AccessContext {
    PeerInfo peer;
    tl::optional<Principal> principal;
    std::string_view channel;
    Operation operation;
};
struct AccessEvent {
    AccessContext access;
    tl::optional<ErrorReason> failure;
};
struct AccessPolicy {
    std::function<tl::expected<Principal, Error>(PeerInfo, const Credentials&)> authenticate;
    std::function<tl::expected<void, Error>(const AccessContext&)> authorize;
    std::function<void(const AccessEvent&)> observe;
    bool allowAnonymous{false};
    HistoryAccess history{HistoryAccess::kAllRetained};
    Duration lifetime{std::chrono::minutes(30)};
};
struct DomainOptions {
    std::shared_ptr<const AccessPolicy> accessPolicy{};
    CredentialsProvider credentialsProvider{};
};

namespace detail {
struct Identity {
    uint64_t id{};
    uint64_t subject{};
    int32_t pid{};
    bool authenticated{};
    tl::optional<Principal> principal() const noexcept {
        if (authenticated)
            return Principal{subject};
        return tl::nullopt;
    }
};
} // namespace detail
struct SampleInfo {
    PeerInfo peer;
    tl::optional<Principal> principal;
    uint64_t associationId{};
};

class Association {
   public:
    uint64_t id() const noexcept {
        return id_;
    }
    bool isActive() const noexcept {
        return active_ && active_();
    }
    Association(uint64_t id, std::function<bool()> active) : id_(id), active_(std::move(active)) {
    }

   private:
    uint64_t id_;
    std::function<bool()> active_;
};
} // namespace rosa::direct
