#include "rosa/context/AppContext.h"

#include <mutex>
#include <utility>

#include "rosa/behavior/SkillHosting.h"

namespace rosa::context {
namespace {
::std::mutex& instanceMutex() {
    static ::std::mutex mutex;
    return mutex;
}

::std::weak_ptr<AppContext>& instanceSlot() {
    static ::std::weak_ptr<AppContext> slot;
    return slot;
}
} // namespace

AppContext::AppContext(::std::shared_ptr<detail::ContextRuntime> runtime) : Context(::std::move(runtime)) {
}

void AppContext::registerSkills(::std::vector<::rosa::behavior::detail::SharedSkillFactoryRegistration> registrations) {
    ::rosa::behavior::SkillHosting::getInstance()->registerSkills(::std::move(registrations));
}

void AppContext::unregisterSkills(const ::std::vector<::rosa::behavior::SkillRef>& keys) {
    ::rosa::behavior::SkillHosting::getInstance()->unregisterSkills(keys);
}

::std::shared_ptr<AppContext> AppContext::getInstance() {
    auto runtime = detail::currentRuntime();
    ::std::lock_guard<::std::mutex> lock(instanceMutex());
    auto context = instanceSlot().lock();
    if (!context || detail::runtimeOf(context) != runtime) {
        context = ::std::shared_ptr<AppContext>(new AppContext(::std::move(runtime)));
        instanceSlot() = context;
    }
    return context;
}

} // namespace rosa::context
