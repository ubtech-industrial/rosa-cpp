#pragma once

#include <chrono>
#include <mutex>
#include <string>
#include <tl/expected.hpp>
#include <tl/optional.hpp>
#include <vector>

#include "rosa/behavior/detail/SkillHostClients.h"

namespace rosa::behavior::detail {

enum class SkillRegistrationSessionError {
    kAlreadyActive = 0,
    kNotActive = 1,
    kRegistrationRejected = 2,
    kResumeRejected = 3,
};

class SkillRegistrationSession final {
   public:
    explicit SkillRegistrationSession(SkillRegistrationClient& client) : client_(client) {
    }

    async::task<tl::expected<SkillHostSessionLease, SkillRegistrationSessionError>> openSession(
        SkillHostId hostId, tl::optional<std::chrono::nanoseconds> staleTimeout = tl::nullopt);
    async::task<tl::expected<void, SkillRegistrationSessionError>> registerSkills(std::vector<SkillMetadata> metadata);
    async::task<tl::expected<void, SkillRegistrationSessionError>> keepAlive();
    async::task<tl::expected<void, SkillRegistrationSessionError>> closeSession();

    bool active() const;
    bool opened() const;
    bool accepts(const std::string& token) const;
    std::string token() const;
    tl::optional<SkillHostSessionLease> lease() const;
    void invalidate() noexcept;

   private:
    mutable std::mutex mutex_;
    SkillRegistrationClient& client_;
    std::string token_;
    tl::optional<SkillHostSessionLease> lease_;
    bool opened_{false};
    bool active_{false};
};

} // namespace rosa::behavior::detail
