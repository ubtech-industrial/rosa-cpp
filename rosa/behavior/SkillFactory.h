#pragma once

#include <rosa/Runtime.h>
#include <rosa/behavior/Skill.h>

#include <memory>
#include <utility>

namespace rosa::behavior {

// Default factory for application Skills. A Skill can omit a SkillFactory
// specialization when it provides:
//   static SkillMetadata defaultMetadata();
//   T(std::shared_ptr<const SkillMetadata>, Args...);
//
// The package identity comes from the initialized ROSA runtime, so key() must
// be called after rosa::init(). Stored construction arguments are passed as
// const lvalues on every invocation and create() returns a fresh instance.
template <typename T>
struct SkillFactory {
    static SkillRef key() {
        const auto value = metadata();
        return {value.skillRef.packageId.empty() ? ::rosa::packageId() : value.skillRef.packageId,
                value.skillRef.skillId, value.skillRef.version};
    }

    static SkillMetadata metadata() {
        auto value = T::defaultMetadata();
        if (value.skillRef.packageId.empty())
            value.skillRef.packageId = ::rosa::packageId();
        return value;
    }

    template <typename... Args>
    static std::shared_ptr<Skill> create(std::shared_ptr<const SkillMetadata> value, const Args&... args) {
        return std::make_shared<T>(std::move(value), args...);
    }
};

} // namespace rosa::behavior
