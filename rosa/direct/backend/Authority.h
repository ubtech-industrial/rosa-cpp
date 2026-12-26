#pragma once
#include "rosa/direct/backend/Engine.h"

namespace rosa::direct::backend {
struct Authority {
    Grant owner;
    std::shared_ptr<const AccessPolicy> policy;
    std::shared_ptr<void> listener;
};
tl::expected<Authority, Error> provide(const Runtime&, const Region&, std::shared_ptr<const AccessPolicy>,
                                       const CredentialsProvider&);
tl::expected<Grant, Error> authenticatePublisher(const Runtime&, const Region&, const AccessPolicy&, uint64_t,
                                                 const CredentialsProvider&);
tl::expected<Grant, Error> admit(const Runtime&, uint64_t authority, const CredentialsProvider&);
tl::expected<void, Error> checkAccess(const AccessPolicy&, const AccessContext&) noexcept;
} // namespace rosa::direct::backend
