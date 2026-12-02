#include "rosa/behavior/detail/SkillHostRuntime.h"

#include <algorithm>
#include <utility>

namespace rosa::behavior {

SkillHostRuntime::SkillHostRuntime(std::string packageId,
                                   std::shared_ptr<detail::SkillRegistrationClient> registrationClient,
                                   std::shared_ptr<detail::SkillExecutionReporter> reporter,
                                   std::shared_ptr<detail::ChildSkillClient> childClient,
                                   ContextDecorator contextDecorator, TerminalReleaseCallback terminalReleaseCallback)
    : packageId_(std::move(packageId)),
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
            const auto keyVersion = registration.key.version.value_or(1);
            const auto metadataVersion = registration.metadata.version.value_or(1);
            if (keyVersion == 0 || metadataVersion == 0 || keyVersion != metadataVersion)
                return tl::make_unexpected(detail::SkillFactoryRegistrationError::kMetadataMismatch);
            registration.key.version = keyVersion;
            registration.metadata.version = metadataVersion;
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
    metadata_.erase(std::remove_if(metadata_.begin(), metadata_.end(),
                                   [&keys, this](const SkillMetadata& metadata) {
                                       return std::any_of(
                                           keys.begin(), keys.end(), [this, &metadata](const SkillRef& key) {
                                               return key.packageId == packageId_ && key.skillId == metadata.skillId;
                                           });
                                   }),
                    metadata_.end());
    return {};
}

bool SkillHostRuntime::hasFactory(const SkillRef& key) const {
    std::lock_guard<std::mutex> lock(mutex_);
    return factories_.contains(key);
}

async::task<tl::expected<void, SkillHostRuntimeError>> SkillHostRuntime::start() {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (state_ == State::kRunning || state_ == State::kStarting)
            return async::make_task(
                tl::expected<void, SkillHostRuntimeError>(tl::make_unexpected(SkillHostRuntimeError::kAlreadyRunning)));
        if (metadata_.empty() || !registrationClient_ || !reporter_ || !childClient_)
            return async::make_task(
                tl::expected<void, SkillHostRuntimeError>(tl::make_unexpected(SkillHostRuntimeError::kNotConfigured)));
        state_ = State::kStarting;
    }
    try {
        return session_.registerSession(packageId_, metadata_)
            .then([this](async::task<tl::expected<void, detail::SkillRegistrationSessionError>> completed)
                      -> async::task<tl::expected<void, SkillHostRuntimeError>> {
                if (completed.canceled()) {
                    std::lock_guard<std::mutex> lock(mutex_);
                    state_ = State::kStopped;
                    return async::make_task(tl::expected<void, SkillHostRuntimeError>(
                        tl::make_unexpected(SkillHostRuntimeError::kRegistrationFailed)));
                }
                return completed.then([this](tl::expected<void, detail::SkillRegistrationSessionError> result) {
                    std::lock_guard<std::mutex> lock(mutex_);
                    if (!result) {
                        state_ = State::kStopped;
                        return tl::expected<void, SkillHostRuntimeError>(
                            tl::make_unexpected(SkillHostRuntimeError::kRegistrationFailed));
                    }
                    state_ = State::kRunning;
                    return tl::expected<void, SkillHostRuntimeError>{};
                });
            });
    } catch (...) {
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
    }
    return session_.unregister().then(
        [this](async::task<tl::expected<void, detail::SkillRegistrationSessionError>> completed)
            -> async::task<tl::expected<void, SkillHostRuntimeError>> {
            if (completed.canceled()) {
                std::lock_guard<std::mutex> lock(mutex_);
                state_ = State::kRunning;
                return async::make_task(tl::expected<void, SkillHostRuntimeError>(
                    tl::make_unexpected(SkillHostRuntimeError::kRegistrationFailed)));
            }
            return completed.then([this](tl::expected<void, detail::SkillRegistrationSessionError> result) {
                std::lock_guard<std::mutex> lock(mutex_);
                state_ = result ? State::kStopped : State::kRunning;
                if (result)
                    store_.clear();
                return result ? tl::expected<void, SkillHostRuntimeError>{}
                              : tl::expected<void, SkillHostRuntimeError>(
                                    tl::make_unexpected(SkillHostRuntimeError::kRegistrationFailed));
            });
        });
}

void SkillHostRuntime::eStop(bool pausedOrStopped) noexcept {
    std::lock_guard<std::mutex> lock(mutex_);
    if (state_ == State::kStopped || !host_)
        return;
    host_->eStop(pausedOrStopped);
}

bool SkillHostRuntime::eStopExecution(const std::string& executionId, bool pausedOrStopped) noexcept {
    std::lock_guard<std::mutex> lock(mutex_);
    if (state_ == State::kStopped || !host_)
        return false;
    return host_->eStopExecution(executionId, pausedOrStopped);
}

bool SkillHostRuntime::setEStopState(const std::string& executionId, SkillState state) noexcept {
    std::lock_guard<std::mutex> lock(mutex_);
    if (state_ == State::kStopped || !host_)
        return false;
    return host_->setEStopState(executionId, state);
}

bool SkillHostRuntime::running() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return state_ == State::kRunning;
}

detail::SkillHost* SkillHostRuntime::host() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return state_ == State::kRunning && host_ ? std::addressof(*host_) : nullptr;
}

} // namespace rosa::behavior
