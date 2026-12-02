// ts2x-generated: DO NOT EDIT.
#pragma once

#include <stdint.h>

#include <chrono>
#include <string>
#include <string_view>
#include <tl/optional.hpp>
#include <unordered_set>

namespace rosa::behavior {

using SkillId = ::std::string;

/**
 * A JSON Schema document that declares its draft through its `$schema` member.
 */
using JsonSchemaDocument = ::std::string;

/**
 * Static metadata declared by a skill developer, without package identity.
 *
 * @par Remarks
 * The package identity is supplied by the registry from the authenticated runtime context.
 * Any change to the instruction, progress or result structure must be published as a new
 * @ref SkillMetadata::version "version"; the previous version stays available.
 */
struct SkillMetadata {
    /**
     * Identifier of the skill, unique within its package.
     */
    SkillId skillId{};
    /**
     * Version of the skill; `none` denotes the initial, unversioned skill.
     */
    ::tl::optional<uint32_t> version{};
    /**
     * Unordered, de-duplicated labels used for discovery.
     *
     * @par Remarks
     * Tags carry no execution semantics.
     */
    ::std::unordered_set<::std::string> tags{};
    /**
     * Whether executions of this skill accept pause and resume requests.
     *
     * @par Remarks
     * A skill that declares pause support must implement
     * @ref SkillLifecycle::onPause and @ref SkillLifecycle::onResume.
     */
    bool supportsPause{};
    /**
     * Whether executions of this skill can report checkpoints and be restored into a paused state.
     *
     * @par Remarks
     * A skill that declares restore support must also declare
     * @ref SkillMetadata::supportsPause and implement @ref SkillLifecycle::onRestore,
     * @ref SkillLifecycle::onPause and @ref SkillLifecycle::onResume.
     */
    bool supportsRestore{};
    /**
     * Maximum number of concurrent in-flight executions across all hosts and all versions of this
     * skill (`packageId` and `skillId`).
     *
     * @par Remarks
     * Must be greater than zero; `none` means at most one in-flight execution across all versions.
     * When multiple versions of the same skill declare different limits, starting or restoring a
     * version is allowed only when the resulting total in-flight count across all versions does not
     * exceed the limit of the requested version or the limit of any currently in-flight version.
     */
    ::tl::optional<uint32_t> maximumInstances{};
    /**
     * Schema of the start instruction.
     *
     * @par Remarks
     * When `none`, the skill starts without an instruction and any supplied instruction
     * is ignored. When declared, an instruction is required and must conform to it.
     */
    ::tl::optional<JsonSchemaDocument> instructionSchema{};
    /**
     * Schema of progress reports; when `none`, the skill must not report progress.
     */
    ::tl::optional<JsonSchemaDocument> progressSchema{};
    /**
     * Schema of the success result; when `none`, the skill must succeed without a result.
     */
    ::tl::optional<JsonSchemaDocument> successResultSchema{};
    /**
     * Schema of the failure result.
     *
     * @par Remarks
     * When `none`, failures use the fixed structure
     * `{"code": <integer>, "message": <string>}`.
     */
    ::tl::optional<JsonSchemaDocument> failureResultSchema{};
    /**
     * UI route of the view dedicated to this skill; `none` when the skill has no view.
     */
    ::tl::optional<::std::string> viewRoute{};
};

/**
 * A UTF-8 encoded JSON document.
 */
using JsonDocument = ::std::string;

/**
 * Transparent identifier aliases; use @ref SkillKey and request records for positional safety.
 */
using SkillPackageId = ::std::string;

using SkillExecutionId = ::std::string;

using SkillHostSessionId = ::std::string;

using WorkflowId = ::std::string;

/**
 * Package and skill identity used by catalog queries.
 */
struct SkillKey {
    SkillPackageId packageId{};
    SkillId skillId{};
};

/**
 * Skill metadata qualified by the identity of the package that provides it.
 */
struct QualifiedSkillMetadata {
    /**
     * Identifier of the package that provides the skill.
     */
    SkillPackageId packageId{};
    /**
     * Metadata declared by the skill developer.
     */
    SkillMetadata metadata{};
};

/**
 * A reference to exactly one skill version.
 *
 * @par Remarks
 * Unversioned and versioned skills with the same `skillId` may coexist; a `none`
 * @ref SkillRef::version "version" refers to the unversioned skill only.
 */
struct SkillRef {
    /**
     * Identifier of the package that provides the skill.
     */
    SkillPackageId packageId{};
    /**
     * Identifier of the skill within its package.
     */
    SkillId skillId{};
    /**
     * Version of the skill; `none` refers to the initial, unversioned skill.
     */
    ::tl::optional<uint32_t> version{};
};

/**
 * Category of the actor that initiated a skill execution.
 */
enum class SkillStarterKind {
    kSystem = 0,
    kWorkflow = 1,
    kParentSkill = 2,
};

inline constexpr ::std::string_view toString(SkillStarterKind value) noexcept {
    switch (value) {
    case SkillStarterKind::kSystem:
        return "System";
    case SkillStarterKind::kWorkflow:
        return "Workflow";
    case SkillStarterKind::kParentSkill:
        return "ParentSkill";
    }
    return {};
}

/**
 * Structured identity of the direct actor that started or restored a skill execution.
 */
struct SkillExecutionStarter {
    SkillStarterKind kind{};
    ::tl::optional<::std::string> actorId{};
};

/**
 * One invocation of a skill with immutable instruction and checkpoint snapshots.
 */
struct SkillExecution {
    /**
     * Identifier assigned by the scheduler, unique among executions.
     */
    SkillExecutionId id{};
    /**
     * The exact skill version being executed.
     */
    SkillRef skillRef{};
    /**
     * Instruction snapshot fixed at start; later edits to its source do not affect it.
     */
    ::tl::optional<JsonDocument> instruction{};
    /**
     * Checkpoint snapshot from a previous execution when restored; `none` when started from the
     * beginning.
     */
    ::tl::optional<JsonDocument> checkpoint{};
    /**
     * The direct actor that started this execution.
     *
     * @par Remarks
     * Set by the scheduler and never supplied by the caller. One of
     * - `system` (`actorId` is `none`) for a root execution started by the system scheduler;
     * - `workflow` (`actorId` is `some(workflowId)`) for a root execution started from a workflow;
     * - `parentSkill` (`actorId` is `some(parentExecutionId)`) for a child execution.
     */
    SkillExecutionStarter starter{};
    /**
     * Time at which the scheduler accepted the start or restore request.
     */
    ::std::chrono::time_point<::std::chrono::system_clock, ::std::chrono::nanoseconds> startedAt{};
};

} // namespace rosa::behavior
