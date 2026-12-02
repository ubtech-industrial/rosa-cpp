#include "rosa/context/detail/RegistrarAdapter.h"

#include <async++.h>
#include <rosa/ErrorHandling.h>
#include <rosa/service/RegistrationErrorCodes.h>

#include <stdexcept>
#include <utility>

namespace rosa::context::detail {

namespace {

constexpr auto kDefaultHeartbeatInterval = std::chrono::milliseconds(2000);

} // namespace

RegistrarAdapter::RegistrarAdapter(::std::shared_ptr<::rosa::service::detail::RegistrationService> registrationService,
                                   ::std::shared_ptr<void> runtimeKeepAlive)
    : keepAlive_(::std::move(runtimeKeepAlive)), registrationService_(::std::move(registrationService)) {
    if (!registrationService_) {
        throw ::std::invalid_argument("RegistrarAdapter needs a RegistrationService");
    }
}

RegistrarAdapter::~RegistrarAdapter() noexcept {
    stop();
}

::std::string RegistrarAdapter::keyString(const ::rosa::service::ServiceKey& key) {
    ::std::string out;
    out.reserve(key.ns.size() + key.name.size() + key.instance.size() + 2);
    out += key.ns;
    out += '\x1f';
    out += key.name;
    out += '\x1f';
    out += key.instance;
    return out;
}

::tl::expected<void, ::rosa::Failure<::rosa::service::RegisterServiceError>> RegistrarAdapter::registerService(
    ::rosa::service::ServiceKey key, ::rosa::service::ServiceDescriptor service) {
    ::std::lock_guard<::std::mutex> lock(mutex_);
    if (stopped_) {
        return ::tl::make_unexpected(::rosa::Failure<::rosa::service::RegisterServiceError>(
            ::rosa::service::RegisterServiceError::kInvalidServiceKey, 0, "the registrar is stopped"));
    }
    auto session = ensureSession();
    if (!session) {
        // The public signature cannot carry a transport failure; the
        // method's own enum reports it with the original code and message.
        return ::tl::make_unexpected(::rosa::Failure<::rosa::service::RegisterServiceError>(
            ::rosa::service::RegisterServiceError::kInvalidServiceKey, session.error().code(),
            session.error().message()));
    }
    // Remember what to register again after a reconnect (keep the state the
    // key was last reported in, kStarting for a fresh key).
    const auto keyStringValue = keyString(key);
    if (pendingRemovals_.count(keyStringValue)) {
        return ::tl::make_unexpected(::rosa::Failure<::rosa::service::RegisterServiceError>(
            ::rosa::service::RegisterServiceError::kInvalidServiceKey, 2001, "removal is not confirmed"));
    }
    auto state = ::rosa::service::ServiceState::kStarting;
    if (const auto existing = registrations_.find(keyStringValue); existing != registrations_.end()) {
        state = existing->second.state;
    }
    auto registered = registrationService_->registerService(*sessionId_, key, service).get();
    if (!registered) {
        if (const auto transport = registered.error().template getIf<::rosa::TransportError>()) {
            sessionClosing_ = true;
            (void)closeUncertainSessionLocked();
            return ::tl::make_unexpected(::rosa::Failure<::rosa::service::RegisterServiceError>(
                ::rosa::service::RegisterServiceError::kInvalidServiceKey, static_cast<int32_t>(transport->get()),
                registered.error().message()));
        }
        return ::tl::make_unexpected(::rosa::Failure<::rosa::service::RegisterServiceError>(
            registered.error().template getIf<::rosa::service::RegisterServiceError>()->get(),
            registered.error().code(), registered.error().message()));
    }
    registrations_[keyStringValue] = Registration{::std::move(key), ::std::move(service), state};
    return {};
}

::tl::expected<void, ::rosa::Failure<::rosa::service::ServiceStateReportingError>> RegistrarAdapter::reportServiceState(
    ::rosa::service::ServiceKey key, ::rosa::service::ServiceState state) {
    ::std::lock_guard<::std::mutex> lock(mutex_);
    if (stopped_) {
        return ::tl::make_unexpected(::rosa::Failure<::rosa::service::ServiceStateReportingError>(
            ::rosa::service::ServiceStateReportingError::kKServiceNotFound, 0, "the registrar is stopped"));
    }
    auto session = ensureSession();
    if (!session) {
        return ::tl::make_unexpected(::rosa::Failure<::rosa::service::ServiceStateReportingError>(
            ::rosa::service::ServiceStateReportingError::kKServiceNotFound, session.error().code(),
            session.error().message()));
    }
    const auto keyStringValue = keyString(key);
    // Report the desired state before sending it. A transport failure leaves
    // the write uncertain, so reconnect must restore both the registration and
    // the state the caller asked for.
    if (const auto existing = registrations_.find(keyStringValue); existing != registrations_.end()) {
        existing->second.state = state;
    }
    auto reported = registrationService_->reportServiceState(*sessionId_, key, state).get();
    if (!reported) {
        if (const auto transport = reported.error().template getIf<::rosa::TransportError>()) {
            sessionClosing_ = true;
            (void)closeUncertainSessionLocked();
            return ::tl::make_unexpected(::rosa::Failure<::rosa::service::ServiceStateReportingError>(
                ::rosa::service::ServiceStateReportingError::kKServiceNotFound, static_cast<int32_t>(transport->get()),
                reported.error().message()));
        }
        return ::tl::make_unexpected(::rosa::Failure<::rosa::service::ServiceStateReportingError>(
            reported.error().template getIf<::rosa::service::ServiceStateReportingError>()->get(),
            reported.error().code(), reported.error().message()));
    }
    return {};
}

::tl::expected<void, ::rosa::Failure<::rosa::TransportError>> RegistrarAdapter::unregisterService(
    ::rosa::service::ServiceKey key) {
    ::std::lock_guard<::std::mutex> lock(mutex_);
    if (stopped_) {
        return ::tl::make_unexpected(::rosa::Failure<::rosa::TransportError>(::rosa::TransportError::kUnavailable, 0,
                                                                             "the registrar is stopped"));
    }
    const auto keyStringValue = keyString(key);
    registrations_.erase(keyStringValue);
    pendingRemovals_.insert(keyStringValue);
    auto session = ensureSession();
    if (!session) {
        return ::tl::make_unexpected(::std::move(session).error());
    }
    auto unregistered = registrationService_->unregisterService(*sessionId_, key).get();
    if (unregistered) {
        pendingRemovals_.erase(keyStringValue);
    } else {
        // Closing the session also resolves any outstanding writes before a key can be reused.
        sessionClosing_ = true;
        (void)closeUncertainSessionLocked();
    }
    return unregistered;
}

void RegistrarAdapter::stop() noexcept {
    {
        ::std::lock_guard<::std::mutex> lock(mutex_);
        workerStopping_ = true;
    }
    // The heartbeat thread takes the same mutex, so it must be joined without
    // holding it.
    heartbeatWakeup_.notify_all();
    if (heartbeatWorker_.joinable()) {
        heartbeatWorker_.join();
    }

    ::std::lock_guard<::std::mutex> lock(mutex_);
    if (stopped_) {
        return;
    }
    if (sessionId_) {
        try {
            (void)registrationService_->closeSession(*sessionId_).get();
        } catch (...) {
            // The transport may already be gone; a dropped session is
            // reclaimed by the Registry either way.
        }
        sessionId_.reset();
    }
    stopped_ = true;
}

void RegistrarAdapter::startHeartbeatLocked() {
    if (heartbeatWorker_.joinable() || workerStopping_) {
        return;
    }
    heartbeatWorker_ = ::std::thread([this] { heartbeatLoop(); });
}

::tl::expected<::std::string, ::rosa::Failure<::rosa::TransportError>> RegistrarAdapter::ensureSession() {
    if (sessionClosing_ && !closeUncertainSessionLocked()) {
        return ::tl::make_unexpected(::rosa::Failure<::rosa::TransportError>(::rosa::TransportError::kUnavailable, 0,
                                                                             "session close is unconfirmed"));
    }
    if (sessionId_) {
        return *sessionId_;
    }
    auto opened = registrationService_->openSession().get();
    if (!opened) {
        return ::tl::make_unexpected(::std::move(opened).error());
    }
    sessionId_ = opened->sessionId;
    const auto interval = ::std::chrono::duration_cast<::std::chrono::milliseconds>(opened->heartbeatInterval);
    heartbeatInterval_ = interval > ::std::chrono::milliseconds::zero() ? interval : kDefaultHeartbeatInterval;
    startHeartbeatLocked();
    if (!registrations_.empty() && !reRegisterAllLocked()) {
        return ::tl::make_unexpected(::rosa::Failure<::rosa::TransportError>(::rosa::TransportError::kUnavailable, 0,
                                                                             "failed to restore registrations"));
    }
    return *sessionId_;
}

bool RegistrarAdapter::closeUncertainSessionLocked() {
    if (sessionId_) {
        try {
            const auto closed = registrationService_->closeSession(*sessionId_).get();
            if (!closed) {
                return false;
            }
        } catch (...) {
            return false;
        }
        sessionId_.reset();
    }
    sessionClosing_ = false;
    pendingRemovals_.clear();
    return true;
}

bool RegistrarAdapter::reRegisterAllLocked() {
    if (!sessionId_) {
        return false;
    }
    for (const auto& [keyStringValue, registration] : registrations_) {
        const auto registered =
            registrationService_->registerService(*sessionId_, registration.key, registration.service).get();
        if (!registered) {
            sessionClosing_ = true;
            (void)closeUncertainSessionLocked();
            return false;
        }
        const auto reported =
            registrationService_->reportServiceState(*sessionId_, registration.key, registration.state).get();
        if (!reported) {
            sessionClosing_ = true;
            (void)closeUncertainSessionLocked();
            return false;
        }
    }
    return true;
}

void RegistrarAdapter::heartbeatLoop() {
    ::std::unique_lock<::std::mutex> lock(mutex_);
    for (;;) {
        if (workerStopping_) {
            return;
        }
        heartbeatWakeup_.wait_for(lock, heartbeatInterval_, [this] { return workerStopping_; });
        if (workerStopping_) {
            return;
        }
        if (stopped_) {
            continue;
        }
        if (sessionClosing_) {
            if (!closeUncertainSessionLocked()) {
                continue;
            }
        }
        if (!sessionId_) {
            // The session is gone (lost, or never opened): re-open it and put
            // every key back, with the state it was last reported in.
            if (registrations_.empty()) {
                continue;
            }
            if (!ensureSession()) {
                continue; // Retry on the next tick.
            }
            continue;
        }
        const auto alive = registrationService_->keepAlive(*sessionId_).get();
        if (!alive) {
            // Transport failure alone does not prove that the lease was lost.
            if (alive.error().code() == static_cast<int32_t>(::rosa::service::RegistrationErrorCode::kUnknownSession)) {
                sessionId_.reset();
            }
        }
    }
}

} // namespace rosa::context::detail
