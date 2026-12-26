#include "rosa/context/detail/ContextRuntime.h"

#include <rosa/context/detail/RemoteGateway.h>

#include <mutex>
#include <stdexcept>
#include <utility>

namespace rosa::context::detail {
namespace {

::std::mutex& defaultRuntimeMutex() {
    static ::std::mutex mutex;
    return mutex;
}

::std::weak_ptr<ContextRuntime>& defaultRuntimeSlot() {
    static ::std::weak_ptr<ContextRuntime> slot;
    return slot;
}

} // namespace

void setCurrentRuntime(const ::std::shared_ptr<ContextRuntime>& runtime) {
    ::std::lock_guard<::std::mutex> lock(defaultRuntimeMutex());
    defaultRuntimeSlot() = runtime;
}

::std::shared_ptr<ContextRuntime> currentRuntime() {
    ::std::lock_guard<::std::mutex> lock(defaultRuntimeMutex());
    auto runtime = defaultRuntimeSlot().lock();
    if (!runtime) {
        throw ::std::runtime_error("the ROSA runtime is not initialized; call rosa::init() first");
    }
    return runtime;
}

ContextRuntime::ContextRuntime(::std::shared_ptr<::rosa::context::ServiceGateway> gateway,
                               ::std::shared_ptr<ServiceHostingManager> hosting, ::std::shared_ptr<void> keepAlive,
                               ::std::string packageId)
    : keepAlive_(::std::move(keepAlive)),
      gateway_(::std::move(gateway)),
      hosting_(::std::move(hosting)),
      sessions_(::std::make_shared<SessionPool>()),
      packageId_(::std::move(packageId)) {
    if (!gateway_) {
        throw ::std::invalid_argument("ContextRuntime needs a ServiceGateway");
    }
}

const ::std::shared_ptr<::rosa::context::ServiceGateway>& ContextRuntime::gateway() const noexcept {
    return gateway_;
}

const ::std::shared_ptr<ServiceHostingManager>& ContextRuntime::hosting() const noexcept {
    return hosting_;
}

const ::std::shared_ptr<SessionPool>& ContextRuntime::sessions() const noexcept {
    return sessions_;
}

const ::std::string& ContextRuntime::packageId() const noexcept {
    return packageId_;
}

} // namespace rosa::context::detail
