#pragma once

#include <rosa/context/detail/ServiceGateway.h>

#include <memory>
#include <string>

namespace rosa::context {
namespace detail {
class ServiceHostingManager;
class SessionPool;
} // namespace detail
} // namespace rosa::context

namespace rosa::context::detail {

class ContextRuntime;

// The process-level binding between the SDK bootstrap and contexts
// constructed without an explicit runtime, in the way an Android component
// binds the framework's Application. rosa::init() registers the binding.
void setCurrentRuntime(const ::std::shared_ptr<ContextRuntime>& runtime);

// The registered binding; throws when rosa::init() has not run or its runtime
// is already gone.
::std::shared_ptr<ContextRuntime> currentRuntime();

// Shared environment created by the SDK bootstrap and inherited by every
// Context. New process-scoped facilities can be added here without changing
// the Context and derived-Context constructors.
class ContextRuntime final {
   public:
    // The keep-alive holds the SDK runtime that owns the transport, so the
    // Context keeps it alive for as long as any holder does. The bootstrap
    // may omit it in hosts without a Registry. The hosting manager serves
    // Context::registerService and is omitted in consumers that host
    // nothing; a runtime without one reports registration attempts as
    // kUnavailable instead of throwing. packageId is the explicit process
    // identity (InitOptions.packageId) used as the Registry instance; it is
    // empty for a client-only runtime that never registers.
    explicit ContextRuntime(::std::shared_ptr<::rosa::context::ServiceGateway> gateway,
                            ::std::shared_ptr<ServiceHostingManager> hosting = {},
                            ::std::shared_ptr<void> keepAlive = {}, ::std::string packageId = {});

    const ::std::shared_ptr<::rosa::context::ServiceGateway>& gateway() const noexcept;
    const ::std::shared_ptr<ServiceHostingManager>& hosting() const noexcept;
    const ::std::shared_ptr<SessionPool>& sessions() const noexcept;
    const ::std::string& packageId() const noexcept;

   private:
    // Declared first, so it is destroyed last: the gateway and pooled sessions
    // release their outstanding transport work while the runtime the keep-alive
    // points at still drives the queue.
    ::std::shared_ptr<void> keepAlive_;
    ::std::shared_ptr<::rosa::context::ServiceGateway> gateway_;
    ::std::shared_ptr<ServiceHostingManager> hosting_;
    ::std::shared_ptr<SessionPool> sessions_;
    ::std::string packageId_;
};

} // namespace rosa::context::detail
