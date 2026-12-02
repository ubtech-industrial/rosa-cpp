// ts2x-generated: DO NOT EDIT.
#pragma once

#include <async++.h>
#include <rosa/ErrorHandling.h>

#include <string_view>
#include <tl/expected.hpp>
#include <vector>

#include "rosa/service/ServiceTypes.h"

namespace rosa::service {

enum class ResolveError;
class ServiceResolver {
   protected:
    ServiceResolver() = default;

   public:
    ServiceResolver(const ServiceResolver&) = delete;
    ServiceResolver& operator=(const ServiceResolver&) = delete;
    ServiceResolver(ServiceResolver&&) = delete;
    ServiceResolver& operator=(ServiceResolver&&) = delete;
    virtual ~ServiceResolver() = default;

    /**
     *
     * @par Remarks
     * Declared Result failures are returned as error values. Any @throws entries describe exceptions documented by the
     * Contract, separately from those returned errors.
     */
    virtual ::async::task<
        ::tl::expected<::std::vector<ServiceDescriptor>, ::rosa::Failure<ResolveError, ::rosa::TransportError>>>
    resolveServices(ServiceKey key) = 0;
};

enum class ResolveError {
    kInvalidRequest = 0,
    kUnavailable = 1,
};

inline constexpr ::std::string_view toString(ResolveError value) noexcept {
    switch (value) {
    case ResolveError::kInvalidRequest:
        return "InvalidRequest";
    case ResolveError::kUnavailable:
        return "Unavailable";
    }
    return {};
}

} // namespace rosa::service
