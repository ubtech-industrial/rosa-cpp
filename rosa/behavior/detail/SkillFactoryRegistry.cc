#include "rosa/behavior/detail/SkillFactoryRegistry.h"

#include <stdexcept>
#include <utility>

namespace rosa::behavior::detail {

namespace {
std::size_t hashCombine(std::size_t seed, std::size_t value) noexcept {
    return seed ^ (value + static_cast<std::size_t>(0x9e3779b9) + (seed << 6) + (seed >> 2));
}

uint32_t versionOrOne(const tl::optional<uint32_t>& version) noexcept {
    return version.value_or(1);
}

template <typename Entry>
bool supports(const Entry& entry, const SkillRef& requested) {
    const auto requestedVersion = versionOrOne(requested.version);
    return requestedVersion == versionOrOne(entry.metadata->version);
}
} // namespace

std::size_t SkillFactoryRegistry::KeyHash::operator()(const Key& key) const noexcept {
    auto result = std::hash<std::string>{}(key.packageId);
    result = hashCombine(result, std::hash<std::string>{}(key.skillId));
    return result;
}

SkillFactoryRegistry::Key SkillFactoryRegistry::makeKey(const SkillRef& key) {
    return {key.packageId, key.skillId, versionOrOne(key.version)};
}

tl::expected<void, SkillFactoryRegistrationError> SkillFactoryRegistry::registerSkill(SkillRef key,
                                                                                      SkillMetadata metadata,
                                                                                      UniqueSkillFactory factory) {
    SharedSkillFactory sharedFactory;
    if (factory) {
        sharedFactory = [factory = std::move(factory)](std::shared_ptr<const SkillMetadata> metadata) {
            return std::shared_ptr<Skill>(factory(std::move(metadata)));
        };
    }
    return registerSharedSkill(std::move(key), std::move(metadata), std::move(sharedFactory));
}

tl::expected<void, SkillFactoryRegistrationError> SkillFactoryRegistry::registerSharedSkill(
    SkillRef key, SkillMetadata metadata, SharedSkillFactory factory) {
    std::vector<SharedSkillFactoryRegistration> registrations;
    registrations.push_back({std::move(key), std::move(metadata), std::move(factory)});
    return registerSharedSkills(std::move(registrations));
}

tl::expected<void, SkillFactoryRegistrationError> SkillFactoryRegistry::registerSharedSkills(
    std::vector<SharedSkillFactoryRegistration> registrations) {
    std::unordered_map<Key, Entry, KeyHash> staged;
    try {
        staged.reserve(registrations.size());
        for (auto& registration : registrations) {
            auto& key = registration.key;
            auto& metadata = registration.metadata;
            if (key.packageId.empty())
                return tl::make_unexpected(SkillFactoryRegistrationError::kEmptyPackageId);
            if (key.skillId.empty())
                return tl::make_unexpected(SkillFactoryRegistrationError::kEmptySkillId);
            const auto implementationVersion = versionOrOne(metadata.version);
            const auto keyVersion = versionOrOne(key.version);
            if (implementationVersion == 0 || keyVersion == 0)
                return tl::make_unexpected(SkillFactoryRegistrationError::kVersionRequired);
            if (!registration.factory)
                return tl::make_unexpected(SkillFactoryRegistrationError::kEmptyFactory);
            if (metadata.maximumInstances && *metadata.maximumInstances == 0)
                return tl::make_unexpected(SkillFactoryRegistrationError::kMaximumInstancesZero);
            if (key.skillId != metadata.skillId || keyVersion != implementationVersion)
                return tl::make_unexpected(SkillFactoryRegistrationError::kMetadataMismatch);
            key.version = implementationVersion;
            metadata.version = implementationVersion;

            auto canonicalMetadata = std::make_shared<const SkillMetadata>(metadata);
            const auto [it, inserted] = staged.emplace(
                makeKey(key), Entry{key, std::move(canonicalMetadata), std::move(registration.factory), 0});
            if (!inserted)
                return tl::make_unexpected(SkillFactoryRegistrationError::kDuplicate);
        }
    } catch (...) {
        return tl::make_unexpected(SkillFactoryRegistrationError::kRegistrationFailed);
    }

    std::lock_guard<std::mutex> lock(mutex_);
    for (const auto& [key, entry] : staged) {
        static_cast<void>(entry);
        if (entries_.find(key) != entries_.end())
            return tl::make_unexpected(SkillFactoryRegistrationError::kDuplicate);
    }
    try {
        entries_.reserve(entries_.size() + staged.size());
    } catch (...) {
        return tl::make_unexpected(SkillFactoryRegistrationError::kRegistrationFailed);
    }
    entries_.merge(staged);
    if (!staged.empty())
        return tl::make_unexpected(SkillFactoryRegistrationError::kRegistrationFailed);
    return {};
}

tl::expected<SkillFactoryRegistry::Instance, SkillFactoryCreateError> SkillFactoryRegistry::create(
    const SkillRef& key) {
    SharedSkillFactory factory;
    std::shared_ptr<const SkillMetadata> metadata;
    std::shared_ptr<void> lease;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        const auto it = entries_.find(makeKey(key));
        if (it == entries_.end() || !supports(it->second, key))
            return tl::make_unexpected(SkillFactoryCreateError::kNotHosted);
        const auto maximumInstances = it->second.metadata->maximumInstances.value_or(1);
        if (it->second.activeInstances >= maximumInstances)
            return tl::make_unexpected(SkillFactoryCreateError::kMaximumInstancesReached);
        factory = it->second.factory;
        metadata = it->second.metadata;
        ++it->second.activeInstances;
        lease = std::shared_ptr<void>(new Key{makeKey(key)}, [this](void* raw) noexcept {
            const auto storedKey = *static_cast<Key*>(raw);
            delete static_cast<Key*>(raw);
            std::lock_guard<std::mutex> guard(mutex_);
            const auto entry = entries_.find(storedKey);
            if (entry != entries_.end() && entry->second.activeInstances > 0)
                --entry->second.activeInstances;
        });
    }

    try {
        auto skill = factory(std::move(metadata));
        if (!skill) {
            lease.reset();
            return tl::make_unexpected(SkillFactoryCreateError::kFactoryFailed);
        }
        return Instance{std::move(skill), std::move(lease)};
    } catch (...) {
        lease.reset();
        return tl::make_unexpected(SkillFactoryCreateError::kFactoryFailed);
    }
}

tl::expected<void, SkillFactoryUnregistrationError> SkillFactoryRegistry::unregisterSkill(const SkillRef& key) {
    std::lock_guard<std::mutex> lock(mutex_);
    const auto entry = entries_.find(makeKey(key));
    if (entry == entries_.end())
        return tl::make_unexpected(SkillFactoryUnregistrationError::kNotHosted);
    if (entry->second.activeInstances != 0)
        return tl::make_unexpected(SkillFactoryUnregistrationError::kActiveInstances);
    entries_.erase(entry);
    return {};
}

bool SkillFactoryRegistry::contains(const SkillRef& key) const {
    std::lock_guard<std::mutex> lock(mutex_);
    const auto entry = entries_.find(makeKey(key));
    return entry != entries_.end() && supports(entry->second, key);
}

std::size_t SkillFactoryRegistry::activeInstances(const SkillRef& key) const {
    std::lock_guard<std::mutex> lock(mutex_);
    const auto it = entries_.find(makeKey(key));
    return it == entries_.end() || !supports(it->second, key) ? 0 : it->second.activeInstances;
}

tl::expected<void, SkillFactoryUnregistrationError> SkillFactoryRegistry::unregisterSkills(
    const std::vector<SkillRef>& keys) {
    std::lock_guard<std::mutex> lock(mutex_);
    for (const auto& key : keys) {
        const auto it = entries_.find(makeKey(key));
        if (it != entries_.end() && it->second.activeInstances != 0)
            return tl::make_unexpected(SkillFactoryUnregistrationError::kActiveInstances);
    }
    for (const auto& key : keys)
        entries_.erase(makeKey(key));
    return {};
}

void SkillFactoryRegistry::clear() {
    std::lock_guard<std::mutex> lock(mutex_);
    entries_.clear();
}

} // namespace rosa::behavior::detail
