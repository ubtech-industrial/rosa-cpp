// ts2x-generated: DO NOT EDIT.
#pragma once

#include <rosa/ErrorHandling.h>

#include <string_view>
#include <tl/expected.hpp>

#include "rosa/service/ServiceTypes.h"

namespace rosa::service {

enum class RegisterServiceError;
enum class ServiceStateReportingError;
class ServiceRegistrar {
   protected:
    ServiceRegistrar() = default;

   public:
    ServiceRegistrar(const ServiceRegistrar&) = delete;
    ServiceRegistrar& operator=(const ServiceRegistrar&) = delete;
    ServiceRegistrar(ServiceRegistrar&&) = delete;
    ServiceRegistrar& operator=(ServiceRegistrar&&) = delete;
    virtual ~ServiceRegistrar() = default;

    /**
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     */
    virtual ::tl::expected<void, ::rosa::Failure<RegisterServiceError>> registerService(
        ServiceKey key, ServiceDescriptor serviceDescriptor) = 0;
    /**
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     */
    virtual ::tl::expected<void, ::rosa::Failure<ServiceStateReportingError>> reportServiceState(
        ServiceKey key, ServiceState state) = 0;
    /**
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     */
    virtual ::tl::expected<void, ::rosa::Failure<::rosa::TransportError>> unregisterService(ServiceKey key) = 0;
};

enum class RegisterServiceError {
    kInvalidServiceKey = 0,
};

inline constexpr ::std::string_view toString(RegisterServiceError value) noexcept {
    switch (value) {
    case RegisterServiceError::kInvalidServiceKey:
        return "InvalidServiceKey";
    }
    return {};
}

enum class ServiceStateReportingError {
    kKServiceNotFound = 0,
};

inline constexpr ::std::string_view toString(ServiceStateReportingError value) noexcept {
    switch (value) {
    case ServiceStateReportingError::kKServiceNotFound:
        return "kServiceNotFound";
    }
    return {};
}

} // namespace rosa::service
