#pragma once

#include <rosa/behavior/SkillFactory.h>
#include <rosa/behavior/detail/SkillFactoryRegistration.h>
#include <rosa/context/Context.h>

#include <memory>
#include <type_traits>
#include <utility>
#include <vector>

namespace rosa::context {

class AppContext final : public Context {
   public:
    static ::std::shared_ptr<AppContext> getInstance();

    // One process hosts one batch, all from the same package. Failure throws
    // and rolls back this registration. Each SkillFactory provides its identity, metadata and instance creation.
    template <typename... Skills>
    void registerSkill() {
        static_assert(sizeof...(Skills) > 0, "at least one Skill type is required");
        static_assert((::std::is_base_of_v<::rosa::behavior::Skill, Skills> && ...),
                      "registered types must derive from Skill");
        registerSkills({::rosa::behavior::detail::makeSkillRegistration<Skills>()...});
    }

    // Register one Skill with runtime construction dependencies. Arguments are
    // stored by value and reused as const lvalues for each instance creation.
    // This still registers the process's one batch; it does not append to it.
    template <typename T, typename First, typename... Rest>
    void registerSkill(First&& first, Rest&&... rest) {
        registerSkills({::rosa::behavior::detail::makeSkillRegistration<T>(::std::forward<First>(first),
                                                                           ::std::forward<Rest>(rest)...)});
    }

    // The complete registered batch is required; type order does not matter.
    // Active executions or remote refusal leave the batch registered.
    template <typename... Skills>
    void unregisterSkill() {
        static_assert(sizeof...(Skills) > 0, "at least one Skill type is required");
        unregisterSkills({::rosa::behavior::SkillFactory<Skills>::key()...});
    }

   private:
    explicit AppContext(::std::shared_ptr<detail::ContextRuntime> runtime);
    void registerSkills(::std::vector<::rosa::behavior::detail::SharedSkillFactoryRegistration> registrations);
    void unregisterSkills(const ::std::vector<::rosa::behavior::SkillRef>& keys);
};

} // namespace rosa::context
