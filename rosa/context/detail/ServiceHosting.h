#pragma once

#include <rosa/ErrorHandling.h>
#include <rosa/service/ServiceTypes.h>

#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <tl/expected.hpp>
#include <tuple>
#include <type_traits>
#include <unordered_map>
#include <utility>
#include <vector>

namespace rosa {

enum class RegisterError {
    // A complete ServiceKey is already owned, being registered, or waiting for
    // a confirmed remote cleanup. The three values are the stable conflict
    // reasons instead of a separate sub-reason enum.
    kIdentityConflictActiveRegistration,
    kIdentityConflictRegistrationInProgress,
    kIdentityConflictPendingRemoteCleanup,
    kInvalidArgument,
    kUnavailable,
    kInternal,
};

using RegisterFailure = ::rosa::ErrorInfo<RegisterError>;

inline constexpr bool isIdentityConflict(RegisterError error) noexcept {
    return error == RegisterError::kIdentityConflictActiveRegistration ||
           error == RegisterError::kIdentityConflictRegistrationInProgress ||
           error == RegisterError::kIdentityConflictPendingRemoteCleanup;
}

inline constexpr ::std::string_view toString(RegisterError value) noexcept {
    switch (value) {
    case RegisterError::kIdentityConflictActiveRegistration:
        return "active-registration";
    case RegisterError::kIdentityConflictRegistrationInProgress:
        return "registration-in-progress";
    case RegisterError::kIdentityConflictPendingRemoteCleanup:
        return "pending-remote-cleanup";
    case RegisterError::kInvalidArgument:
        return "invalid-argument";
    case RegisterError::kUnavailable:
        return "unavailable";
    case RegisterError::kInternal:
        return "internal";
    }
    return {};
}

// A publication the registration infrastructure can activate and withdraw.
// Implementations either own the default Host (deactivate stops it) or borrow
// an externally owned data plane (deactivate only withdraws the advertisement
// and releases the owner reference; it never stops the external Host).
class ServicePublication {
   public:
    virtual ~ServicePublication() = default;

    // Activates the publication and returns the endpoints it currently
    // exposes. A not-ready publication must fail instead of advertising a
    // locator that does not work. `advertiseIp` is the address a default gRPC
    // Host should bind and publish; borrowing publications ignore it when they
    // only bridge an existing data plane.
    virtual ::tl::expected<::std::vector<::rosa::service::Endpoint>, RegisterFailure> activate(
        const ::std::string& advertiseIp) = 0;

    // Opens this service to business requests. Called after the provider hook
    // succeeds and before the Registry publication. A borrowed publication
    // that cannot gate its external Host must already guarantee that no
    // request reaches this service while admission is closed.
    virtual ::tl::expected<void, RegisterFailure> openBusinessAdmission() {
        return {};
    }

    // Withdraws the publication. Must be safe to call after a failed
    // activate and must not stop an externally owned Host.
    virtual void deactivate() noexcept = 0;

    // Whether the publication is currently serving.
    virtual bool ready() const noexcept = 0;
};

struct RegistrationOptions final {
    // Product/deployment attributes published with the descriptor. Product
    // metadata uses explicit keys here; the runtime owns identity
    // (rosa.instance) and the platform diagnostics pid. A provider is selected
    // by its Registry instance (package ID); there is no separate board id.
    ::std::unordered_map<::std::string, ::std::string> attributes;
    // An already-existing publication (for example a device Host the product
    // owns). When set, registration activates this instead of creating hosts
    // through the binding, and deactivation never stops the external Host.
    ::std::shared_ptr<ServicePublication> publication;
};

class ServiceConstructionContext final {
   public:
    explicit ServiceConstructionContext(::rosa::service::ServiceKey key) : key_(::std::move(key)) {
    }

    const ::rosa::service::ServiceKey& key() const noexcept {
        return key_;
    }

   private:
    ::rosa::service::ServiceKey key_;
};

// Provider-private lifecycle notifications. The registration transaction calls
// onActivate once endpoints are ready but before this service may accept
// business requests, and onDeactivate after no request, callback or capability
// can still reach the implementation.
struct ServiceActivationContext final {
    ::rosa::service::ServiceKey key;
    ::rosa::service::EndpointKind channel{};
    ::std::vector<::rosa::service::Endpoint> endpoints;
};

class ServiceLifecycle {
   public:
    virtual ~ServiceLifecycle() = default;
    virtual void onActivate(const ServiceActivationContext&) {
    }
    virtual void onDeactivate() noexcept {
    }
};

namespace detail {

class HostedService {
   public:
    virtual ~HostedService() = default;
    virtual ::tl::expected<::rosa::service::Endpoint, RegisterFailure> start(const ::std::string& advertiseIp) = 0;
    // Opens this host to business requests. Default hosts that cannot gate
    // must report failure instead of pretending the window is closed.
    virtual ::tl::expected<void, RegisterFailure> openBusinessAdmission() {
        return {};
    }
    virtual void stop() noexcept = 0;
};

class RegistrationState;

template <typename T>
struct ServiceHostFactory;

using HostedServiceFactory = ::std::function<::tl::expected<::std::unique_ptr<HostedService>, RegisterFailure>(
    const ::rosa::ServiceConstructionContext&)>;

using HostedServices = ::std::vector<::std::unique_ptr<HostedService>>;
using HostedServicesFactory =
    ::std::function<::tl::expected<HostedServices, RegisterFailure>(const ::rosa::ServiceConstructionContext&)>;

// Resources produced by a generated/hand-written ServiceFactory. The factory
// constructs the business implementation and either the default publication
// hosts or an already-existing publication. Context owns the returned
// implementation for the registration's lifetime.
struct RegistrationResources {
    ::std::shared_ptr<void> implementation;
    HostedServices hosts;
    ::std::shared_ptr<ServicePublication> publication;
    // Optional provider lifecycle hooks, set by the binding when the
    // registered implementation inherits ServiceLifecycle.
    ::std::function<void(const ServiceActivationContext&)> onActivate;
    ::std::function<void()> onDeactivate;
};

// The typed implementation produced at the creation point together with the
// resources handed to the registration manager. `instance` is the same object
// as `resources.implementation` (same control block), up-cast implicitly from
// the concrete implementation; it is never reconstructed from `void*`.
template <typename T>
struct ServiceCreation final {
    ::std::shared_ptr<T> instance;
    RegistrationResources resources;
};

// Invoked synchronously, once, after the manager reserves the complete key.
using RegistrationResourcesFactory =
    ::std::function<::tl::expected<RegistrationResources, RegisterFailure>(const ::rosa::ServiceConstructionContext&)>;

// Per-type registration factory. The target design generates one
// specialization per service/channel binding; the generic definition below is
// the hand-written interim binding used until ts2x emits ROSA factories.
template <typename T>
struct ServiceFactory;

namespace factory_detail {

template <typename T>
struct IsSharedPtr : ::std::false_type {};
template <typename T>
struct IsSharedPtr<::std::shared_ptr<T>> : ::std::true_type {};

// True when First is a shared_ptr<U> that can bind to shared_ptr<T>. Such an
// argument is a runtime-owned service object (the Skill runtime, a device
// owner, an already-built adapter) and is published as-is. Any other
// argument, including a shared_ptr to a construction dependency that does not
// implement T, goes to the implementation constructor.
template <typename First, typename T>
struct IsServiceSharedPtr : ::std::false_type {};
template <typename U, typename T>
struct IsServiceSharedPtr<::std::shared_ptr<U>, T>
    : ::std::bool_constant<::std::is_convertible_v<::std::shared_ptr<U>, ::std::shared_ptr<T>>> {};

} // namespace factory_detail

// Per-type product implementation used by the internal ServiceFactory. A
// product/channel binding specializes this to the concrete class that
// implements T; the factory constructs it from the registration arguments.
// The primary template is intentionally undefined: a service without a
// provider implementation cannot be registered.
template <typename T>
struct ServiceImplementation;

// Provider implementations bind explicitly to the public service contract.
template <typename Implementation>
struct ServiceRegistrationTraits;

template <typename T, typename = void>
struct HasServiceRegistrationTraits : ::std::false_type {};
template <typename T>
struct HasServiceRegistrationTraits<T, ::std::void_t<typename ServiceRegistrationTraits<T>::Service>>
    : ::std::true_type {};

template <typename T, typename = void>
struct RegistrationServiceType {
    using type = T;
};
template <typename T>
struct RegistrationServiceType<T, ::std::void_t<typename ServiceRegistrationTraits<T>::Service>> {
    using type = typename ServiceRegistrationTraits<T>::Service;
};

template <typename T>
struct ServicePublicationFactory {
    using Implementation = T;

    // The binding owns channel selection. The generic gRPC binding exposes one
    // gRPC endpoint; channel-specific bindings overload this entry.
    static ::tl::expected<HostedServices, RegisterFailure> create(::std::shared_ptr<T> implementation,
                                                                  const ::rosa::ServiceConstructionContext&) {
        HostedServices hosts;
        hosts.push_back(ServiceHostFactory<T>::create(::std::move(implementation)));
        return hosts;
    }
};

// Publishes an internally-created implementation. `instance` is the same
// object as the implementation given to Host/publication and is guaranteed
// non-null because the factory constructed it. Publication assembly goes
// through the channel binding selected by ServicePublicationFactory<T>.
template <typename T, typename Implementation>
::tl::expected<ServiceCreation<T>, RegisterFailure> publishService(const ::rosa::ServiceConstructionContext& context,
                                                                   const RegistrationOptions& options,
                                                                   ::std::shared_ptr<Implementation> implementation) {
    static_assert(::std::is_base_of_v<T, Implementation> || ::std::is_same_v<T, Implementation>,
                  "ServiceImplementation<T> must implement T");
    if (!implementation) {
        return ::tl::make_unexpected(
            RegisterFailure(RegisterError::kInvalidArgument, 0, "a service implementation is required"));
    }
    ::std::shared_ptr<T> instance = implementation;
    if (options.publication) {
        return ServiceCreation<T>{instance, RegistrationResources{instance, {}, options.publication}};
    }
    // The concrete implementation is passed on purpose: the shared-memory
    // channel bindings need the servant type, not only the base interface.
    auto hosts = ServicePublicationFactory<T>::create(implementation, context);
    if (!hosts) {
        return ::tl::make_unexpected(::std::move(hosts.error()));
    }
    return ServiceCreation<T>{instance, RegistrationResources{implementation, ::std::move(*hosts), {}}};
}

// Hand-written interim ServiceFactory<T>. A runtime-owned object that is
// already a shared_ptr<T> (or a shared_ptr to an implementation of T) is
// published as-is; otherwise the factory constructs ServiceImplementation<T>
// from the registration arguments, which are forwarded exactly once.
template <typename T>
struct ServiceFactory {
    static ::tl::expected<ServiceCreation<T>, RegisterFailure> create(const ::rosa::ServiceConstructionContext& context,
                                                                      const RegistrationOptions& options) {
        using Implementation = typename ServiceImplementation<T>::type;
        return publishService<T>(context, options, ::std::make_shared<Implementation>());
    }

    template <typename First, typename... Rest,
              ::std::enable_if_t<!factory_detail::IsServiceSharedPtr<::std::decay_t<First>, T>::value, int> = 0>
    static ::tl::expected<ServiceCreation<T>, RegisterFailure> create(const ::rosa::ServiceConstructionContext& context,
                                                                      const RegistrationOptions& options, First&& first,
                                                                      Rest&&... rest) {
        using Implementation = typename ServiceImplementation<T>::type;
        return publishService<T>(
            context, options,
            ::std::make_shared<Implementation>(::std::forward<First>(first), ::std::forward<Rest>(rest)...));
    }

    template <
        typename Implementation,
        ::std::enable_if_t<::std::is_convertible_v<::std::shared_ptr<Implementation>, ::std::shared_ptr<T>>, int> = 0>
    static ::tl::expected<ServiceCreation<T>, RegisterFailure> create(
        const ::rosa::ServiceConstructionContext& context, const RegistrationOptions& options,
        ::std::shared_ptr<Implementation> implementation) {
        return publishService<T>(context, options, ::std::move(implementation));
    }
};

template <typename Implementation, typename Service>
struct ConcreteServiceFactory {
    template <typename... Args>
    static ::tl::expected<ServiceCreation<Implementation>, RegisterFailure> create(
        const ::rosa::ServiceConstructionContext& context, const RegistrationOptions& options, Args&&... args) {
        auto implementation = ::std::make_shared<Implementation>(::std::forward<Args>(args)...);
        auto created = publishService<Service>(context, options, implementation);
        if (!created) {
            return ::tl::make_unexpected(::std::move(created.error()));
        }
        return ServiceCreation<Implementation>{::std::move(implementation), ::std::move(created->resources)};
    }

    // A caller that already owns the concrete implementation (for example a
    // device adapter built by the product) registers that exact object; the
    // factory neither reconstructs it nor loses the shared control block.
    static ::tl::expected<ServiceCreation<Implementation>, RegisterFailure> create(
        const ::rosa::ServiceConstructionContext& context, const RegistrationOptions& options,
        ::std::shared_ptr<Implementation> implementation) {
        if (!implementation) {
            return ::tl::make_unexpected(
                RegisterFailure(RegisterError::kInvalidArgument, 0, "a service implementation is required"));
        }
        auto created = publishService<Service>(context, options, implementation);
        if (!created) {
            return ::tl::make_unexpected(::std::move(created.error()));
        }
        return ServiceCreation<Implementation>{::std::move(implementation), ::std::move(created->resources)};
    }
};

void releaseRegistration(const ::std::shared_ptr<RegistrationState>& state) noexcept;

} // namespace detail

} // namespace rosa
