#pragma once

#include <rosa/context/detail/ServiceHosting.h>
#include <rosa/service/Registration.h>

#include <condition_variable>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <tl/expected.hpp>
#include <typeindex>
#include <vector>

namespace rosa::context::detail {

// The result of reserving and committing one registration slot.
struct RegistrationSlotHandle final {
    ::std::uint64_t generation{};
    ::std::shared_ptr<::rosa::detail::RegistrationState> state;

    // Closes this registration exactly once (idempotent). The owning Context
    // normally calls this through unregisterService<T>().
    void release() const noexcept;
};

class ServiceHostingManager final {
   public:
    using AddressResolver =
        ::std::function<::tl::expected<::std::string, ::rosa::RegisterFailure>(const ::std::string& registryAddress)>;

    ServiceHostingManager(::std::shared_ptr<::rosa::service::ServiceRegistrar> registrar, ::std::string registryAddress,
                          AddressResolver addressResolver = {}, ::std::string advertiseIp = {});
    ~ServiceHostingManager();

    ::tl::expected<RegistrationSlotHandle, ::rosa::RegisterFailure> registerResources(
        ::rosa::service::ServiceKey key, ::rosa::RegistrationOptions options,
        ::rosa::detail::RegistrationResourcesFactory createResources,
        ::tl::optional<::rosa::service::EndpointKind> channel = {}, ::std::string contractVersion = {},
        ::std::uint64_t ownerContext = 0, ::std::type_index implementationType = typeid(void));

    ::tl::expected<RegistrationSlotHandle, ::rosa::RegisterFailure> registerService(
        ::rosa::service::ServiceKey key, ::rosa::RegistrationOptions options,
        ::std::unique_ptr<::rosa::detail::HostedService> host, ::std::string contractVersion = {},
        ::std::uint64_t ownerContext = 0, ::std::type_index implementationType = typeid(void));
    ::tl::expected<RegistrationSlotHandle, ::rosa::RegisterFailure> registerService(
        ::rosa::service::ServiceKey key, ::rosa::RegistrationOptions options,
        ::rosa::detail::HostedServiceFactory createHost, ::std::string contractVersion = {},
        ::std::uint64_t ownerContext = 0, ::std::type_index implementationType = typeid(void));
    ::tl::expected<RegistrationSlotHandle, ::rosa::RegisterFailure> registerService(
        ::rosa::service::ServiceKey key, ::rosa::RegistrationOptions options, ::rosa::detail::HostedServices hosts,
        ::std::string contractVersion = {}, ::std::uint64_t ownerContext = 0,
        ::std::type_index implementationType = typeid(void));
    ::tl::expected<RegistrationSlotHandle, ::rosa::RegisterFailure> registerService(
        ::rosa::service::ServiceKey key, ::rosa::RegistrationOptions options,
        ::rosa::detail::HostedServicesFactory createHosts, ::std::string contractVersion = {},
        ::std::uint64_t ownerContext = 0, ::std::type_index implementationType = typeid(void));
    ::tl::expected<RegistrationSlotHandle, ::rosa::RegisterFailure> registerPublication(
        ::rosa::service::ServiceKey key, ::rosa::RegistrationOptions options,
        ::std::shared_ptr<::rosa::ServicePublication> publication, ::std::string contractVersion = {},
        ::std::uint64_t ownerContext = 0, ::std::type_index implementationType = typeid(void));

    // Releases the registration owned by (ownerContext, implementationType).
    // Returns true when this call owned and closed it. Never touches another
    // Context's registration and is idempotent. A still-registering attempt is
    // marked cancelled and later reports failure instead of committing.
    bool unregisterService(const ::rosa::service::ServiceKey& key, ::std::uint64_t ownerContext,
                           ::std::type_index implementationType) noexcept;

    void shutdown() noexcept;

   private:
    struct Slot final {
        enum class State {
            kRegistering,
            kActive,
            kIsolating
        };

        ::rosa::service::ServiceKey key;
        ::std::uint64_t ownerContext{};
        ::std::type_index implementationType{typeid(void)};
        ::std::uint64_t generation{};
        State state{State::kRegistering};
        bool cancelled{};
        ::std::weak_ptr<::rosa::detail::RegistrationState> registration;
    };

    static bool sameKey(const ::rosa::service::ServiceKey& left, const ::rosa::service::ServiceKey& right) noexcept;
    static bool ownedBy(const Slot& slot, const ::rosa::service::ServiceKey& key, ::std::uint64_t ownerContext,
                        ::std::type_index implementationType) noexcept;

    ::std::mutex mutex_;
    ::std::condition_variable pendingWakeup_;
    ::std::shared_ptr<::rosa::service::ServiceRegistrar> registrar_;
    ::std::string registryAddress_;
    ::std::string advertiseIp_;
    AddressResolver addressResolver_;
    ::std::vector<Slot> slots_;
    ::std::uint64_t nextGeneration_{};
    ::std::size_t registeringCount_{};
    bool stopped_ = false;
};

} // namespace rosa::context::detail
