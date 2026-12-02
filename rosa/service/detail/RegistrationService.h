// ts2x-generated: DO NOT EDIT.
#pragma once

#include <async++.h>
#include <rosa/ErrorHandling.h>
#include <stdint.h>

#include <chrono>
#include <string>
#include <tl/expected.hpp>

#include "rosa/service/Registration.h"
#include "rosa/service/ServiceTypes.h"

namespace rosa::service::detail {

struct SessionInfo;
struct SessionInfo {
    ::std::string sessionId{};
    ::std::chrono::duration<int64_t, ::std::nano> heartbeatInterval{};
};

class RegistrationService {
   protected:
    RegistrationService() = default;

   public:
    RegistrationService(const RegistrationService&) = delete;
    RegistrationService& operator=(const RegistrationService&) = delete;
    RegistrationService(RegistrationService&&) = delete;
    RegistrationService& operator=(RegistrationService&&) = delete;
    virtual ~RegistrationService() = default;

    /**
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     */
    virtual ::async::task<::tl::expected<SessionInfo, ::rosa::Failure<::rosa::TransportError>>> openSession() = 0;
    /**
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     */
    virtual ::async::task<
        ::tl::expected<::std::string, ::rosa::Failure<::rosa::service::RegisterServiceError, ::rosa::TransportError>>>
    registerService(::std::string sessionId, ::rosa::service::ServiceKey key,
                    ::rosa::service::ServiceDescriptor serviceDescriptor) = 0;
    /**
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     */
    virtual ::async::task<
        ::tl::expected<void, ::rosa::Failure<::rosa::service::ServiceStateReportingError, ::rosa::TransportError>>>
    reportServiceState(::std::string sessionId, ::rosa::service::ServiceKey key,
                       ::rosa::service::ServiceState state) = 0;
    /**
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     */
    virtual ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>> unregisterService(
        ::std::string sessionId, ::rosa::service::ServiceKey key) = 0;
    /**
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     */
    virtual ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>> keepAlive(
        ::std::string sessionId) = 0;
    /**
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     */
    virtual ::async::task<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>> closeSession(
        ::std::string sessionId) = 0;
};

} // namespace rosa::service::detail
