#include "rosa/context/detail/ServiceHostingManager.h"

#include <algorithm>
#include <atomic>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <tl/optional.hpp>
#include <utility>

#include "rosa/context/detail/AdvertiseAddressResolver.h"

namespace rosa::detail {

class RegistrationState final {
   public:
    RegistrationState(::rosa::service::ServiceKey key, ::std::uint64_t generation, RegistrationResources resources,
                      ::std::shared_ptr<::rosa::service::ServiceRegistrar> registrar)
        : key_(::std::move(key)),
          generation_(generation),
          resources_(::std::move(resources)),
          registrar_(::std::move(registrar)) {
    }

    ~RegistrationState() {
        close();
    }

    ::tl::expected<::std::vector<::rosa::service::Endpoint>, RegisterFailure> activate(const ::std::string& ip) {
        if (resources_.publication) {
            if (!resources_.hosts.empty()) {
                return ::tl::make_unexpected(RegisterFailure(RegisterError::kInvalidArgument, 0,
                                                             "a binding must return one publication mechanism"));
            }
            auto endpoints = resources_.publication->activate(ip);
            if (!endpoints) {
                return ::tl::make_unexpected(::std::move(endpoints.error()));
            }
            if (!resources_.publication->ready()) {
                return ::tl::make_unexpected(
                    RegisterFailure(RegisterError::kUnavailable, 0, "the publication is not ready"));
            }
            return endpoints;
        }
        if (resources_.hosts.empty() ||
            ::std::any_of(resources_.hosts.begin(), resources_.hosts.end(), [](const auto& host) { return !host; })) {
            return ::tl::make_unexpected(
                RegisterFailure(RegisterError::kInvalidArgument, 0, "service binding returned invalid hosts"));
        }
        ::std::vector<::rosa::service::Endpoint> endpoints;
        for (const auto& host : resources_.hosts) {
            auto endpoint = host->start(ip);
            if (!endpoint) {
                return ::tl::make_unexpected(::std::move(endpoint.error()));
            }
            endpoints.push_back(::std::move(*endpoint));
        }
        return endpoints;
    }

    // Record uncertainty before the control-plane send, including an ACK loss.
    void beginRegistration() noexcept {
        registrationSent_ = true;
    }

    void markActivationSucceeded() noexcept {
        activationSucceeded_ = true;
    }

    // Runs the provider hook while endpoints are ready but business requests
    // are still closed. A throwing hook leaves activationSucceeded_ false so
    // cleanup does not pair an onDeactivate with a failed activation.
    void activateHook(const ServiceActivationContext& context) {
        if (resources_.onActivate) {
            resources_.onActivate(context);
        }
        activationSucceeded_ = true;
    }

    // Opens owned data-plane admission. Borrowed publications return success
    // and remain responsible for rejecting requests before this point.
    ::tl::expected<void, RegisterFailure> openBusinessAdmission() {
        if (resources_.publication) {
            return resources_.publication->openBusinessAdmission();
        }
        for (const auto& host : resources_.hosts) {
            auto opened = host->openBusinessAdmission();
            if (!opened) {
                return opened;
            }
        }
        return {};
    }

    // Idempotent cleanup. Returns true when no remote record can still exist
    // (nothing was sent, or the Registrar confirmed removal). False means the
    // caller must keep the slot isolated until Registrar confirms.
    bool close() noexcept {
        if (closed_.exchange(true)) {
            return unregisterConfirmed_;
        }
        if (registrationSent_) {
            try {
                unregisterConfirmed_ = static_cast<bool>(registrar_->unregisterService(key_));
            } catch (...) {
                // The registrar retains reconciliation intent on transport failure.
                unregisterConfirmed_ = false;
            }
        }
        for (auto it = resources_.hosts.rbegin(); it != resources_.hosts.rend(); ++it) {
            if (*it) {
                (*it)->stop();
            }
        }
        if (resources_.publication) {
            resources_.publication->deactivate();
        }
        if (activationSucceeded_ && resources_.onDeactivate) {
            try {
                resources_.onDeactivate();
            } catch (...) {
                // onDeactivate is required to be noexcept; never let a
                // provider exception escape the registration cleanup path.
            }
        }
        resources_.hosts.clear();
        resources_.publication.reset();
        resources_.onActivate = {};
        resources_.onDeactivate = {};
        resources_.implementation.reset();
        return unregisterConfirmed_;
    }

    const ::rosa::service::ServiceKey& key() const noexcept {
        return key_;
    }
    ::std::uint64_t generation() const noexcept {
        return generation_;
    }

   private:
    ::rosa::service::ServiceKey key_;
    ::std::uint64_t generation_{};
    RegistrationResources resources_;
    ::std::shared_ptr<::rosa::service::ServiceRegistrar> registrar_;
    ::std::atomic<bool> closed_{false};
    bool registrationSent_{false};
    bool activationSucceeded_{false};
    bool unregisterConfirmed_{true};
};

void releaseRegistration(const ::std::shared_ptr<RegistrationState>& state) noexcept {
    state->close();
}

} // namespace rosa::detail

namespace rosa::context::detail {

void RegistrationSlotHandle::release() const noexcept {
    if (state) {
        state->close();
    }
}

bool ServiceHostingManager::sameKey(const ::rosa::service::ServiceKey& left,
                                    const ::rosa::service::ServiceKey& right) noexcept {
    return left.ns == right.ns && left.name == right.name && left.instance == right.instance;
}

namespace {

bool validEndpoint(const ::rosa::service::Endpoint& endpoint, ::rosa::service::EndpointKind expected) {
    if (endpoint.id.empty() || endpoint.kind != expected)
        return false;
    if (expected == ::rosa::service::EndpointKind::kGrpc) {
        return endpoint.grpc && !endpoint.iceoryx2 && !endpoint.grpc->host.empty() && endpoint.grpc->port != 0 &&
               !endpoint.grpc->serviceFqn.empty();
    }
    if (expected == ::rosa::service::EndpointKind::kIceoryx2) {
        return endpoint.iceoryx2 && !endpoint.grpc && !endpoint.iceoryx2->domain.empty() &&
               !endpoint.iceoryx2->serviceName.empty();
    }
    return false;
}

// Attributes the runtime owns; a deployment configuration must not forge them.
bool reservedAttribute(const ::std::string& key) {
    return key == "pid" || key.rfind("rosa.", 0) == 0;
}

::rosa::RegisterFailure mapFailure(const ::rosa::RegisterFailure& failure) {
    return failure;
}

} // namespace

bool ServiceHostingManager::ownedBy(const Slot& slot, const ::rosa::service::ServiceKey& key,
                                    ::std::uint64_t ownerContext, ::std::type_index implementationType) noexcept {
    return sameKey(slot.key, key) && slot.ownerContext == ownerContext && slot.implementationType == implementationType;
}

ServiceHostingManager::ServiceHostingManager(::std::shared_ptr<::rosa::service::ServiceRegistrar> registrar,
                                             ::std::string registryAddress, AddressResolver addressResolver,
                                             ::std::string advertiseIp)
    : registrar_(::std::move(registrar)),
      registryAddress_(::std::move(registryAddress)),
      advertiseIp_(::std::move(advertiseIp)),
      addressResolver_(addressResolver ? ::std::move(addressResolver)
                                       : [ip = advertiseIp_](const ::std::string& address) {
                                             return AdvertiseAddressResolver{}.resolve(ip, address);
                                         }) {
    if (!registrar_) {
        throw ::std::invalid_argument("a service registration manager needs a registrar");
    }
}

ServiceHostingManager::~ServiceHostingManager() {
    shutdown();
}

::tl::expected<RegistrationSlotHandle, ::rosa::RegisterFailure> ServiceHostingManager::registerService(
    ::rosa::service::ServiceKey key, ::rosa::RegistrationOptions options,
    ::std::unique_ptr<::rosa::detail::HostedService> host, ::std::string contractVersion, ::std::uint64_t ownerContext,
    ::std::type_index implementationType) {
    if (!host) {
        return ::tl::make_unexpected(
            ::rosa::RegisterFailure(::rosa::RegisterError::kInvalidArgument, 0, "invalid registration"));
    }
    auto holder = ::std::make_shared<::std::unique_ptr<::rosa::detail::HostedService>>(::std::move(host));
    return registerService(
        ::std::move(key), ::std::move(options),
        [holder](const ::rosa::ServiceConstructionContext&)
            -> ::tl::expected<::std::unique_ptr<::rosa::detail::HostedService>, ::rosa::RegisterFailure> {
            if (!*holder) {
                return ::tl::make_unexpected(
                    ::rosa::RegisterFailure(::rosa::RegisterError::kInternal, 0, "service host was already consumed"));
            }
            return ::std::move(*holder);
        },
        ::std::move(contractVersion), ownerContext, implementationType);
}

::tl::expected<RegistrationSlotHandle, ::rosa::RegisterFailure> ServiceHostingManager::registerService(
    ::rosa::service::ServiceKey key, ::rosa::RegistrationOptions options,
    ::rosa::detail::HostedServiceFactory createHost, ::std::string contractVersion, ::std::uint64_t ownerContext,
    ::std::type_index implementationType) {
    return registerService(
        ::std::move(key), ::std::move(options),
        [createHost = ::std::move(createHost)](const ::rosa::ServiceConstructionContext& context)
            -> ::tl::expected<::rosa::detail::HostedServices, ::rosa::RegisterFailure> {
            auto created = createHost(context);
            if (!created)
                return ::tl::make_unexpected(::std::move(created.error()));
            ::rosa::detail::HostedServices hosts;
            hosts.push_back(::std::move(*created));
            return hosts;
        },
        ::std::move(contractVersion), ownerContext, implementationType);
}

::tl::expected<RegistrationSlotHandle, ::rosa::RegisterFailure> ServiceHostingManager::registerService(
    ::rosa::service::ServiceKey key, ::rosa::RegistrationOptions options, ::rosa::detail::HostedServices hosts,
    ::std::string contractVersion, ::std::uint64_t ownerContext, ::std::type_index implementationType) {
    auto holder = ::std::make_shared<::rosa::detail::HostedServices>(::std::move(hosts));
    return registerService(
        ::std::move(key), ::std::move(options),
        [holder](const ::rosa::ServiceConstructionContext&)
            -> ::tl::expected<::rosa::detail::HostedServices, ::rosa::RegisterFailure> { return ::std::move(*holder); },
        ::std::move(contractVersion), ownerContext, implementationType);
}

::tl::expected<RegistrationSlotHandle, ::rosa::RegisterFailure> ServiceHostingManager::registerService(
    ::rosa::service::ServiceKey key, ::rosa::RegistrationOptions options,
    ::rosa::detail::HostedServicesFactory createHosts, ::std::string contractVersion, ::std::uint64_t ownerContext,
    ::std::type_index implementationType) {
    if (!createHosts) {
        return ::tl::make_unexpected(
            ::rosa::RegisterFailure(::rosa::RegisterError::kInvalidArgument, 0, "invalid registration"));
    }
    return registerResources(
        ::std::move(key), ::std::move(options),
        [factory = ::std::move(createHosts)](const ::rosa::ServiceConstructionContext& context)
            -> ::tl::expected<::rosa::detail::RegistrationResources, ::rosa::RegisterFailure> {
            auto hosts = factory(context);
            if (!hosts) {
                return ::tl::make_unexpected(::std::move(hosts.error()));
            }
            return ::rosa::detail::RegistrationResources{{}, ::std::move(*hosts), {}};
        },
        {}, ::std::move(contractVersion), ownerContext, implementationType);
}

::tl::expected<RegistrationSlotHandle, ::rosa::RegisterFailure> ServiceHostingManager::registerPublication(
    ::rosa::service::ServiceKey key, ::rosa::RegistrationOptions options,
    ::std::shared_ptr<::rosa::ServicePublication> publication, ::std::string contractVersion,
    ::std::uint64_t ownerContext, ::std::type_index implementationType) {
    if (!publication) {
        return ::tl::make_unexpected(
            ::rosa::RegisterFailure(::rosa::RegisterError::kInvalidArgument, 0, "invalid registration"));
    }
    return registerResources(
        ::std::move(key), ::std::move(options),
        [publication = ::std::move(publication)](const ::rosa::ServiceConstructionContext&)
            -> ::tl::expected<::rosa::detail::RegistrationResources, ::rosa::RegisterFailure> {
            return ::rosa::detail::RegistrationResources{{}, {}, publication};
        },
        {}, ::std::move(contractVersion), ownerContext, implementationType);
}

::tl::expected<RegistrationSlotHandle, ::rosa::RegisterFailure> ServiceHostingManager::registerResources(
    ::rosa::service::ServiceKey key, ::rosa::RegistrationOptions options,
    ::rosa::detail::RegistrationResourcesFactory createResources, ::tl::optional<::rosa::service::EndpointKind> channel,
    ::std::string contractVersion, ::std::uint64_t ownerContext, ::std::type_index implementationType) {
    using Result = ::tl::expected<RegistrationSlotHandle, ::rosa::RegisterFailure>;
    if (!createResources || key.ns.empty() || key.name.empty() || key.instance.empty() ||
        ::std::any_of(options.attributes.begin(), options.attributes.end(),
                      [](const auto& attribute) { return reservedAttribute(attribute.first); })) {
        return ::tl::make_unexpected(
            ::rosa::RegisterFailure(::rosa::RegisterError::kInvalidArgument, 0, "invalid registration"));
    }

    ::std::uint64_t generation = 0;
    const ::rosa::service::ServiceKey slotKey = key;
    for (int attempt = 0; attempt < 2; ++attempt) {
        ::rosa::service::ServiceKey isolatedKey;
        bool retryIsolated = false;
        {
            ::std::lock_guard<::std::mutex> lock(mutex_);
            if (stopped_) {
                return ::tl::make_unexpected(
                    ::rosa::RegisterFailure(::rosa::RegisterError::kUnavailable, 0, "service registration is stopped"));
            }
            slots_.erase(::std::remove_if(slots_.begin(), slots_.end(),
                                          [](const Slot& slot) {
                                              return slot.state == Slot::State::kActive && slot.registration.expired();
                                          }),
                         slots_.end());
            const auto found = ::std::find_if(slots_.begin(), slots_.end(),
                                              [&key](const Slot& slot) { return sameKey(slot.key, key); });
            if (found != slots_.end()) {
                switch (found->state) {
                case Slot::State::kActive:
                    return ::tl::make_unexpected(
                        ::rosa::RegisterFailure(::rosa::RegisterError::kIdentityConflictActiveRegistration, 0,
                                                "service is already registered"));
                case Slot::State::kRegistering:
                    return ::tl::make_unexpected(
                        ::rosa::RegisterFailure(::rosa::RegisterError::kIdentityConflictRegistrationInProgress, 0,
                                                "service registration is in progress"));
                case Slot::State::kIsolating:
                    isolatedKey = found->key;
                    retryIsolated = true;
                    break;
                }
            }
            if (!retryIsolated) {
                generation = ++nextGeneration_;
                slots_.push_back(Slot{::std::move(key),
                                      ownerContext,
                                      implementationType,
                                      generation,
                                      Slot::State::kRegistering,
                                      false,
                                      {}});
                ++registeringCount_;
            }
        }
        if (!retryIsolated) {
            break;
        }
        // The previous remote cleanup may have completed since it was marked
        // isolated. Ask the Registrar again; only a confirmed removal clears
        // the slot and allows a new generation.
        auto confirmed = registrar_->unregisterService(isolatedKey);
        if (!confirmed) {
            return ::tl::make_unexpected(
                ::rosa::RegisterFailure(::rosa::RegisterError::kIdentityConflictPendingRemoteCleanup, 0,
                                        "previous remote cleanup is not confirmed"));
        }
        {
            ::std::lock_guard<::std::mutex> lock(mutex_);
            slots_.erase(::std::remove_if(slots_.begin(), slots_.end(),
                                          [&isolatedKey](const Slot& slot) {
                                              return slot.state == Slot::State::kIsolating &&
                                                     sameKey(slot.key, isolatedKey);
                                          }),
                         slots_.end());
            pendingWakeup_.notify_all();
        }
    }
    if (generation == 0) {
        return ::tl::make_unexpected(
            ::rosa::RegisterFailure(::rosa::RegisterError::kIdentityConflictPendingRemoteCleanup, 0,
                                    "previous remote cleanup is not confirmed"));
    }

    const auto finishFailure = [this, generation](::rosa::RegisterFailure error, bool remoteConfirmed) -> Result {
        {
            ::std::lock_guard<::std::mutex> lock(mutex_);
            const auto slot = ::std::find_if(slots_.begin(), slots_.end(), [generation](const Slot& candidate) {
                return candidate.generation == generation;
            });
            if (slot != slots_.end()) {
                if (remoteConfirmed) {
                    slots_.erase(slot);
                } else {
                    slot->state = Slot::State::kIsolating;
                    slot->registration.reset();
                }
            }
            if (generation != 0) {
                // The slot was registering until this path completed.
                if (registeringCount_ > 0) {
                    --registeringCount_;
                }
            }
            pendingWakeup_.notify_all();
        }
        return ::tl::make_unexpected(::std::move(error));
    };

    ::std::shared_ptr<::rosa::detail::RegistrationState> state;
    try {
        auto resources = createResources(::rosa::ServiceConstructionContext(slotKey));
        if (!resources) {
            return finishFailure(mapFailure(resources.error()), true);
        }
        state = ::std::make_shared<::rosa::detail::RegistrationState>(slotKey, generation, ::std::move(*resources),
                                                                      registrar_);
        ::std::string ip;
        // Pure SHM registration needs no enabled non-loopback IPv4 address.
        if (channel != ::rosa::service::EndpointKind::kIceoryx2) {
            auto address = addressResolver_(registryAddress_);
            if (!address) {
                const bool confirmed = state->close();
                return finishFailure(mapFailure(address.error()), confirmed);
            }
            ip = ::std::move(*address);
        }
        auto endpoints = state->activate(ip);
        if (!endpoints) {
            const bool confirmed = state->close();
            return finishFailure(mapFailure(endpoints.error()), confirmed);
        }
        const auto endpointKind =
            channel.value_or(endpoints->empty() ? ::rosa::service::EndpointKind::kGrpc : endpoints->front().kind);
        if (endpoints->empty() || ::std::any_of(endpoints->begin(), endpoints->end(), [&channel](const auto& endpoint) {
                const auto expected = channel.value_or(endpoint.kind);
                return !validEndpoint(endpoint, expected);
            })) {
            const bool confirmed = state->close();
            return finishFailure(::rosa::RegisterFailure(::rosa::RegisterError::kInvalidArgument, 0,
                                                         "publication does not match the binding channel"),
                                 confirmed);
        }

        // A close or same-key unregister may have won while the factory and
        // transport were starting. Observe it before running the hook or
        // publishing anything.
        bool cancelled = false;
        {
            ::std::lock_guard<::std::mutex> lock(mutex_);
            const auto slot = ::std::find_if(slots_.begin(), slots_.end(), [generation](const Slot& candidate) {
                return candidate.generation == generation;
            });
            cancelled = stopped_ || slot == slots_.end() || slot->cancelled;
        }
        if (cancelled) {
            const bool confirmed = state->close();
            return finishFailure(
                ::rosa::RegisterFailure(::rosa::RegisterError::kUnavailable, 0, "service registration was cancelled"),
                confirmed);
        }

        try {
            state->activateHook(ServiceActivationContext{slotKey, endpointKind, *endpoints});
        } catch (const ::std::exception& error) {
            const bool confirmed = state->close();
            return finishFailure(::rosa::RegisterFailure(::rosa::RegisterError::kInternal, 0, error.what()), confirmed);
        } catch (...) {
            const bool confirmed = state->close();
            return finishFailure(::rosa::RegisterFailure(::rosa::RegisterError::kInternal, 0, "onActivate failed"),
                                 confirmed);
        }

        if (auto opened = state->openBusinessAdmission(); !opened) {
            const bool confirmed = state->close();
            return finishFailure(mapFailure(opened.error()), confirmed);
        }

        ::rosa::service::ServiceDescriptor service;
        service.endpoints = *endpoints;
        service.attributes = ::std::move(options.attributes);
        service.attributes["rosa.instance"] = slotKey.instance;
        if (!contractVersion.empty()) {
            service.attributes["rosa.contract_version"] = contractVersion;
        }
        state->beginRegistration();
        auto registered = registrar_->registerService(slotKey, ::std::move(service));
        if (!registered) {
            const bool confirmed = state->close();
            return finishFailure(
                ::rosa::RegisterFailure(::rosa::RegisterError::kUnavailable, 0, registered.error().message()),
                confirmed);
        }
        auto ready = registrar_->reportServiceState(slotKey, ::rosa::service::ServiceState::kStarted);
        if (!ready) {
            const bool confirmed = state->close();
            return finishFailure(
                ::rosa::RegisterFailure(::rosa::RegisterError::kUnavailable, 0, ready.error().message()), confirmed);
        }

        bool committed = false;
        {
            ::std::lock_guard<::std::mutex> lock(mutex_);
            const auto slot = ::std::find_if(slots_.begin(), slots_.end(), [generation](const Slot& candidate) {
                return candidate.generation == generation;
            });
            if (!stopped_ && slot != slots_.end() && !slot->cancelled) {
                slot->state = Slot::State::kActive;
                slot->registration = state;
                if (registeringCount_ > 0) {
                    --registeringCount_;
                }
                pendingWakeup_.notify_all();
                committed = true;
            }
        }
        if (!committed) {
            const bool confirmed = state->close();
            return finishFailure(
                ::rosa::RegisterFailure(::rosa::RegisterError::kUnavailable, 0, "service registration was cancelled"),
                confirmed);
        }
        for (const auto& endpoint : *endpoints) {
            if (endpoint.grpc) {
                ::std::cout << "Service registered via registerService; service=" << slotKey.name
                            << " instance=" << slotKey.instance << " endpoint=" << endpoint.grpc->host << ':'
                            << endpoint.grpc->port << ::std::endl;
            }
        }
        return RegistrationSlotHandle{generation, ::std::move(state)};
    } catch (const ::std::exception& error) {
        const bool confirmed = state ? state->close() : true;
        return finishFailure(::rosa::RegisterFailure(::rosa::RegisterError::kInternal, 0, error.what()), confirmed);
    } catch (...) {
        const bool confirmed = state ? state->close() : true;
        return finishFailure(
            ::rosa::RegisterFailure(::rosa::RegisterError::kInternal, 0, "unknown registration failure"), confirmed);
    }
}

bool ServiceHostingManager::unregisterService(const ::rosa::service::ServiceKey& key, ::std::uint64_t ownerContext,
                                              ::std::type_index implementationType) noexcept {
    ::std::shared_ptr<::rosa::detail::RegistrationState> state;
    ::std::uint64_t generation = 0;
    {
        ::std::lock_guard<::std::mutex> lock(mutex_);
        const auto slot = ::std::find_if(slots_.begin(), slots_.end(), [&](const Slot& candidate) {
            return ownedBy(candidate, key, ownerContext, implementationType);
        });
        if (slot == slots_.end()) {
            return false;
        }
        if (slot->state == Slot::State::kRegistering) {
            slot->cancelled = true;
            return true;
        }
        if (slot->state == Slot::State::kIsolating) {
            return false;
        }
        generation = slot->generation;
        state = slot->registration.lock();
    }

    const bool confirmed = state ? state->close() : true;
    {
        ::std::lock_guard<::std::mutex> lock(mutex_);
        const auto slot = ::std::find_if(slots_.begin(), slots_.end(), [&](const Slot& candidate) {
            return candidate.generation == generation && sameKey(candidate.key, key);
        });
        if (slot != slots_.end()) {
            if (confirmed) {
                slots_.erase(slot);
            } else {
                slot->state = Slot::State::kIsolating;
                slot->registration.reset();
            }
        }
        pendingWakeup_.notify_all();
    }
    return true;
}

void ServiceHostingManager::shutdown() noexcept {
    ::std::vector<::std::shared_ptr<::rosa::detail::RegistrationState>> registrations;
    {
        ::std::unique_lock<::std::mutex> lock(mutex_);
        if (stopped_) {
            return;
        }
        stopped_ = true;
        pendingWakeup_.wait(lock, [this] { return registeringCount_ == 0; });
        for (const auto& slot : slots_) {
            if (auto state = slot.registration.lock()) {
                registrations.push_back(::std::move(state));
            }
        }
        slots_.clear();
    }
    for (auto& state : registrations) {
        state->close();
    }
}

} // namespace rosa::context::detail
