#pragma once

#include <rosa/context/Context.h>

namespace rosa::context::detail {
// Framework-only access to RAII registration for runtime-owned
// implementations. Application providers pass explicit instances to
// ServiceRuntimeContext; both go through the same registerService entry.
class ServiceRegistrationContext final : public Context {
   public:
    explicit ServiceRegistrationContext(std::shared_ptr<ContextRuntime> runtime) : Context(std::move(runtime)) {
    }
};
} // namespace rosa::context::detail
