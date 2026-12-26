#pragma once

#include <memory>

#include "rosa/direct/Access.h"

namespace rosa::direct::spi {
class LeaseStorage {
   public:
    virtual ~LeaseStorage() = default;
    virtual SampleInfo info() const noexcept {
        return {};
    }
    virtual const void* headerPtr() const noexcept = 0;
    virtual const void* elementsPtr() const noexcept = 0;
    virtual size_t elementCount() const noexcept = 0;
};
using Sample = std::shared_ptr<LeaseStorage>;
class LoanStorage {
   public:
    virtual ~LoanStorage() = default;
    virtual void* headerPtr() noexcept = 0;
    virtual void* elementsPtr() noexcept = 0;
    virtual size_t elementCount() const noexcept = 0;
    virtual void discard() noexcept = 0;
};
class PublishLoanStorage : public LoanStorage {
   public:
    virtual tl::expected<void, Error> publish(const CredentialsProvider& credentials) noexcept = 0;
};
class PendingCallBackend;
class RequestLoanStorage : public LoanStorage {
   public:
    virtual tl::expected<std::shared_ptr<PendingCallBackend>, Error> send(
        Deadline deadline, const CredentialsProvider& credentials) noexcept = 0;
};
class ResponseLoanStorage : public LoanStorage {
   public:
    virtual tl::expected<void, Error> reply() noexcept = 0;
};
} // namespace rosa::direct::spi
