#include "rosa/behavior/detail/SkillRegistrationSession.h"

#include <utility>

namespace rosa::behavior::detail {

async::task<tl::expected<SkillHostSessionLease, SkillRegistrationSessionError>> SkillRegistrationSession::openSession(
    SkillHostId hostId, tl::optional<std::chrono::nanoseconds> staleTimeout) {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (opened_ || active_)
            return async::make_task(tl::expected<SkillHostSessionLease, SkillRegistrationSessionError>(
                tl::make_unexpected(SkillRegistrationSessionError::kAlreadyActive)));
    }
    try {
        using OpenResult = tl::expected<SkillHostSessionLease, SkillRegistrationClient::OpenSessionError>;
        return client_.openSession(std::move(hostId), staleTimeout)
            .then([this](async::task<OpenResult> completed)
                      -> async::task<tl::expected<SkillHostSessionLease, SkillRegistrationSessionError>> {
                if (completed.canceled())
                    return async::make_task(tl::expected<SkillHostSessionLease, SkillRegistrationSessionError>(
                        tl::make_unexpected(SkillRegistrationSessionError::kRegistrationRejected)));
                return completed.then([this](OpenResult result) {
                    if (!result)
                        return tl::expected<SkillHostSessionLease, SkillRegistrationSessionError>(
                            tl::make_unexpected(SkillRegistrationSessionError::kRegistrationRejected));
                    auto lease = std::move(result.value());
                    {
                        std::lock_guard<std::mutex> lock(mutex_);
                        token_ = lease.sessionId;
                        lease_ = lease;
                        opened_ = true;
                    }
                    return tl::expected<SkillHostSessionLease, SkillRegistrationSessionError>(std::move(lease));
                });
            });
    } catch (...) {
        return async::make_task(tl::expected<SkillHostSessionLease, SkillRegistrationSessionError>(
            tl::make_unexpected(SkillRegistrationSessionError::kRegistrationRejected)));
    }
}

async::task<tl::expected<void, SkillRegistrationSessionError>> SkillRegistrationSession::registerSkills(
    std::vector<SkillMetadata> metadata) {
    std::string token;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (!opened_ || token_.empty())
            return async::make_task(tl::expected<void, SkillRegistrationSessionError>(
                tl::make_unexpected(SkillRegistrationSessionError::kNotActive)));
        if (active_)
            return async::make_task(tl::expected<void, SkillRegistrationSessionError>(
                tl::make_unexpected(SkillRegistrationSessionError::kAlreadyActive)));
        token = token_;
    }
    try {
        using RegisterResult = tl::expected<void, SkillRegistrationClient::RegisterSkillsError>;
        return client_.registerSkills(std::move(token), std::move(metadata))
            .then([this](async::task<RegisterResult> completed)
                      -> async::task<tl::expected<void, SkillRegistrationSessionError>> {
                if (completed.canceled())
                    return async::make_task(tl::expected<void, SkillRegistrationSessionError>(
                        tl::make_unexpected(SkillRegistrationSessionError::kRegistrationRejected)));
                return completed.then([this](RegisterResult result) {
                    if (!result)
                        return tl::expected<void, SkillRegistrationSessionError>(
                            tl::make_unexpected(SkillRegistrationSessionError::kRegistrationRejected));
                    std::lock_guard<std::mutex> lock(mutex_);
                    active_ = true;
                    return tl::expected<void, SkillRegistrationSessionError>{};
                });
            });
    } catch (...) {
        return async::make_task(tl::expected<void, SkillRegistrationSessionError>(
            tl::make_unexpected(SkillRegistrationSessionError::kRegistrationRejected)));
    }
}

async::task<tl::expected<void, SkillRegistrationSessionError>> SkillRegistrationSession::keepAlive() {
    std::string token;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (!opened_ || token_.empty())
            return async::make_task(tl::expected<void, SkillRegistrationSessionError>(
                tl::make_unexpected(SkillRegistrationSessionError::kNotActive)));
        token = token_;
    }
    try {
        using KeepAliveResult = tl::expected<void, SkillRegistrationClient::KeepAliveError>;
        return client_.keepAlive(std::move(token))
            .then([this](async::task<KeepAliveResult> completed)
                      -> async::task<tl::expected<void, SkillRegistrationSessionError>> {
                if (completed.canceled())
                    return async::make_task(tl::expected<void, SkillRegistrationSessionError>(
                        tl::make_unexpected(SkillRegistrationSessionError::kResumeRejected)));
                return completed.then([this](KeepAliveResult result) {
                    if (!result) {
                        if (result.error().getIf<SkillHostSessionError>() == SkillHostSessionError::kSessionNotFound)
                            invalidate();
                        return tl::expected<void, SkillRegistrationSessionError>(
                            tl::make_unexpected(SkillRegistrationSessionError::kResumeRejected));
                    }
                    return tl::expected<void, SkillRegistrationSessionError>{};
                });
            });
    } catch (...) {
        return async::make_task(tl::expected<void, SkillRegistrationSessionError>(
            tl::make_unexpected(SkillRegistrationSessionError::kResumeRejected)));
    }
}

async::task<tl::expected<void, SkillRegistrationSessionError>> SkillRegistrationSession::closeSession() {
    std::string token;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (!opened_ && !active_)
            return async::make_task(tl::expected<void, SkillRegistrationSessionError>{});
        token = token_;
    }
    try {
        using CloseResult = tl::expected<void, SkillRegistrationClient::CloseSessionError>;
        return client_.closeSession(std::move(token))
            .then([this](async::task<CloseResult> completed)
                      -> async::task<tl::expected<void, SkillRegistrationSessionError>> {
                if (completed.canceled())
                    return async::make_task(tl::expected<void, SkillRegistrationSessionError>(
                        tl::make_unexpected(SkillRegistrationSessionError::kRegistrationRejected)));
                return completed.then([this](CloseResult result) {
                    invalidate();
                    return result ? tl::expected<void, SkillRegistrationSessionError>{}
                                  : tl::expected<void, SkillRegistrationSessionError>(
                                        tl::make_unexpected(SkillRegistrationSessionError::kRegistrationRejected));
                });
            });
    } catch (...) {
        invalidate();
        return async::make_task(tl::expected<void, SkillRegistrationSessionError>(
            tl::make_unexpected(SkillRegistrationSessionError::kRegistrationRejected)));
    }
}

bool SkillRegistrationSession::active() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return active_;
}

bool SkillRegistrationSession::opened() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return opened_;
}

bool SkillRegistrationSession::accepts(const std::string& token) const {
    std::lock_guard<std::mutex> lock(mutex_);
    return (opened_ || active_) && !token_.empty() && token == token_;
}

std::string SkillRegistrationSession::token() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return token_;
}

tl::optional<SkillHostSessionLease> SkillRegistrationSession::lease() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return lease_;
}

void SkillRegistrationSession::invalidate() noexcept {
    std::lock_guard<std::mutex> lock(mutex_);
    opened_ = false;
    active_ = false;
    token_.clear();
    lease_.reset();
}

} // namespace rosa::behavior::detail
