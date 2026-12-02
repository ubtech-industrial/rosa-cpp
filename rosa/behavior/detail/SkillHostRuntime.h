#pragma once

#include <async++.h>

#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <tl/expected.hpp>
#include <vector>

#include "rosa/behavior/Skill.h"
#include "rosa/behavior/detail/GatewaySkillAdapters.h"
#include "rosa/behavior/detail/SkillHostImpl.h"
#include "rosa/behavior/detail/SkillRegistrationSession.h"

namespace rosa::behavior {

enum class SkillHostRuntimeError {
    kAlreadyRunning = 0,
    kNotConfigured = 1,
    kRegistrationFailed = 2,
    kStopping = 3,
};

/** Public local Host runtime.  It owns no global Scheduler or execution id. */
class SkillHostRuntime final {
   public:
    using ContextDecorator =
        std::function<std::shared_ptr<SkillContext>(SkillExecution, std::shared_ptr<SkillContext>)>;
    using TerminalReleaseCallback = std::function<void(const std::string&)>;

    SkillHostRuntime(std::string packageId, std::shared_ptr<detail::SkillRegistrationClient> registrationClient,
                     std::shared_ptr<detail::SkillExecutionReporter> reporter,
                     std::shared_ptr<detail::ChildSkillClient> childClient, ContextDecorator contextDecorator = {},
                     TerminalReleaseCallback terminalReleaseCallback = {});
    ~SkillHostRuntime() noexcept;

    SkillHostRuntime(const SkillHostRuntime&) = delete;
    SkillHostRuntime& operator=(const SkillHostRuntime&) = delete;

    tl::expected<void, detail::SkillFactoryRegistrationError> registerSkill(SkillRef key, SkillMetadata metadata,
                                                                            detail::UniqueSkillFactory factory);
    tl::expected<void, detail::SkillFactoryRegistrationError> registerSharedSkill(SkillRef key, SkillMetadata metadata,
                                                                                  detail::SharedSkillFactory factory);
    tl::expected<void, detail::SkillFactoryRegistrationError> registerSharedSkills(
        std::vector<detail::SharedSkillFactoryRegistration> registrations);
    tl::expected<void, detail::SkillFactoryUnregistrationError> unregisterSkills(const std::vector<SkillRef>& keys);
    bool hasFactory(const SkillRef& key) const;

    async::task<tl::expected<void, SkillHostRuntimeError>> start();
    async::task<tl::expected<void, SkillHostRuntimeError>> stop();
    // Dispatch a physical/system emergency-stop event to every active Skill.
    // false means the Skill should enter its stopped-safe path; true preserves
    // a paused-safe path for callers that explicitly need it.
    void eStop(bool pausedOrStopped = false) noexcept;
    bool eStopExecution(const std::string& executionId, bool pausedOrStopped) noexcept;
    bool setEStopState(const std::string& executionId, SkillState state) noexcept;
    bool running() const;
    detail::SkillHost* host() const;

   private:
    enum class State {
        kStopped,
        kStarting,
        kRunning,
        kStopping
    };

    std::string packageId_;
    std::shared_ptr<detail::SkillRegistrationClient> registrationClient_;
    std::shared_ptr<detail::SkillExecutionReporter> reporter_;
    std::shared_ptr<detail::ChildSkillClient> childClient_;
    detail::SkillFactoryRegistry factories_;
    detail::LocalSkillExecutionStore store_;
    detail::SkillRegistrationSession session_;
    std::unique_ptr<detail::SkillHostImpl> host_;
    std::vector<SkillMetadata> metadata_;
    mutable std::mutex mutex_;
    State state_{State::kStopped};
};

} // namespace rosa::behavior
