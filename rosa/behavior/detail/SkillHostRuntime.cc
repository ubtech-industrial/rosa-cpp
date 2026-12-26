#include "rosa/behavior/detail/SkillHostRuntime.h"

#include <algorithm>
#include <cctype>
#include <utility>

namespace rosa::behavior {
namespace {

detail::SkillHostId sanitizeHostId(const std::string& raw) {
    std::string sanitized;
    sanitized.reserve(raw.size());
    for (unsigned char ch : raw) {
        const char lower = static_cast<char>(std::tolower(ch));
        if ((lower >= 'a' && lower <= 'z') || (lower >= '0' && lower <= '9') || lower == '.' || lower == '_' ||
            lower == '-') {
            sanitized.push_back(lower);
        } else {
            sanitized.push_back('-');
        }
    }
    while (!sanitized.empty() && !std::isalnum(static_cast<unsigned char>(sanitized.front())))
        sanitized.erase(sanitized.begin());
    return sanitized.empty() ? detail::SkillHostId{"skill-host"} : sanitized;
}

} // namespace

SkillHostRuntime::SkillHostRuntime(std::string packageId,
                                   std::shared_ptr<detail::SkillRegistrationClient> registrationClient,
                                   std::shared_ptr<detail::SkillExecutionReporter> reporter,
                                   std::shared_ptr<detail::ChildSkillClient> childClient,
                                   ContextDecorator contextDecorator, TerminalReleaseCallback terminalReleaseCallback,
                                   tl::optional<detail::SkillHostId> hostId,
                                   tl::optional<std::chrono::nanoseconds> staleTimeout)
    : packageId_(std::move(packageId)),
      hostId_(hostId && !hostId->empty() ? std::move(*hostId) : sanitizeHostId(packageId_)),
      staleTimeout_(staleTimeout),
      registrationClient_(std::move(registrationClient)),
      reporter_(std::move(reporter)),
      childClient_(std::move(childClient)),
      session_(*registrationClient_) {
    host_ = std::make_unique<detail::SkillHostImpl>(
        factories_, store_, *reporter_, *childClient_, [this] { return session_.token(); },
        [this](const std::string& token) { return session_.accepts(token); }, std::move(contextDecorator),
        std::move(terminalReleaseCallback));
}

SkillHostRuntime::~SkillHostRuntime() noexcept {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        state_ = State::kStopping;
        activeSessionId_.clear();
    }
    stopBackgroundLoops();
    session_.invalidate();
    host_.reset();
    store_.clear();
}

tl::expected<void, detail::SkillFactoryRegistrationError> SkillHostRuntime::registerSkill(
    SkillRef key, SkillMetadata metadata, detail::UniqueSkillFactory factory) {
    detail::SharedSkillFactory sharedFactory;
    if (factory) {
        sharedFactory = [factory = std::move(factory)](std::shared_ptr<const SkillMetadata> canonicalMetadata) {
            return std::shared_ptr<Skill>(factory(std::move(canonicalMetadata)));
        };
    }
    std::vector<detail::SharedSkillFactoryRegistration> registrations;
    registrations.push_back({std::move(key), std::move(metadata), std::move(sharedFactory)});
    return registerSharedSkills(std::move(registrations));
}

tl::expected<void, detail::SkillFactoryRegistrationError> SkillHostRuntime::registerSharedSkill(
    SkillRef key, SkillMetadata metadata, detail::SharedSkillFactory factory) {
    std::vector<detail::SharedSkillFactoryRegistration> registrations;
    registrations.push_back({std::move(key), std::move(metadata), std::move(factory)});
    return registerSharedSkills(std::move(registrations));
}

tl::expected<void, detail::SkillFactoryRegistrationError> SkillHostRuntime::registerSharedSkills(
    std::vector<detail::SharedSkillFactoryRegistration> registrations) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (state_ != State::kStopped)
        return tl::make_unexpected(detail::SkillFactoryRegistrationError::kDuplicate);
    std::vector<SkillMetadata> updatedMetadata;
    try {
        updatedMetadata = metadata_;
        updatedMetadata.reserve(metadata_.size() + registrations.size());
        for (auto& registration : registrations) {
            if (registration.key.packageId != packageId_)
                return tl::make_unexpected(detail::SkillFactoryRegistrationError::kMetadataMismatch);
            if (registration.metadata.skillRef.packageId.empty())
                registration.metadata.skillRef.packageId = packageId_;
            if (registration.key.version == 0 || registration.metadata.skillRef.version == 0 ||
                registration.key.version != registration.metadata.skillRef.version ||
                registration.key.skillId != registration.metadata.skillRef.skillId ||
                registration.metadata.skillRef.packageId != packageId_)
                return tl::make_unexpected(detail::SkillFactoryRegistrationError::kMetadataMismatch);
            if (registration.metadata.displayName.empty())
                registration.metadata.displayName = registration.metadata.skillRef.skillId;
            updatedMetadata.push_back(registration.metadata);
        }
    } catch (...) {
        return tl::make_unexpected(detail::SkillFactoryRegistrationError::kRegistrationFailed);
    }
    auto result = factories_.registerSharedSkills(std::move(registrations));
    if (!result)
        return result;
    metadata_.swap(updatedMetadata);
    return {};
}

tl::expected<void, detail::SkillFactoryUnregistrationError> SkillHostRuntime::unregisterSkills(
    const std::vector<SkillRef>& keys) {
    std::lock_guard<std::mutex> lock(mutex_);
    auto result = factories_.unregisterSkills(keys);
    if (!result)
        return result;
    metadata_.erase(
        std::remove_if(metadata_.begin(), metadata_.end(),
                       [&keys, this](const SkillMetadata& metadata) {
                           return std::any_of(keys.begin(), keys.end(), [this, &metadata](const SkillRef& key) {
                               return key.packageId == packageId_ && key.skillId == metadata.skillRef.skillId &&
                                      key.version == metadata.skillRef.version;
                           });
                       }),
        metadata_.end());
    return {};
}

bool SkillHostRuntime::hasFactory(const SkillRef& key) const {
    std::lock_guard<std::mutex> lock(mutex_);
    return factories_.contains(key);
}

void SkillHostRuntime::enqueueCommand(detail::SkillHostCommand command) {
    constexpr std::size_t kMaxCommandWorkers = 16;
    {
        std::lock_guard<std::mutex> lock(commandMutex_);
        if (commandStop_)
            return;
        const std::string execId = command.executionId;
        const bool urgent = command.kind == detail::SkillHostCommandKind::kEStop ||
                            command.kind == detail::SkillHostCommandKind::kAbort;
        auto& mailbox = mailboxes_[execId];
        const bool hasPendingCreate =
            std::any_of(mailbox.normal.begin(), mailbox.normal.end(), [](const detail::SkillHostCommand& queued) {
                return queued.kind == detail::SkillHostCommandKind::kStart ||
                       queued.kind == detail::SkillHostCommandKind::kRestore;
            });
        if (urgent && !hasPendingCreate)
            mailbox.highPriority.push_back(std::move(command));
        else
            mailbox.normal.push_back(std::move(command));
        if (!mailbox.active) {
            mailbox.active = true;
            if (urgent)
                readyExecutions_.push_front(execId);
            else
                readyExecutions_.push_back(execId);
            if (idleWorkers_ == 0 && commandWorkers_.size() < kMaxCommandWorkers)
                commandWorkers_.emplace_back([this] { runCommandWorker(); });
        }
    }
    commandCv_.notify_one();
}

void SkillHostRuntime::runCommandWorker() {
    for (;;) {
        std::string execId;
        detail::SkillHostCommand cmd;
        {
            std::unique_lock<std::mutex> lock(commandMutex_);
            ++idleWorkers_;
            commandCv_.wait(lock, [this] { return commandStop_ || !readyExecutions_.empty(); });
            --idleWorkers_;
            if (commandStop_ && readyExecutions_.empty())
                return;
            if (readyExecutions_.empty())
                continue;
            execId = std::move(readyExecutions_.front());
            readyExecutions_.pop_front();
            auto it = mailboxes_.find(execId);
            if (it == mailboxes_.end())
                continue;
            if (!it->second.highPriority.empty()) {
                cmd = std::move(it->second.highPriority.front());
                it->second.highPriority.pop_front();
            } else if (!it->second.normal.empty()) {
                cmd = std::move(it->second.normal.front());
                it->second.normal.pop_front();
            } else {
                mailboxes_.erase(it);
                continue;
            }
        }

        if (host_) {
            try {
                host_->handleCommand(cmd);
            } catch (...) {
            }
        }

        {
            std::lock_guard<std::mutex> lock(commandMutex_);
            auto it = mailboxes_.find(execId);
            if (it != mailboxes_.end()) {
                const bool hasHigh = !it->second.highPriority.empty();
                const bool hasNormal = !it->second.normal.empty();
                if ((!hasHigh && !hasNormal) || commandStop_) {
                    mailboxes_.erase(it);
                } else {
                    if (hasHigh)
                        readyExecutions_.push_front(execId);
                    else
                        readyExecutions_.push_back(execId);
                    commandCv_.notify_one();
                }
            }
        }
    }
}

void SkillHostRuntime::handleSessionLost(const std::string& observedSessionId) noexcept {
    bool abortOrphans = false;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (state_ == State::kStopping || state_ == State::kStopped)
            return;
        if (activeSessionId_.empty() || activeSessionId_ != observedSessionId)
            return;
        activeSessionId_.clear();
        if (state_ == State::kStarting) {
            streamFailed_ = true;
            session_.invalidate();
            return;
        }
        state_ = State::kStopped;
        abortOrphans = true;
    }

    session_.invalidate();
    {
        std::lock_guard<std::mutex> lock(heartbeatMutex_);
        heartbeatStop_ = true;
    }
    heartbeatCv_.notify_all();
    {
        std::lock_guard<std::mutex> lock(commandMutex_);
        commandStop_ = true;
        readyExecutions_.clear();
        mailboxes_.clear();
    }
    commandCv_.notify_all();

    if (abortOrphans) {
        if (host_)
            host_->eStop(SkillEStopOutcome::kStopped);
        store_.clear();
    }
}

void SkillHostRuntime::startBackgroundLoops(const detail::SkillHostSessionLease& lease) {
    std::lock_guard<std::mutex> loopsLock(loopsMutex_);
    {
        std::lock_guard<std::mutex> lock(commandMutex_);
        mailboxes_.clear();
        readyExecutions_.clear();
        idleWorkers_ = 0;
        commandStop_ = false;
        commandWorkers_.emplace_back([this] { runCommandWorker(); });
    }

    const std::string observedSessionId = lease.sessionId;
    auto commandStream = registrationClient_->observeCommands(lease.sessionId);
    commandSubscription_ = commandStream.subscribe(
        [this, observedSessionId](
            const ::rosa::EventFrame<detail::SkillHostCommand,
                                     ::rosa::ErrorSet<detail::SkillHostSessionError, ::rosa::remote::TransportError>>&
                frame) {
            if (frame.isValue()) {
                enqueueCommand(frame.value());
            } else if (frame.isFault()) {
                handleSessionLost(observedSessionId);
            }
        },
        [this, observedSessionId] { handleSessionLost(observedSessionId); });

    if (lease.heartbeatInterval > std::chrono::nanoseconds::zero()) {
        {
            std::lock_guard<std::mutex> lock(heartbeatMutex_);
            heartbeatStop_ = false;
        }
        const auto interval = lease.heartbeatInterval;
        heartbeatThread_ = std::thread([this, interval, observedSessionId] {
            std::unique_lock<std::mutex> lock(heartbeatMutex_);
            while (!heartbeatStop_) {
                if (heartbeatCv_.wait_for(lock, interval, [this] { return heartbeatStop_; }))
                    break;
                lock.unlock();
                bool lostSession = false;
                try {
                    const auto result = session_.keepAlive().get();
                    if (!result && !session_.opened())
                        lostSession = true;
                } catch (...) {
                }
                if (lostSession) {
                    handleSessionLost(observedSessionId);
                    break;
                }
                lock.lock();
            }
        });
    }
}

void SkillHostRuntime::stopBackgroundLoops() noexcept {
    std::lock_guard<std::mutex> loopsLock(loopsMutex_);
    try {
        commandSubscription_.unsubscribe();
    } catch (...) {
    }
    {
        std::lock_guard<std::mutex> lock(heartbeatMutex_);
        heartbeatStop_ = true;
    }
    heartbeatCv_.notify_all();
    if (heartbeatThread_.joinable())
        heartbeatThread_.join();

    std::vector<std::thread> workers;
    {
        std::lock_guard<std::mutex> lock(commandMutex_);
        commandStop_ = true;
        readyExecutions_.clear();
        mailboxes_.clear();
        workers.swap(commandWorkers_);
    }
    commandCv_.notify_all();
    for (auto& worker : workers) {
        if (worker.joinable())
            worker.join();
    }
}

async::task<tl::expected<void, SkillHostRuntimeError>> SkillHostRuntime::start() {
    std::vector<SkillMetadata> metadata;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (state_ == State::kRunning || state_ == State::kStarting)
            return async::make_task(
                tl::expected<void, SkillHostRuntimeError>(tl::make_unexpected(SkillHostRuntimeError::kAlreadyRunning)));
        if (metadata_.empty() || !registrationClient_ || !reporter_ || !childClient_)
            return async::make_task(
                tl::expected<void, SkillHostRuntimeError>(tl::make_unexpected(SkillHostRuntimeError::kNotConfigured)));
        state_ = State::kStarting;
        activeSessionId_.clear();
        streamFailed_ = false;
        metadata = metadata_;
    }

    // Ensure any previous faulted session's background loops are cleanly joined.
    stopBackgroundLoops();

    try {
        const auto lease = session_.openSession(hostId_, staleTimeout_).get();
        if (!lease) {
            std::lock_guard<std::mutex> lock(mutex_);
            state_ = State::kStopped;
            return async::make_task(tl::expected<void, SkillHostRuntimeError>(
                tl::make_unexpected(SkillHostRuntimeError::kRegistrationFailed)));
        }
        {
            std::lock_guard<std::mutex> lock(mutex_);
            activeSessionId_ = lease.value().sessionId;
        }

        startBackgroundLoops(lease.value());

        const auto registered = session_.registerSkills(std::move(metadata)).get();
        bool failedDuringStart = !registered;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            if (streamFailed_ || !session_.active())
                failedDuringStart = true;
        }
        if (failedDuringStart) {
            {
                std::lock_guard<std::mutex> lock(mutex_);
                activeSessionId_.clear();
            }
            stopBackgroundLoops();
            try {
                static_cast<void>(session_.closeSession().get());
            } catch (...) {
                session_.invalidate();
            }
            std::lock_guard<std::mutex> lock(mutex_);
            state_ = State::kStopped;
            return async::make_task(tl::expected<void, SkillHostRuntimeError>(
                tl::make_unexpected(SkillHostRuntimeError::kRegistrationFailed)));
        }

        std::lock_guard<std::mutex> lock(mutex_);
        state_ = State::kRunning;
        return async::make_task(tl::expected<void, SkillHostRuntimeError>{});
    } catch (...) {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            activeSessionId_.clear();
        }
        stopBackgroundLoops();
        try {
            static_cast<void>(session_.closeSession().get());
        } catch (...) {
            session_.invalidate();
        }
        std::lock_guard<std::mutex> lock(mutex_);
        state_ = State::kStopped;
        return async::make_task(
            tl::expected<void, SkillHostRuntimeError>(tl::make_unexpected(SkillHostRuntimeError::kRegistrationFailed)));
    }
}

async::task<tl::expected<void, SkillHostRuntimeError>> SkillHostRuntime::stop() {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (state_ == State::kStopped)
            return async::make_task(tl::expected<void, SkillHostRuntimeError>{});
        if (state_ == State::kStopping)
            return async::make_task(
                tl::expected<void, SkillHostRuntimeError>(tl::make_unexpected(SkillHostRuntimeError::kStopping)));
        state_ = State::kStopping;
        activeSessionId_.clear();
    }

    stopBackgroundLoops();

    try {
        const auto closed = session_.closeSession().get();
        std::lock_guard<std::mutex> lock(mutex_);
        state_ = State::kStopped;
        store_.clear();
        return async::make_task(closed ? tl::expected<void, SkillHostRuntimeError>{}
                                       : tl::expected<void, SkillHostRuntimeError>(
                                             tl::make_unexpected(SkillHostRuntimeError::kRegistrationFailed)));
    } catch (...) {
        session_.invalidate();
        std::lock_guard<std::mutex> lock(mutex_);
        state_ = State::kStopped;
        store_.clear();
        return async::make_task(
            tl::expected<void, SkillHostRuntimeError>(tl::make_unexpected(SkillHostRuntimeError::kRegistrationFailed)));
    }
}

void SkillHostRuntime::eStop(SkillEStopOutcome outcome) noexcept {
    std::lock_guard<std::mutex> lock(mutex_);
    if (state_ == State::kStopped || !host_)
        return;
    host_->eStop(outcome);
}

tl::expected<tl::optional<SkillResumeReadiness>, detail::LocalSkillHostFailure> SkillHostRuntime::eStopExecution(
    const std::string& executionId, SkillEStopOutcome outcome) noexcept {
    std::lock_guard<std::mutex> lock(mutex_);
    if (state_ == State::kStopped || !host_)
        return tl::make_unexpected(
            detail::LocalSkillHostFailure{detail::LocalSkillHostError::kInvalidState, "host runtime is stopped"});
    return host_->eStopExecution(executionId, outcome);
}

bool SkillHostRuntime::setEStopState(const std::string& executionId, SkillExecutionState state) noexcept {
    std::lock_guard<std::mutex> lock(mutex_);
    if (state_ == State::kStopped || !host_)
        return false;
    return host_->setEStopState(executionId, state);
}

bool SkillHostRuntime::running() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return state_ == State::kRunning;
}

detail::SkillHostImpl* SkillHostRuntime::host() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return state_ == State::kRunning && host_ ? std::addressof(*host_) : nullptr;
}

std::string SkillHostRuntime::sessionId() const {
    return session_.token();
}

} // namespace rosa::behavior
