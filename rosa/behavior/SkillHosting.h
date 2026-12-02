#pragma once

#include <rosa/behavior/detail/SkillFactoryRegistry.h>
#include <rosa/context/AppContext.h>

#include <memory>
#include <mutex>
#include <utility>
#include <vector>

namespace rosa::behavior {

// Owns one package's Skill Host session in this process. Registry session ids
// and the service publication stay private to the Behavior binding.
class SkillHosting final {
   public:
    static ::std::shared_ptr<SkillHosting> getInstance();
    ~SkillHosting();

    SkillHosting(const SkillHosting&) = delete;
    SkillHosting& operator=(const SkillHosting&) = delete;

    void registerSkills(::std::vector<::rosa::behavior::detail::SharedSkillFactoryRegistration> registrations);
    // The keys must identify the entire registered batch: Registry ends one
    // Host session at a time, including every Skill in that session.
    void unregisterSkills(const ::std::vector<::rosa::behavior::SkillRef>& keys);
    void unregisterSkills(::rosa::behavior::SkillRef key) {
        unregisterSkills(::std::vector<::rosa::behavior::SkillRef>{::std::move(key)});
    }

   private:
    explicit SkillHosting(::std::shared_ptr<::rosa::context::AppContext> context);
    struct HostedSkills;
    ::std::shared_ptr<::rosa::context::AppContext> context_;
    ::std::mutex mutex_;
    bool busy_{false};
    ::std::unique_ptr<HostedSkills> hosted_;
};

} // namespace rosa::behavior
