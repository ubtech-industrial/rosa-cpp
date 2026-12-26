#pragma once

#include <tl/optional.hpp>

#include "rosa/direct/Options.h"
#include "rosa/direct/spi/Storage.h"
#include "rosa/direct/spi/Waitable.h"

namespace rosa::direct::spi {
class PublisherBackend {
   public:
    virtual void revoke(Principal principal) noexcept = 0;
    virtual ~PublisherBackend() = default;
    virtual tl::expected<std::shared_ptr<PublishLoanStorage>, Error> loan(size_t elementCount) = 0;
    virtual void close() noexcept = 0;
};
class SubscriberBackend : public Waitable {
   public:
    virtual tl::expected<void, Error> renew(const CredentialsProvider&) = 0;
    virtual tl::expected<tl::optional<Sample>, Error> tryTake() = 0;
    virtual tl::expected<Sample, Error> take(Deadline deadline) = 0;
    virtual tl::expected<tl::optional<Sample>, Error> latestRetained() = 0;
    virtual tl::expected<tl::optional<Sample>, Error> tryTakeLatest() = 0;
    virtual tl::expected<Sample, Error> takeLatest(Deadline deadline) = 0;
    virtual tl::expected<SubscriberStats, Error> stats() = 0;
    virtual void close() noexcept = 0;
};
class PendingCallBackend : public Waitable {
   public:
    virtual Deadline deadline() const noexcept = 0;
    virtual tl::expected<tl::optional<Sample>, Error> tryTake() = 0;
    virtual tl::expected<Sample, Error> wait(Deadline deadline) = 0;
    virtual void cancel() noexcept = 0;
};
class IncomingCallBackend {
   public:
    virtual ~IncomingCallBackend() = default;
    virtual detail::Identity identityInfo() const noexcept = 0;
    virtual tl::optional<ErrorReason> cancellationReason() const noexcept = 0;
    virtual Association association() const = 0;
    virtual const LeaseStorage& requestStorage() const noexcept = 0;
    virtual Deadline deadline() const noexcept = 0;
    virtual tl::expected<std::shared_ptr<ResponseLoanStorage>, Error> loanResponse(size_t elementCount) = 0;
    virtual tl::expected<void, Error> reject(const Error& error) noexcept = 0;
    virtual void abandon() noexcept = 0;
};
class ClientBackend {
   public:
    virtual tl::expected<void, Error> renew(const CredentialsProvider&) = 0;
    virtual ~ClientBackend() = default;
    virtual tl::expected<std::shared_ptr<RequestLoanStorage>, Error> loanRequest(size_t elementCount) = 0;
    virtual void close() noexcept = 0;
};
class ServerBackend : public Waitable {
   public:
    virtual void revoke(Principal principal) noexcept = 0;
    virtual tl::expected<tl::optional<std::shared_ptr<IncomingCallBackend>>, Error> tryTake() = 0;
    virtual tl::expected<std::shared_ptr<IncomingCallBackend>, Error> take(Deadline deadline) = 0;
    virtual void close() noexcept = 0;
};
} // namespace rosa::direct::spi
