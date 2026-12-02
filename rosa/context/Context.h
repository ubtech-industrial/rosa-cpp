#pragma once

#include <rosa/context/ServiceSelector.h>
#include <rosa/context/ServiceTraits.h>
#include <rosa/context/detail/GatewayErrors.h>
#include <rosa/context/detail/ResolvedService.h>
#include <rosa/context/detail/SelectorMatcher.h>
#include <rosa/context/detail/ServiceHosting.h>

#include <cstdint>
#include <memory>
#include <mutex>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <tl/expected.hpp>
#include <type_traits>
#include <typeindex>
#include <utility>
#include <vector>

namespace rosa::context {

class Context;

namespace detail {

class ContextRuntime;
class ServiceHostingManager;

// FirstArgument<Args...>::type is void for an empty pack and the decayed first
// type otherwise. It lets the options-first registration overload be excluded
// from the fully-forwarding one.
template <typename... Args>
struct FirstArgument {
    using type = void;
};
template <typename First, typename... Rest>
struct FirstArgument<First, Rest...> {
    using type = ::std::decay_t<First>;
};

// Binds the process runtime rosa::init() registered.
::std::shared_ptr<ContextRuntime> currentRuntime();

// Constructs the process Context over a runtime the SDK bootstrap owns.
// Domain code never constructs Context itself.
::std::shared_ptr<Context> createContext(const ::std::shared_ptr<ContextRuntime>& runtime);

// Extracts the shared runtime behind a process Context, for SDK-internal
// hosts that derive their own contexts from it, such as the behavior Skill
// host building per-execution SkillContexts. Business code never needs it.
::std::shared_ptr<ContextRuntime> runtimeOf(const ::std::shared_ptr<Context>& context);

template <typename T>
struct GatewayProxyFactory;

template <typename T>
struct EntityFactory;

} // namespace detail

// The result of Context::registerService. Failures are values, never
// exceptions; RegisterFailure carries the stable reason. Acquisition only
// creates a local proxy and returns it directly.
template <typename T>
using RegistrationResult = ::tl::expected<::std::shared_ptr<T>, RegisterFailure>;

// The process's single ROSA entry point for registering a hosted service,
// discovering system services and resolving system entities.
//
// A system service is a logical manager. Its implementation may aggregate and route to
// several discovered instances. A system entity identifies one instance, such
// as one board, and yields the proxy selected for that instance.
class Context {
   public:
    Context(const Context&) = delete;
    Context& operator=(const Context&) = delete;
    Context(Context&&) = delete;
    Context& operator=(Context&&) = delete;
    virtual ~Context();

    // Key-less lookup: the binding's ServiceTraits supplies the Registry
    // namespace, service and channel contract, and the lookup resolves with an
    // empty instance, matching any provider of the default service. It
    // delegates to the selector overload so both share one creation path.
    template <typename T>
    ::std::shared_ptr<T> getSystemService() const {
        return getSystemService<T>(ServiceSelector{});
    }

    // Selects one or more instances of a logical system service using the
    // provider discovery records. Acquisition only creates a local proxy: it
    // does not discover, connect or choose a provider. Selector compatibility
    // is therefore checked by the gateway on the first business call, where it
    // is reported through the method's own Failure/Issue channel.
    template <typename T>
    ::std::shared_ptr<T> getSystemService(ServiceSelector selector) const {
        static_assert(!::std::is_void_v<T>, "a system service type cannot be void");
        const auto key = detail::serviceKey<T>(::std::string{});
        return detail::GatewayProxyFactory<T>::create(runtime_, key, std::move(selector));
    }

    // Registers the binding's implementation, constructed by the generated or
    // hand-written ServiceFactory<T>. Arguments are forwarded exactly once to
    // the implementation constructor; RegistrationOptions is a reserved first
    // argument and is never forwarded as a constructor argument.
    //
    // The complete key (binding namespace/service, channel contract and the
    // process package ID as the Registry instance) is validated before the
    // factory runs. A registration without a configured package ID fails
    // before constructing anything, reserving a slot or contacting the
    // Registry. Success returns the implementation; the Context owns the
    // registration until unregisterService<T>() or Context exit.
    template <typename T, typename... Args>
    RegistrationResult<T> registerService(const RegistrationOptions& options, Args&&... args) {
        static_assert(!::std::is_void_v<T>, "a service type cannot be void");
        if (!hasHosting()) {
            return ::tl::make_unexpected(
                RegisterFailure(RegisterError::kUnavailable, 0, "service hosting is not configured"));
        }
        const ::std::string packageId = runtimePackageId();
        if (packageId.empty()) {
            return ::tl::make_unexpected(
                RegisterFailure(RegisterError::kUnavailable, 0,
                                "registration requires a configured package id (rosa::InitOptions.packageId)"));
        }
        using Service = typename ::rosa::detail::RegistrationServiceType<T>::type;
        const auto key = detail::serviceKey<Service>(packageId);
        const ::std::string contractVersion(ServiceTraits<Service>::kContractVersion);
        if (contractVersion.empty()) {
            return ::tl::make_unexpected(
                RegisterFailure(RegisterError::kInvalidArgument, 0, "the binding declares no contract version"));
        }

        ::std::shared_ptr<T> typedInstance;
        // The manager invokes this callback within this call, after its
        // reservation. References never escape and arguments are consumed
        // once, including move-only constructor dependencies.
        auto reserved = registerConstructedService(
            key, options,
            [&](const ServiceConstructionContext& constructionContext)
                -> ::tl::expected<::rosa::detail::RegistrationResources, RegisterFailure> {
                auto created = ::rosa::detail::ServiceFactory<T>::create(constructionContext, options,
                                                                         ::std::forward<Args>(args)...);
                if (!created) {
                    return ::tl::make_unexpected(::std::move(created.error()));
                }
                if (!created->instance) {
                    return ::tl::make_unexpected(
                        RegisterFailure(RegisterError::kInternal, 0, "service factory returned an empty instance"));
                }
                if constexpr (::std::is_base_of_v<ServiceLifecycle, T>) {
                    auto implementation = created->instance;
                    created->resources.onActivate = [implementation](const ServiceActivationContext& context) {
                        implementation->onActivate(context);
                    };
                    created->resources.onDeactivate = [implementation]() noexcept { implementation->onDeactivate(); };
                }
                typedInstance = ::std::move(created->instance);
                return ::std::move(created->resources);
            },
            ServiceTraits<Service>::kChannel, contractVersion, ::std::type_index(typeid(T)));
        if (!reserved) {
            return ::tl::make_unexpected(::std::move(reserved.error()));
        }
        {
            ::std::lock_guard<::std::mutex> lock(registrationsMutex_);
            registrations_.push_back(OwnedRegistration{::std::type_index(typeid(T)), reserved->generation, key,
                                                       ::std::move(reserved->state)});
        }
        return typedInstance;
    }

    template <typename T, typename... Args,
              typename ::std::enable_if_t<
                  !::std::is_same_v<typename detail::FirstArgument<Args...>::type, RegistrationOptions>, int> = 0>
    RegistrationResult<T> registerService(Args&&... args) {
        return registerService<T>(RegistrationOptions{}, ::std::forward<Args>(args)...);
    }

    // Releases only the registration this Context created for T. Idempotent;
    // a type this Context did not register is a no-op. A still-registering
    // attempt is marked cancelled and later fails instead of committing.
    template <typename T>
    void unregisterService() noexcept {
        unregisterService(::std::type_index(typeid(T)));
    }

    // Releases every registration owned by this Context. Context exit calls
    // the same cleanup.
    void unregisterServices() noexcept;

    // Control-plane discovery for callers that do not know the interface type.
    // It returns descriptors with their complete identity and never invokes
    // business methods. The current Registry query needs one namespace and one
    // service name; other combinations report InvalidSelector.
    ::tl::expected<::std::vector<detail::ResolvedService>, ServiceGatewayFailure> discoverServices(
        const ServiceSelector& selector) const;

    // Entities are client-side compositions over registered services.
    // A type-specific EntityFactory supplies their construction; the entity
    // id is never implicitly treated as a service instance.
    template <typename T>
    ::std::shared_ptr<T> getSystemEntity(::std::string id, ServiceSelector selector = {}) const {
        static_assert(!::std::is_void_v<T>, "a system entity type cannot be void");
        if (id.empty()) {
            throw ::std::invalid_argument("a system entity id cannot be empty");
        }
        return detail::EntityFactory<T>::create(*this, ::std::move(id), ::std::move(selector));
    }

   protected:
    // Binds the process runtime rosa::init() registered; constructing before
    // init or after the SDK's release throws. SDK-internal bootstrap binds
    // explicitly instead.
    Context();

    explicit Context(::std::shared_ptr<detail::ContextRuntime> runtime);

    // createContext never needs friendship: it constructs through the
    // ApplicationContext derived inside rosa/context/Context.cc.
    friend ::std::shared_ptr<detail::ContextRuntime> detail::runtimeOf(const ::std::shared_ptr<Context>& context);
    template <typename T>
    friend struct detail::EntityFactory;

   private:
    struct OwnedRegistration final {
        ::std::type_index implementationType;
        ::std::uint64_t generation;
        ::rosa::service::ServiceKey key;
        ::std::shared_ptr<::rosa::detail::RegistrationState> state;
    };
    struct ReservedRegistration final {
        ::std::uint64_t generation;
        ::std::shared_ptr<::rosa::detail::RegistrationState> state;
    };

    ::tl::expected<ReservedRegistration, RegisterFailure> registerConstructedService(
        ::rosa::service::ServiceKey key, RegistrationOptions options,
        ::rosa::detail::RegistrationResourcesFactory createResources, ::rosa::service::EndpointKind channel,
        ::std::string contractVersion, ::std::type_index implementationType);
    void unregisterService(::std::type_index implementationType) noexcept;
    bool hasHosting() const noexcept;
    // The process package ID carried by the bound runtime, or empty when the
    // runtime has no explicit identity.
    ::std::string runtimePackageId() const;

    ::std::shared_ptr<detail::ContextRuntime> runtime_;
    ::std::uint64_t ownerContext_{};
    ::std::mutex registrationsMutex_;
    ::std::vector<OwnedRegistration> registrations_;
};

namespace detail {

// Product/user hook that assembles a business entity facade (for example a
// joint group) from registered services. The primary template is declared but
// not defined on purpose: a type used with getSystemEntity<T>() must have a
// product specialization, and the missing binding fails at compile time. It
// is removed deliberately: there is no default that treats the entity id as a
// Registry service instance.
template <typename T>
struct EntityFactory;

} // namespace detail

} // namespace rosa::context
