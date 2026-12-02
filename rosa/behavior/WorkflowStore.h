// ts2x-generated: DO NOT EDIT.
#pragma once

#include <async++.h>
#include <rosa/ErrorHandling.h>
#include <rosa/EventStream.h>

#include <chrono>
#include <string>
#include <string_view>
#include <tl/expected.hpp>
#include <tl/optional.hpp>
#include <unordered_set>
#include <vector>

#include "rosa/behavior/SkillTypes.h"

namespace rosa::behavior {

struct WorkflowChangeEvent;
struct Workflow;
enum class CreateWorkflowError;
struct CreateWorkflowInput;
enum class UpdateWorkflowError;
struct UpdateWorkflowInput;
enum class DeleteWorkflowError;
/**
 * Persistent store of user-defined workflows.
 *
 * @par Remarks
 * A workflow is orchestrated from skills, with binding a single skill version as its simplest
 * form. Workflows stay readable while their referenced skills are unavailable. Changes never
 * affect executions that have already started, which keep their own snapshot.
 */
class WorkflowStore {
   protected:
    WorkflowStore() = default;

   public:
    WorkflowStore(const WorkflowStore&) = delete;
    WorkflowStore& operator=(const WorkflowStore&) = delete;
    WorkflowStore(WorkflowStore&&) = delete;
    WorkflowStore& operator=(WorkflowStore&&) = delete;
    virtual ~WorkflowStore() = default;

    /**
     * Changes made to workflows after subscription.
     */
    virtual ::rosa::EventStream<WorkflowChangeEvent, ::rosa::Issue<::rosa::TransportError>> changeEvents() const = 0;

    /**
     * Creates a workflow.
     *
     * @par Remarks
     * In @ref CreateWorkflowInput::spec, the specification matching @ref WorkflowSpec::mode
     * must be provided and the other must be `none`. For a @ref WorkflowMode::SingleSkill
     * workflow, when the bound skill declares no instruction schema, the preset instruction is
     * ignored and saved as `none`. Publishes a @ref WorkflowChangeKind::Created event.
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param input The workflow definition.
     * @return The created workflow with a new identifier.
     * @throws @ref CreateWorkflowError::WorkflowValidationFailed The name is empty, the
     * specification does not match @ref WorkflowSpec::mode, or the orchestration definition is
     * invalid.
     * @throws @ref CreateWorkflowError::SkillNotAvailable A referenced skill is not registered or
     * not available.
     * @throws @ref CreateWorkflowError::InstructionValidationFailed A preset instruction does not
     * conform to the instruction schema of its skill.
     */
    virtual ::async::task<::tl::expected<Workflow, ::rosa::Failure<CreateWorkflowError, ::rosa::TransportError>>>
    createWorkflow(CreateWorkflowInput input) = 0;
    /**
     * Lists all workflows.
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @return All workflows in ascending order of creation time; updates do not change the order.
     */
    virtual ::async::task<::tl::expected<::std::vector<Workflow>, ::rosa::Failure<::rosa::TransportError>>>
    listWorkflows() const = 0;
    /**
     * Finds one workflow.
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param workflowId Identifier of the workflow.
     * @return The workflow, or `none` when it does not exist.
     */
    virtual ::async::task<::tl::expected<::tl::optional<Workflow>, ::rosa::Failure<::rosa::TransportError>>>
    getWorkflow(WorkflowId workflowId) const = 0;
    /**
     * Replaces the editable data of a workflow.
     *
     * @par Remarks
     * This is a full update; `none` clears an optional field. @ref WorkflowSpec::mode is fixed at
     * creation; for a @ref WorkflowMode::SingleSkill workflow,
     * @ref SingleSkillWorkflowSpec::skillRef is also fixed at creation and only its preset
     * instruction may be updated, whereas for an @ref WorkflowMode::Orchestrated workflow the
     * orchestration definition may be replaced. Display data can be updated while referenced skills
     * are unavailable as long as the specification is unchanged. Publishes a
     * @ref WorkflowChangeKind::Updated event.
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param workflowId Identifier of the workflow.
     * @param input The complete new editable data.
     * @return The updated workflow.
     * @throws @ref UpdateWorkflowError::WorkflowNotFound The workflow does not exist.
     * @throws @ref UpdateWorkflowError::WorkflowValidationFailed The name is empty, the mode or a
     * fixed skill reference was changed, or the specification is invalid.
     * @throws @ref UpdateWorkflowError::SkillNotAvailable A skill newly referenced by an updated
     * orchestration specification is not registered or not available.
     * @throws @ref UpdateWorkflowError::InstructionValidationFailed An instruction is changed and
     * does not conform to the instruction schema, or cannot be validated because the skill is
     * unavailable.
     */
    virtual ::async::task<::tl::expected<Workflow, ::rosa::Failure<UpdateWorkflowError, ::rosa::TransportError>>>
    updateWorkflow(WorkflowId workflowId, UpdateWorkflowInput input) = 0;
    /**
     * Deletes workflows atomically.
     *
     * @par Remarks
     * Unknown identifiers are ignored. If any target workflow is currently in
     * @ref WorkflowState::Paused or @ref WorkflowState::Interrupted, its suspended execution and
     * persisted checkpoint are automatically aborted and cleaned up before deletion. If any target
     * workflow has an actively running or transitioning execution (@ref WorkflowState::Pending,
     * @ref WorkflowState::Running, @ref WorkflowState::Pausing, @ref WorkflowState::Resuming
     * or @ref WorkflowState::Stopping), no workflow is deleted and
     * @ref DeleteWorkflowError::WorkflowExecutionActivelyRunning is returned. Publishes one
     * @ref WorkflowChangeKind::Deleted event listing the deleted workflows.
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     * @param workflowIds Identifiers of the workflows to delete.
     * @throws @ref DeleteWorkflowError::WorkflowExecutionActivelyRunning A target workflow has an active
     * execution that is not paused or interrupted.
     */
    virtual ::async::task<::tl::expected<void, ::rosa::Failure<DeleteWorkflowError, ::rosa::TransportError>>>
    deleteWorkflows(::std::unordered_set<::std::string> workflowIds) = 0;
};

/**
 * Kinds of workflow changes.
 */
enum class WorkflowChangeKind {
    kCreated = 0,
    kUpdated = 1,
    kDeleted = 2,
};

inline constexpr ::std::string_view toString(WorkflowChangeKind value) noexcept {
    switch (value) {
    case WorkflowChangeKind::kCreated:
        return "Created";
    case WorkflowChangeKind::kUpdated:
        return "Updated";
    case WorkflowChangeKind::kDeleted:
        return "Deleted";
    }
    return {};
}

/**
 * A change made to one or more workflows.
 */
struct WorkflowChangeEvent {
    /**
     * The kind of change.
     */
    WorkflowChangeKind kind{};
    /**
     * Identifiers of the changed workflows.
     */
    ::std::vector<WorkflowId> workflowIds{};
    /**
     * Time at which the change was made.
     */
    ::std::chrono::time_point<::std::chrono::system_clock, ::std::chrono::nanoseconds> occurredAt{};
};

/**
 * Execution mode of a workflow.
 */
enum class WorkflowMode {
    kSingleSkill = 0,
    kOrchestrated = 1,
};

inline constexpr ::std::string_view toString(WorkflowMode value) noexcept {
    switch (value) {
    case WorkflowMode::kSingleSkill:
        return "SingleSkill";
    case WorkflowMode::kOrchestrated:
        return "Orchestrated";
    }
    return {};
}

/**
 * Specification of a workflow that directly binds a single skill version.
 */
struct SingleSkillWorkflowSpec {
    /**
     * The exact skill version the workflow executes; fixed at creation.
     */
    SkillRef skillRef{};
    /**
     * Instruction used when the workflow is started from its initial state.
     */
    ::tl::optional<JsonDocument> presetInstruction{};
};

/**
 * Specification of a declaratively orchestrated workflow.
 *
 * @par Remarks
 * Reserved for multi-skill orchestration definitions configured on the robot UI.
 */
struct OrchestratedWorkflowSpec {
    /**
     * Declarative orchestration definition document.
     */
    JsonDocument definition{};
};

/**
 * Specification of how a workflow orchestrates skills.
 */
struct WorkflowSpec {
    /**
     * Execution mode of the workflow; fixed at creation.
     */
    WorkflowMode mode{};
    /**
     * Single-skill specification; present when @ref WorkflowSpec::mode is
     * @ref WorkflowMode::SingleSkill and `none` otherwise.
     */
    ::tl::optional<SingleSkillWorkflowSpec> singleSkill{};
    /**
     * Orchestrated specification; present when @ref WorkflowSpec::mode is
     * @ref WorkflowMode::Orchestrated and `none` otherwise.
     */
    ::tl::optional<OrchestratedWorkflowSpec> orchestrated{};
};

/**
 * A saved, user-configurable task orchestrated from one or more skills.
 */
struct Workflow {
    /**
     * Identifier assigned by the repository.
     */
    WorkflowId id{};
    /**
     * Identifier assigned by the cloud after synchronization; `none` until synchronized.
     */
    ::tl::optional<::std::string> remoteId{};
    /**
     * Display name.
     */
    ::std::string name{};
    /**
     * Optional description.
     */
    ::tl::optional<::std::string> description{};
    /**
     * Optional icon.
     */
    ::tl::optional<::std::string> icon{};
    /**
     * Skill orchestration specification of the workflow.
     */
    WorkflowSpec spec{};
    /**
     * Time of creation.
     */
    ::std::chrono::time_point<::std::chrono::system_clock, ::std::chrono::nanoseconds> createdAt{};
    /**
     * Time of the latest update.
     */
    ::std::chrono::time_point<::std::chrono::system_clock, ::std::chrono::nanoseconds> updatedAt{};
};

/**
 * Errors of @ref WorkflowStore::createWorkflow.
 */
enum class CreateWorkflowError {
    kWorkflowValidationFailed = 0,
    kSkillNotAvailable = 1,
    kInstructionValidationFailed = 2,
};

inline constexpr ::std::string_view toString(CreateWorkflowError value) noexcept {
    switch (value) {
    case CreateWorkflowError::kWorkflowValidationFailed:
        return "WorkflowValidationFailed";
    case CreateWorkflowError::kSkillNotAvailable:
        return "SkillNotAvailable";
    case CreateWorkflowError::kInstructionValidationFailed:
        return "InstructionValidationFailed";
    }
    return {};
}

/**
 * Data of a workflow to create.
 */
struct CreateWorkflowInput {
    /**
     * Non-empty display name; uniqueness is not required.
     */
    ::std::string name{};
    /**
     * Optional description.
     */
    ::tl::optional<::std::string> description{};
    /**
     * Optional icon.
     */
    ::tl::optional<::std::string> icon{};
    /**
     * Skill orchestration specification of the workflow.
     */
    WorkflowSpec spec{};
};

/**
 * Errors of @ref WorkflowStore::updateWorkflow.
 */
enum class UpdateWorkflowError {
    kWorkflowNotFound = 0,
    kWorkflowValidationFailed = 1,
    kSkillNotAvailable = 2,
    kInstructionValidationFailed = 3,
};

inline constexpr ::std::string_view toString(UpdateWorkflowError value) noexcept {
    switch (value) {
    case UpdateWorkflowError::kWorkflowNotFound:
        return "WorkflowNotFound";
    case UpdateWorkflowError::kWorkflowValidationFailed:
        return "WorkflowValidationFailed";
    case UpdateWorkflowError::kSkillNotAvailable:
        return "SkillNotAvailable";
    case UpdateWorkflowError::kInstructionValidationFailed:
        return "InstructionValidationFailed";
    }
    return {};
}

/**
 * Mutable portion of a workflow specification; mode and single-skill binding are immutable.
 */
struct UpdateWorkflowSpec {
    ::tl::optional<JsonDocument> singleSkillPresetInstruction{};
    ::tl::optional<OrchestratedWorkflowSpec> orchestrated{};
};

/**
 * Complete editable data of a workflow, replacing the current data.
 */
struct UpdateWorkflowInput {
    /**
     * Non-empty display name; uniqueness is not required.
     */
    ::std::string name{};
    /**
     * Optional description; `none` clears it.
     */
    ::tl::optional<::std::string> description{};
    /**
     * Optional icon; `none` clears it.
     */
    ::tl::optional<::std::string> icon{};
    /**
     * Updated skill orchestration specification of the workflow.
     */
    UpdateWorkflowSpec spec{};
};

/**
 * Errors of @ref WorkflowStore::deleteWorkflows.
 */
enum class DeleteWorkflowError {
    kWorkflowExecutionActivelyRunning = 0,
};

inline constexpr ::std::string_view toString(DeleteWorkflowError value) noexcept {
    switch (value) {
    case DeleteWorkflowError::kWorkflowExecutionActivelyRunning:
        return "WorkflowExecutionActivelyRunning";
    }
    return {};
}

} // namespace rosa::behavior
