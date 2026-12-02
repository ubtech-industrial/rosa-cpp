#pragma once

#include <mutex>
#include <string>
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

    async::task<tl::expected<void, SkillRegistrationSessionError>> registerSession(std::string packageId,
                                                                                   std::vector<SkillMetadata> metadata);
    async::task<tl::expected<void, SkillRegistrationSessionError>> resume();
    async::task<tl::expected<void, SkillRegistrationSessionError>> unregister();

    bool active() const;
    bool accepts(const std::string& token) const;
    std::string token() const;
    void invalidate() noexcept;

   private:
    mutable std::mutex mutex_;
    SkillRegistrationClient& client_;
    std::string token_;
    bool active_{false};
};

} // namespace rosa::behavior::detail
