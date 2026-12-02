#include "rosa/Runtime.h"

#include <grpcpp/grpcpp.h>
#include <grpcpp/support/channel_arguments.h>
#include <unistd.h>

#include <atomic>
#include <chrono>
#include <csignal>
#include <functional>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "rosa/context/AppContext.h"
#include "rosa/context/ServiceRuntimeContext.h"
#include "rosa/context/detail/ContextRuntime.h"
#include "rosa/context/detail/EndpointRouting.h"
#include "rosa/context/detail/RegistrarAdapter.h"
#include "rosa/context/detail/RegistryConfig.h"
#include "rosa/context/detail/ServiceGateway.h"
#include "rosa/context/detail/ServiceHostingManager.h"
#include "rosa/detail/GrpcCallTrace.h"
#include "rosa/detail/GrpcClientTransport.h"
#include "rosa/service/detail/RegistrationServiceGrpcProxy.h"
#include "rosa/service/detail/ServiceRemoteRuntime.h"
#include "rosa/service/detail/ServiceResolverGrpcProxy.h"

namespace rosa {
namespace {

constexpr auto kRegistryServiceConfig =
    R"({"methodConfig":[{"name":[{"service":"rosa.service.grpc.RegistrationService"}],"timeout":"5s"}]})";

::std::shared_ptr<::grpc::Channel> createRegistryChannel(const ::std::string& address) {
    ::grpc::ChannelArguments arguments;
    arguments.SetServiceConfigJSON(kRegistryServiceConfig);
    return ::rosa::detail::createTracedGrpcChannel(address, ::grpc::InsecureChannelCredentials(), arguments);
}

// The process-local transport behind RuntimeOwner.
class Runtime final {
   public:
    explicit Runtime(::std::string registryAddress)
        : clientTransport_(::std::make_shared<::rosa::detail::GrpcClientTransport>()),
          registryChannel_(createRegistryChannel(registryAddress)),
          serviceRuntime_(clientTransport_->makeRuntime<::rosa::service::detail::RemoteRuntime>()),
          serviceResolver_(
              ::std::make_shared<::rosa::service::detail::ServiceResolverGrpcProxy>(registryChannel_, serviceRuntime_)),
          endpointRouter_(::std::make_shared<::rosa::context::PreferredEndpointRouter>(
              ::std::vector<::rosa::service::EndpointKind>{::rosa::service::EndpointKind::kIceoryx2,
                                                           ::rosa::service::EndpointKind::kGrpc},
              ::std::vector<::rosa::service::EndpointScope>{::rosa::service::EndpointScope::kIntraProcess,
                                                            ::rosa::service::EndpointScope::kIntraHost,
                                                            ::rosa::service::EndpointScope::kBaseSubnet})),
          serviceGateway_(::std::make_shared<::rosa::context::ServiceGateway>(serviceResolver_, endpointRouter_)) {
    }

    ~Runtime() noexcept {
        shutdown();
    }

    const ::std::shared_ptr<::grpc::Channel>& registryChannel() const noexcept {
        return registryChannel_;
    }

    const ::std::shared_ptr<::rosa::service::detail::RemoteRuntime>& registryRuntime() const noexcept {
        return serviceRuntime_;
    }

    const ::std::shared_ptr<::rosa::context::ServiceGateway>& gateway() const noexcept {
        return serviceGateway_;
    }

    void shutdown() noexcept {
        bool expected = true;
        if (!running_.compare_exchange_strong(expected, false, ::std::memory_order_acq_rel)) {
            return;
        }

        // Release users of the transport first. Their destructors cancel any
        // outstanding RPCs while the completion queue is still being driven.
        serviceGateway_.reset();
        endpointRouter_.reset();
        serviceResolver_.reset();

        clientTransport_.reset();
        registryChannel_.reset();
    }

    ::std::shared_ptr<::rosa::detail::GrpcClientTransport> clientTransport_;
    ::std::shared_ptr<::grpc::Channel> registryChannel_;
    ::std::shared_ptr<::rosa::service::detail::RemoteRuntime> serviceRuntime_;
    ::std::shared_ptr<::rosa::service::ServiceResolver> serviceResolver_;
    ::std::shared_ptr<::rosa::context::EndpointRouter> endpointRouter_;
    ::std::shared_ptr<::rosa::context::ServiceGateway> serviceGateway_;
    ::std::atomic<bool> running_{true};
};

} // namespace

class RuntimeOwner final {
   public:
    RuntimeOwner(::std::string registryAddress, ::std::string packageId, ::std::string advertiseIp = {})
        : packageId_(::std::move(packageId)),
          runtime_(::std::make_shared<Runtime>(registryAddress)),
          registrarAdapter_(::std::make_shared<::rosa::context::detail::RegistrarAdapter>(
              ::std::make_shared<::rosa::service::detail::RegistrationServiceGrpcProxy>(runtime_->registryChannel(),
                                                                                        runtime_->registryRuntime()))),
          serviceHostingManager_(::std::make_shared<::rosa::context::detail::ServiceHostingManager>(
              registrarAdapter_, ::std::move(registryAddress),
              ::rosa::context::detail::ServiceHostingManager::AddressResolver{}, ::std::move(advertiseIp))),
          contextRuntime_(::std::make_shared<::rosa::context::detail::ContextRuntime>(
              runtime_->gateway(), serviceHostingManager_, runtime_, packageId_)) {
        ::rosa::context::detail::setCurrentRuntime(contextRuntime_);
        appContext_ = ::rosa::context::AppContext::getInstance();
        serviceContext_ = ::rosa::context::ServiceRuntimeContext::getInstance();
    }

    const ::std::string& packageId() const noexcept {
        return packageId_;
    }

    ~RuntimeOwner() noexcept {
        // The ambient binding goes first: contexts constructed after this
        // report the missing initialization instead of racing the shutdown.
        ::rosa::context::detail::setCurrentRuntime({});
        serviceContext_->unregisterServices();
        serviceHostingManager_->shutdown();
        registrarAdapter_->stop();
        serviceHostingManager_.reset();
        registrarAdapter_.reset();
        runtime_.reset();
    }

   private:
    ::std::string packageId_;
    ::std::shared_ptr<Runtime> runtime_;
    ::std::shared_ptr<::rosa::context::detail::RegistrarAdapter> registrarAdapter_;
    ::std::shared_ptr<::rosa::context::detail::ServiceHostingManager> serviceHostingManager_;
    ::std::shared_ptr<::rosa::context::detail::ContextRuntime> contextRuntime_;
    ::std::shared_ptr<::rosa::context::AppContext> appContext_;
    ::std::shared_ptr<::rosa::context::ServiceRuntimeContext> serviceContext_;
};

namespace {
::std::mutex& ownerMutex() {
    static ::std::mutex mutex;
    return mutex;
}

::std::unique_ptr<RuntimeOwner>& ownerSlot() {
    static ::std::unique_ptr<RuntimeOwner> owner;
    return owner;
}

::std::atomic_bool& stopRequested() {
    static ::std::atomic_bool requested{false};
    return requested;
}

extern "C" void processSignalHandler(int) {
    stopRequested().store(true, ::std::memory_order_relaxed);
}
} // namespace

namespace {

bool validPackageId(const ::std::string& id) {
    if (id.empty()) {
        return false;
    }
    for (const char character : id) {
        const bool allowed = (character >= 'a' && character <= 'z') || (character >= 'A' && character <= 'Z') ||
                             (character >= '0' && character <= '9') || character == '.' || character == '_' ||
                             character == '-' || character == ':';
        if (!allowed) {
            return false;
        }
    }
    return true;
}

} // namespace

void init(const InitOptions& options) {
    if (!validPackageId(options.packageId)) {
        throw ::std::invalid_argument("ROSA init failed: packageId must be non-empty and contain only [A-Za-z0-9._:-]");
    }
    ::std::lock_guard<::std::mutex> lock(ownerMutex());
    if (ownerSlot()) {
        throw ::std::logic_error("ROSA runtime is already initialized");
    }
    auto fromFile = ::rosa::context::detail::readRegistryAddress();
    if (!fromFile) {
        throw ::std::runtime_error("ROSA init failed: " + fromFile.error().message());
    }
    ownerSlot() = ::std::make_unique<RuntimeOwner>(::std::move(*fromFile), options.packageId, options.advertiseIp);
    stopRequested().store(false, ::std::memory_order_relaxed);
}

std::string packageId() {
    ::std::lock_guard<::std::mutex> lock(ownerMutex());
    if (!ownerSlot()) {
        throw ::std::logic_error("ROSA runtime is not initialized");
    }
    return ownerSlot()->packageId();
}

void spin() {
    {
        ::std::lock_guard<::std::mutex> lock(ownerMutex());
        if (!ownerSlot()) {
            throw ::std::logic_error("ROSA runtime is not initialized");
        }
    }
    static const bool handlersInstalled = [] {
        struct sigaction action{};
        action.sa_handler = processSignalHandler;
        ::sigemptyset(&action.sa_mask);
        ::sigaction(SIGINT, &action, nullptr);
        ::sigaction(SIGTERM, &action, nullptr);
        return true;
    }();
    (void)handlersInstalled;
    while (!stopRequested().load(::std::memory_order_relaxed)) {
        ::std::this_thread::sleep_for(::std::chrono::milliseconds(100));
    }
}

void shutdown() noexcept {
    ::std::unique_ptr<RuntimeOwner> owner;
    {
        ::std::lock_guard<::std::mutex> lock(ownerMutex());
        owner = ::std::move(ownerSlot());
        stopRequested().store(true, ::std::memory_order_relaxed);
    }
}

} // namespace rosa
