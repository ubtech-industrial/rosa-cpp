#pragma once

#include <rosa/context/Context.h>

#include <memory>

namespace rosa::context {

// The process-wide service Context. It adds no registration bookkeeping of its
// own: Context owns registrations, slots and cleanup, and this facade only
// exposes the one instance bound to the current Runtime.
class ServiceRuntimeContext final : public Context {
   public:
    static ::std::shared_ptr<ServiceRuntimeContext> getInstance();

   private:
    explicit ServiceRuntimeContext(::std::shared_ptr<detail::ContextRuntime> runtime);
};

} // namespace rosa::context
