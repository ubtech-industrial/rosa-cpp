#include "rosa/behavior/detail/SkillRegistrationSession.h"

namespace rosa::behavior::detail {

async::task<tl::expected<void, SkillRegistrationSessionError>> SkillRegistrationSession::registerSession(
    std::string packageId, std::vector<SkillMetadata> metadata) {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (active_)
            return async::make_task(tl::expected<void, SkillRegistrationSessionError>(
                tl::make_unexpected(SkillRegistrationSessionError::kAlreadyActive)));
    }
    try {
        return client_.registerSkills(std::move(packageId), std::move(metadata))
            .then([this](
                      async::task<tl::expected<std::string, rosa::Failure<RegisterSkillsError, rosa::TransportError>>>
                          completed) -> async::task<tl::expected<void, SkillRegistrationSessionError>> {
                if (completed.canceled())
                    return async::make_task(tl::expected<void, SkillRegistrationSessionError>(
                        tl::make_unexpected(SkillRegistrationSessionError::kRegistrationRejected)));
                return completed.then(
                    [this](tl::expected<std::string, rosa::Failure<RegisterSkillsError, rosa::TransportError>> result) {
                        if (!result)
                            return tl::expected<void, SkillRegistrationSessionError>(
                                tl::make_unexpected(SkillRegistrationSessionError::kRegistrationRejected));
                        std::lock_guard<std::mutex> lock(mutex_);
                        token_ = std::move(result.value());
                        active_ = true;
                        return tl::expected<void, SkillRegistrationSessionError>{};
                    });
            });
    } catch (...) {
        return async::make_task(tl::expected<void, SkillRegistrationSessionError>(
            tl::make_unexpected(SkillRegistrationSessionError::kRegistrationRejected)));
    }
}

async::task<tl::expected<void, SkillRegistrationSessionError>> SkillRegistrationSession::resume() {
    std::string token;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (active_ || token_.empty())
            return async::make_task(tl::expected<void, SkillRegistrationSessionError>(tl::make_unexpected(
                active_ ? SkillRegistrationSessionError::kAlreadyActive : SkillRegistrationSessionError::kNotActive)));
        token = token_;
    }
    try {
        return client_.resumeSession(token).then(
            [this](
                async::task<tl::expected<std::string, rosa::Failure<ResumeSkillHostSessionError, rosa::TransportError>>>
                    completed) -> async::task<tl::expected<void, SkillRegistrationSessionError>> {
                if (completed.canceled()) {
                    invalidate();
                    return async::make_task(tl::expected<void, SkillRegistrationSessionError>(
                        tl::make_unexpected(SkillRegistrationSessionError::kResumeRejected)));
                }
                return completed.then(
                    [this](tl::expected<std::string, rosa::Failure<ResumeSkillHostSessionError, rosa::TransportError>>
                               result) {
                        if (!result) {
                            invalidate();
                            return tl::expected<void, SkillRegistrationSessionError>(
                                tl::make_unexpected(SkillRegistrationSessionError::kResumeRejected));
                        }
                        std::lock_guard<std::mutex> lock(mutex_);
                        token_ = std::move(result.value());
                        active_ = true;
                        return tl::expected<void, SkillRegistrationSessionError>{};
                    });
            });
    } catch (...) {
        invalidate();
        return async::make_task(tl::expected<void, SkillRegistrationSessionError>(
            tl::make_unexpected(SkillRegistrationSessionError::kResumeRejected)));
    }
}

async::task<tl::expected<void, SkillRegistrationSessionError>> SkillRegistrationSession::unregister() {
    std::string token;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (!active_)
            return async::make_task(tl::expected<void, SkillRegistrationSessionError>{});
        token = token_;
    }
    try {
        return client_.unregister(token).then(
            [this](
                async::task<tl::expected<void, rosa::Failure<UnregisterSkillsError, rosa::TransportError>>> completed)
                -> async::task<tl::expected<void, SkillRegistrationSessionError>> {
                if (completed.canceled())
                    return async::make_task(tl::expected<void, SkillRegistrationSessionError>(
                        tl::make_unexpected(SkillRegistrationSessionError::kRegistrationRejected)));
                return completed.then(
                    [this](tl::expected<void, rosa::Failure<UnregisterSkillsError, rosa::TransportError>> result) {
                        if (result) {
                            std::lock_guard<std::mutex> lock(mutex_);
                            active_ = false;
                        }
                        return result ? tl::expected<void, SkillRegistrationSessionError>{}
                                      : tl::expected<void, SkillRegistrationSessionError>(
                                            tl::make_unexpected(SkillRegistrationSessionError::kRegistrationRejected));
                    });
            });
    } catch (...) {
        return async::make_task(tl::expected<void, SkillRegistrationSessionError>(
            tl::make_unexpected(SkillRegistrationSessionError::kRegistrationRejected)));
    }
}

bool SkillRegistrationSession::active() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return active_;
}

bool SkillRegistrationSession::accepts(const std::string& token) const {
    std::lock_guard<std::mutex> lock(mutex_);
    return active_ && token == token_;
}

std::string SkillRegistrationSession::token() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return token_;
}

void SkillRegistrationSession::invalidate() noexcept {
    std::lock_guard<std::mutex> lock(mutex_);
    active_ = false;
    token_.clear();
}

} // namespace rosa::behavior::detail
