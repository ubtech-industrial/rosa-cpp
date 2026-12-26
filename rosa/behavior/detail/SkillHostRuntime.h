#pragma once

#include <async++.h>
#include <rosa/Subscription.h>

#include <chrono>
#include <condition_variable>
#include <deque>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <tl/expected.hpp>
#include <tl/optional.hpp>
#include <unordered_map>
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

/** Public local Host runtime backed by unidirectional SkillHostGateway. */
class SkillHostRuntime final {
   public:
    using ContextDecorator =
        std::function<std::shared_ptr<SkillContext>(SkillExecution, std::shared_ptr<SkillContext>)>;
    using TerminalReleaseCallback = std::function<void(const std::string&)>;

    SkillHostRuntime(std::string packageId, std::shared_ptr<detail::SkillRegistrationClient> registrationClient,
                     std::shared_ptr<detail::SkillExecutionReporter> reporter,
                     std::shared_ptr<detail::ChildSkillClient> childClient, ContextDecorator contextDecorator = {},
                     TerminalReleaseCallback terminalReleaseCallback = {},
                     tl::optional<detail::SkillHostId> hostId = tl::nullopt,
                     tl::optional<std::chrono::nanoseconds> staleTimeout = tl::nullopt);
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

    void eStop(SkillEStopOutcome outcome = SkillEStopOutcome::kStopped) noexcept;
    tl::expected<tl::optional<SkillResumeReadiness>, detail::LocalSkillHostFailure> eStopExecution(
        const std::string& executionId, SkillEStopOutcome outcome) noexcept;
    bool setEStopState(const std::string& executionId, SkillExecutionState state) noexcept;
    bool running() const;
    detail::SkillHostImpl* host() const;
    std::string sessionId() const;

   private:
    enum class State {
        kStopped,
        kStarting,
        kRunning,
        kStopping
    };

    struct ExecutionMailbox {
        std::deque<detail::SkillHostCommand> highPriority;
        std::deque<detail::SkillHostCommand> normal;
        bool active{false};
    };

    void startBackgroundLoops(const detail::SkillHostSessionLease& lease);
    void stopBackgroundLoops() noexcept;
    void enqueueCommand(detail::SkillHostCommand command);
    void runCommandWorker();
    void handleSessionLost(const std::string& observedSessionId) noexcept;

    std::string packageId_;
    detail::SkillHostId hostId_;
    tl::optional<std::chrono::nanoseconds> staleTimeout_;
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
    std::string activeSessionId_;
    bool streamFailed_{false};

    // Background command dispatch & heartbeat state
    std::mutex loopsMutex_;
    ::rosa::Subscription commandSubscription_;
    std::mutex commandMutex_;
    std::condition_variable commandCv_;
    std::unordered_map<std::string, ExecutionMailbox> mailboxes_;
    std::deque<std::string> readyExecutions_;
    std::size_t idleWorkers_{0};
    bool commandStop_{false};
    std::vector<std::thread> commandWorkers_;

    std::mutex heartbeatMutex_;
    std::condition_variable heartbeatCv_;
    bool heartbeatStop_{false};
    std::thread heartbeatThread_;
};

} // namespace rosa::behavior
