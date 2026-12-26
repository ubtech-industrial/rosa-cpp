#pragma once

#include <rosa/service/Registration.h>

#include <chrono>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <tl/expected.hpp>
#include <tl/optional.hpp>
#include <unordered_map>
#include <unordered_set>

#include "rosa/service/detail/RegistrationService.h"

namespace rosa::context::detail {

// Adapts the session-level RegistrationService domain to the public,
// sessionless ServiceRegistrar.
//
// It opens one Registry session lazily on the first call, hands the session
// id to every operation and closes it when the host stops the registrar.
//
// Liveness: the Registry holds a lease per session, so a registrar that only
// registers once would have its services reclaimed when the lease expires.
// The adapter therefore drives KeepAlive on a background thread, using the
// interval the Registry returned in SessionInfo. A transport failure does not
// establish session loss. Uncertain writes require a confirmed session close
// before a replacement session restores the remaining active registrations.
//
// The public signatures cannot express a transport failure (the per-method
// Failure packs carry only the domain reason, except unregisterService),
// so a transport failure is reported through the method's own error enum,
// with the transport code and message preserved.
//
// The adapter is a blocking facade: every call drives the underlying
// transport to completion before returning, so it must not be called from
// the thread that drives the transport's completion queue. It is guarded by
// one mutex, which serializes callers (and the heartbeat thread) as the
// blocking facade implies.
//
// The optional keep-alive holds the SDK runtime that owns the transport, so
// a registrar a host kept past its Context still has a driven queue; stop()
// must run while the transport is alive, because it joins the heartbeat
// thread and closes the Registry session over the same channel every other
// call uses.
class RegistrarAdapter final : public ::rosa::service::ServiceRegistrar {
   public:
    explicit RegistrarAdapter(::std::shared_ptr<::rosa::service::detail::RegistrationService> registrationService,
                              ::std::shared_ptr<void> runtimeKeepAlive = {});
    ~RegistrarAdapter() override;

    RegistrarAdapter(const RegistrarAdapter&) = delete;
    RegistrarAdapter& operator=(const RegistrarAdapter&) = delete;

    ::tl::expected<void, ::rosa::ErrorInfo<::rosa::service::RegisterServiceError>> registerService(
        ::rosa::service::ServiceKey key, ::rosa::service::ServiceDescriptor service) override;
    ::tl::expected<void, ::rosa::ErrorInfo<::rosa::service::ServiceStateReportingError>> reportServiceState(
        ::rosa::service::ServiceKey key, ::rosa::service::ServiceState state) override;
    ::tl::expected<void, ::rosa::ErrorInfo<::rosa::remote::TransportError>> unregisterService(
        ::rosa::service::ServiceKey key) override;

    // Closes the Registry session if one is open. Idempotent; after it
    // returns every operation reports the stopped failure until the adapter
    // is rebuilt. Stops the heartbeat thread first.
    void stop() noexcept;

   private:
    // One registered key: what to register again after a reconnect, and the
    // state it was last reported in.
    struct Registration {
        ::rosa::service::ServiceKey key;
        ::rosa::service::ServiceDescriptor service;
        ::rosa::service::ServiceState state{::rosa::service::ServiceState::kStarting};
    };

    ::tl::expected<::std::string, ::rosa::ErrorInfo<::rosa::remote::TransportError>> ensureSession();
    // Starts the heartbeat thread once, the first time a session is opened.
    void startHeartbeatLocked();
    // Drives KeepAlive and, after a lost session, re-opens and re-registers.
    void heartbeatLoop();
    bool reRegisterAllLocked();
    bool closeUncertainSessionLocked();
    static ::std::string keyString(const ::rosa::service::ServiceKey& key);

    ::std::shared_ptr<void> keepAlive_;
    ::std::shared_ptr<::rosa::service::detail::RegistrationService> registrationService_;
    ::std::mutex mutex_;
    ::std::condition_variable heartbeatWakeup_;
    ::tl::optional<::std::string> sessionId_;
    ::std::chrono::milliseconds heartbeatInterval_{2000};
    ::std::unordered_map<::std::string, Registration> registrations_;
    ::std::unordered_set<::std::string> pendingRemovals_;
    bool sessionClosing_ = false;
    ::std::thread heartbeatWorker_;
    bool workerStopping_ = false;
    bool stopped_ = false;
};

} // namespace rosa::context::detail
