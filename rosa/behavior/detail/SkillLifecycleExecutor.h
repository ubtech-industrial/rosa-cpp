#pragma once

#include <chrono>
#include <string>
#include <tl/expected.hpp>
#include <tl/optional.hpp>

#include "rosa/behavior/detail/LocalSkillExecutionStore.h"

namespace rosa::behavior::detail {

enum class SkillLifecycleError {
    kNotFound = 0,
    kInvalidState = 1,
    kUserCallbackFailed = 2,
};

struct SkillLifecycleFailure {
    SkillLifecycleError code{SkillLifecycleError::kUserCallbackFailed};
    std::string message;
};

class SkillLifecycleExecutor final {
   public:
    explicit SkillLifecycleExecutor(LocalSkillExecutionStore& store) : store_(store) {
    }

    tl::expected<void, SkillLifecycleFailure> start(const std::string& executionId,
                                                    ::rosa::behavior::SkillContext& context,
                                                    tl::optional<::rosa::behavior::JsonDocument> instruction);
    tl::expected<SkillResumeReadiness, SkillLifecycleFailure> restore(
        const std::string& executionId, ::rosa::behavior::SkillContext& context,
        tl::optional<::rosa::behavior::JsonDocument> instruction, ::rosa::behavior::JsonDocument checkpoint);
    tl::expected<void, SkillLifecycleFailure> pause(const std::string& executionId, SkillPauseBoundary boundary);
    tl::expected<void, SkillLifecycleFailure> resume(const std::string& executionId);
    tl::expected<void, SkillLifecycleFailure> stop(const std::string& executionId, SkillStopMode mode);
    bool setEStopState(const std::string& executionId, SkillExecutionState state) noexcept;
    tl::expected<tl::optional<SkillResumeReadiness>, SkillLifecycleFailure> eStop(const std::string& executionId,
                                                                                  SkillEStopOutcome outcome) noexcept;
    bool abort(const std::string& executionId) noexcept;

   private:
    LocalSkillExecutionStore& store_;
};

} // namespace rosa::behavior::detail
