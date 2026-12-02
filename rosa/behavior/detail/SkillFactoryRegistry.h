#pragma once

#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <tl/expected.hpp>
#include <unordered_map>
#include <vector>

#include "rosa/behavior/Skill.h"

namespace rosa::behavior::detail {

enum class SkillFactoryRegistrationError {
    kDuplicate = 0,
    kEmptyFactory = 1,
    kMaximumInstancesZero = 2,
    kMetadataMismatch = 3,
    kEmptyPackageId = 4,
    kEmptySkillId = 5,
    kVersionRequired = 6,
    kRegistrationFailed = 7,
};

enum class SkillFactoryCreateError {
    kNotHosted = 0,
    kMaximumInstancesReached = 1,
    kFactoryFailed = 2,
};

enum class SkillFactoryUnregistrationError {
    kNotHosted = 0,
    kActiveInstances = 1,
};

using UniqueSkillFactory = std::function<std::unique_ptr<Skill>(std::shared_ptr<const SkillMetadata>)>;
using SharedSkillFactory = std::function<std::shared_ptr<Skill>(std::shared_ptr<const SkillMetadata>)>;

struct SharedSkillFactoryRegistration {
    SkillRef key;
    SkillMetadata metadata;
    SharedSkillFactory factory;
};

/**
 * Process-local factory table. Each skill identity owns one factory whose
 * metadata version declares the highest compatible request version.
 */
class SkillFactoryRegistry final {
   public:
    struct Instance {
        std::shared_ptr<Skill> skill;
        // Releasing this lease is the single point at which the active count
        // is decremented, including exception and store-removal paths.
        std::shared_ptr<void> lease;
    };

    tl::expected<void, SkillFactoryRegistrationError> registerSkill(SkillRef key, SkillMetadata metadata,
                                                                    UniqueSkillFactory factory);
    tl::expected<void, SkillFactoryRegistrationError> registerSharedSkill(SkillRef key, SkillMetadata metadata,
                                                                          SharedSkillFactory factory);
    tl::expected<void, SkillFactoryRegistrationError> registerSharedSkills(
        std::vector<SharedSkillFactoryRegistration> registrations);

    tl::expected<Instance, SkillFactoryCreateError> create(const SkillRef& key);

    tl::expected<void, SkillFactoryUnregistrationError> unregisterSkill(const SkillRef& key);

    bool contains(const SkillRef& key) const;
    std::size_t activeInstances(const SkillRef& key) const;
    tl::expected<void, SkillFactoryUnregistrationError> unregisterSkills(const std::vector<SkillRef>& keys);
    void clear();

   private:
    struct Key {
        std::string packageId;
        std::string skillId;
        uint32_t version;

        bool operator==(const Key& other) const noexcept {
            return packageId == other.packageId && skillId == other.skillId && version == other.version;
        }
    };
    struct KeyHash {
        std::size_t operator()(const Key& key) const noexcept;
    };
    struct Entry {
        SkillRef key;
        std::shared_ptr<const SkillMetadata> metadata;
        SharedSkillFactory factory;
        uint32_t activeInstances{0};
    };

    static Key makeKey(const SkillRef& key);

    mutable std::mutex mutex_;
    std::unordered_map<Key, Entry, KeyHash> entries_;
};

} // namespace rosa::behavior::detail
