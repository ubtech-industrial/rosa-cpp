#pragma once

#include <chrono>
#include <string>
#include <tl/expected.hpp>

#include "rosa/behavior/detail/LocalSkillExecutionStore.h"

namespace rosa::behavior::detail {

enum class SkillLifecycleError {
    kNotFound = 0,
    kInvalidState = 1,
    kUserCallbackFailed = 2,
};

class SkillLifecycleExecutor final {
   public:
    explicit SkillLifecycleExecutor(LocalSkillExecutionStore& store) : store_(store) {
    }

    tl::expected<void, SkillLifecycleError> start(const std::string& executionId,
                                                  ::rosa::behavior::SkillContext& context,
                                                  tl::optional<::rosa::behavior::JsonDocument> instruction);
    tl::expected<void, SkillLifecycleError> restore(const std::string& executionId,
                                                    ::rosa::behavior::SkillContext& context,
                                                    tl::optional<::rosa::behavior::JsonDocument> instruction,
                                                    ::rosa::behavior::JsonDocument checkpoint);
    tl::expected<std::chrono::duration<int64_t, std::nano>, SkillLifecycleError> pause(const std::string& executionId);
    tl::expected<void, SkillLifecycleError> resume(const std::string& executionId);
    tl::expected<std::chrono::duration<int64_t, std::nano>, SkillLifecycleError> stop(const std::string& executionId);
    bool setEStopState(const std::string& executionId, SkillState state) noexcept;
    bool eStop(const std::string& executionId, bool pausedOrStopped) noexcept;

   private:
    LocalSkillExecutionStore& store_;
};

} // namespace rosa::behavior::detail
