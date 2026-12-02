#include "rosa/context/ServiceRuntimeContext.h"

#include <mutex>
#include <utility>

namespace rosa::context {
namespace {
::std::mutex& instanceMutex() {
    static ::std::mutex mutex;
    return mutex;
}

::std::weak_ptr<ServiceRuntimeContext>& instanceSlot() {
    static ::std::weak_ptr<ServiceRuntimeContext> slot;
    return slot;
}
} // namespace

::std::shared_ptr<ServiceRuntimeContext> ServiceRuntimeContext::getInstance() {
    auto runtime = detail::currentRuntime();
    ::std::lock_guard<::std::mutex> lock(instanceMutex());
    auto context = instanceSlot().lock();
    if (!context || detail::runtimeOf(context) != runtime) {
        context = ::std::shared_ptr<ServiceRuntimeContext>(new ServiceRuntimeContext(::std::move(runtime)));
        instanceSlot() = context;
    }
    return context;
}

ServiceRuntimeContext::ServiceRuntimeContext(::std::shared_ptr<detail::ContextRuntime> runtime)
    : Context(::std::move(runtime)) {
}

} // namespace rosa::context
