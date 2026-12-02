#include "rosa/context/Context.h"

#include <algorithm>
#include <atomic>
#include <stdexcept>
#include <utility>

#include "rosa/context/detail/ContextRuntime.h"
#include "rosa/context/detail/ServiceHostingManager.h"

namespace rosa::context {
namespace {

::std::atomic<::std::uint64_t>& nextOwnerToken() {
    static ::std::atomic<::std::uint64_t> next{1};
    return next;
}

// The concrete process Context the SDK bootstrap constructs, playing the
// role the framework Application plays on Android. Deriving, not befriending,
// keeps the Context constructor out of arbitrary callers.
class ApplicationContext final : public Context {
   public:
    explicit ApplicationContext(::std::shared_ptr<detail::ContextRuntime> runtime) : Context(::std::move(runtime)) {
    }
};

} // namespace

Context::Context() : runtime_(detail::currentRuntime()), ownerContext_(nextOwnerToken().fetch_add(1)) {
}

Context::Context(::std::shared_ptr<detail::ContextRuntime> runtime)
    : runtime_(::std::move(runtime)), ownerContext_(nextOwnerToken().fetch_add(1)) {
    if (!runtime_) {
        throw ::std::invalid_argument("Context needs ContextRuntime");
    }
}

Context::~Context() {
    unregisterServices();
}

bool Context::hasHosting() const noexcept {
    return runtime_ && static_cast<bool>(runtime_->hosting());
}

::std::string Context::runtimePackageId() const {
    return runtime_ ? runtime_->packageId() : ::std::string{};
}

::tl::expected<Context::ReservedRegistration, RegisterFailure> Context::registerConstructedService(
    ::rosa::service::ServiceKey key, RegistrationOptions options,
    ::rosa::detail::RegistrationResourcesFactory createResources, ::rosa::service::EndpointKind channel,
    ::std::string contractVersion, ::std::type_index implementationType) {
    if (!runtime_ || !runtime_->hosting()) {
        return ::tl::make_unexpected(
            RegisterFailure(RegisterError::kUnavailable, 0, "service hosting is not configured"));
    }
    auto registered = runtime_->hosting()->registerResources(
        ::std::move(key), ::std::move(options), ::std::move(createResources), channel, ::std::move(contractVersion),
        ownerContext_, implementationType);
    if (!registered) {
        return ::tl::make_unexpected(::std::move(registered.error()));
    }
    return ReservedRegistration{registered->generation, ::std::move(registered->state)};
}

void Context::unregisterService(::std::type_index implementationType) noexcept {
    OwnedRegistration owned{::std::type_index(typeid(void)), 0, {}, {}};
    bool found = false;
    {
        ::std::lock_guard<::std::mutex> lock(registrationsMutex_);
        const auto it = ::std::find_if(registrations_.begin(), registrations_.end(),
                                       [implementationType](const OwnedRegistration& registration) {
                                           return registration.implementationType == implementationType;
                                       });
        if (it != registrations_.end()) {
            owned = ::std::move(*it);
            registrations_.erase(it);
            found = true;
        }
    }
    if (found && runtime_ && runtime_->hosting()) {
        (void)runtime_->hosting()->unregisterService(owned.key, ownerContext_, implementationType);
    }
}

void Context::unregisterServices() noexcept {
    ::std::vector<OwnedRegistration> owned;
    {
        ::std::lock_guard<::std::mutex> lock(registrationsMutex_);
        owned.swap(registrations_);
    }
    for (const auto& registration : owned) {
        if (runtime_ && runtime_->hosting()) {
            (void)runtime_->hosting()->unregisterService(registration.key, ownerContext_,
                                                         registration.implementationType);
        }
    }
}

::tl::expected<::std::vector<detail::ResolvedService>, ServiceGatewayFailure> Context::discoverServices(
    const ServiceSelector& selector) const {
    if (!runtime_ || !runtime_->gateway()) {
        return ::tl::make_unexpected(
            ServiceGatewayFailure(ServiceGatewayError::kUnavailable, 0, "service discovery is not configured"));
    }
    return runtime_->gateway()->discover(selector);
}

namespace detail {

::std::shared_ptr<Context> createContext(const ::std::shared_ptr<ContextRuntime>& runtime) {
    return ::std::make_shared<ApplicationContext>(runtime);
}

::std::shared_ptr<ContextRuntime> runtimeOf(const ::std::shared_ptr<Context>& context) {
    if (!context) {
        return {};
    }
    return context->runtime_;
}

} // namespace detail

} // namespace rosa::context
