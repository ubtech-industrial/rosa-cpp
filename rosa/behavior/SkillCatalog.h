// ts2x-generated: DO NOT EDIT.
#pragma once

#include <async++.h>
#include <rosa/ErrorHandling.h>

#include <string>
#include <tl/expected.hpp>
#include <tl/optional.hpp>
#include <unordered_set>
#include <vector>

#include "rosa/behavior/SkillTypes.h"

namespace rosa::behavior {

/**
 * Read-only discovery of the skills currently registered on the robot.
 */
class SkillCatalog {
   protected:
    SkillCatalog() = default;

   public:
    SkillCatalog(const SkillCatalog&) = delete;
    SkillCatalog& operator=(const SkillCatalog&) = delete;
    SkillCatalog(SkillCatalog&&) = delete;
    SkillCatalog& operator=(SkillCatalog&&) = delete;
    virtual ~SkillCatalog() = default;

    /**
     * Lists registered skills, optionally filtered by tags.
     *
     * @par Remarks
     * Results are ordered by package ID, then by skill ID, then by version, with the unversioned
     * skill before its versioned skills. Every declared and undeclared JSON schema is reported
     * explicitly.
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param tags `none` lists every skill; otherwise only skills carrying all given tags are
     * listed.
     * @return The matching skills with their package identity.
     */
    virtual ::async::task<
        ::tl::expected<::std::vector<QualifiedSkillMetadata>, ::rosa::Failure<::rosa::TransportError>>>
    listSkills(::tl::optional<::std::unordered_set<::std::string>> tags) const = 0;
    /**
     * Lists all registered versions of one skill in a package.
     *
     * @par Remarks
     * Results are ordered by version, with the unversioned skill (`none`) before its versioned
     * skills. Returns an empty array when the package or skill is not registered.
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param skillKey Package and skill identity.
     * @return All registered versions of the skill.
     */
    virtual ::async::task<
        ::tl::expected<::std::vector<QualifiedSkillMetadata>, ::rosa::Failure<::rosa::TransportError>>>
    listSkillVersions(SkillKey skillKey) const = 0;
    /**
     * Gets one registered skill version.
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param skillRef The exact skill version; a `none` version matches only the unversioned
     * skill.
     * @return The skill, or `none` when it is not registered.
     */
    virtual ::async::task<
        ::tl::expected<::tl::optional<QualifiedSkillMetadata>, ::rosa::Failure<::rosa::TransportError>>>
    getSkill(SkillRef skillRef) const = 0;
};

} // namespace rosa::behavior
