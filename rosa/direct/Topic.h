#pragma once

#include "rosa/direct/Loan.h"
#include "rosa/direct/spi/ChannelBackend.h"

namespace rosa::direct {
class Domain;
class WaitSet;
class Dispatcher;

namespace detail {
template <class P>
auto leaseFrom(spi::Sample storage) {
    decltype(auto) view = PayloadTraits<P>::read(*storage);
    return LeaseFactory::make(std::move(storage), std::forward<decltype(view)>(view));
}
} // namespace detail

template <class P>
class Publisher {
   public:
    Publisher(Publisher&&) noexcept = default;
    Publisher& operator=(Publisher&& other) noexcept {
        if (this != &other) {
            close();
            backend_ = std::move(other.backend_);
            validator_ = std::move(other.validator_);
        }
        return *this;
    }
    ~Publisher() {
        close();
    }

    template <class Q = P, std::enable_if_t<!detail::PayloadTraits<Q>::dynamic && std::is_same_v<P, Q>, int> = 0>
    [[nodiscard]] tl::expected<PublishLoan<P>, Error> loan() {
        return issue(0);
    }
    template <class Q = P, std::enable_if_t<detail::PayloadTraits<Q>::dynamic && std::is_same_v<P, Q>, int> = 0>
    [[nodiscard]] tl::expected<PublishLoan<P>, Error> loan(size_t count) {
        return issue(count);
    }
    template <class Q = P,
              std::enable_if_t<detail::PayloadTraits<Q>::supportsUninitialized && std::is_same_v<P, Q>, int> = 0>
    [[nodiscard]] tl::expected<PublishLoan<P>, Error> loanForOverwrite(size_t count) {
        return issue(count, detail::ElementInitialization::Uninitialized);
    }
    template <class Q = P, std::enable_if_t<!detail::PayloadTraits<Q>::dynamic && std::is_same_v<P, Q>, int> = 0>
    [[nodiscard]] tl::expected<void, Error> publish(const typename Q::ValueType& value,
                                                    const CredentialsProvider& credentials = {}) {
        auto allocated = loan();
        if (!allocated)
            return tl::make_unexpected(allocated.error());
        std::memcpy(std::addressof(**allocated), std::addressof(value), sizeof(value));
        return std::move(*allocated).publish(credentials);
    }
    void revoke(Principal principal) noexcept {
        Expects(backend_);
        backend_->revoke(principal);
    }
    void close() noexcept {
        if (backend_)
            backend_->close();
    }

   private:
    friend class Domain;
    Publisher(std::shared_ptr<spi::PublisherBackend> backend, PayloadValidator<P> validator)
        : backend_(std::move(backend)) {
        if (validator)
            validator_ = std::make_shared<const PayloadValidator<P>>(std::move(validator));
    }
    tl::expected<PublishLoan<P>, Error> issue(
        size_t count, detail::ElementInitialization mode = detail::ElementInitialization::Value) {
        Expects(backend_);
        auto allocated = backend_->loan(count);
        if (!allocated)
            return tl::make_unexpected(allocated.error());
        return PublishLoan<P>(std::move(*allocated), validator_, mode);
    }
    std::shared_ptr<spi::PublisherBackend> backend_;
    std::shared_ptr<const PayloadValidator<P>> validator_;
};

template <class T>
class [[nodiscard]] Sample {
   public:
    const T& operator*() const noexcept {
        return *lease_;
    }
    const T* operator->() const noexcept {
        return lease_.get();
    }
    explicit operator bool() const noexcept {
        return bool(lease_);
    }
    const SampleInfo& info() const& noexcept {
        return info_;
    }
    SampleInfo info() && noexcept {
        return info_;
    }
    [[nodiscard]] Lease<T> takeLease() && noexcept {
        Expects(lease_);
        return std::move(lease_);
    }

   private:
    template <class>
    friend class Subscriber;
    Sample(Lease<T> lease, SampleInfo info) : lease_(std::move(lease)), info_(info) {
    }
    Lease<T> lease_;
    SampleInfo info_;
};

template <class P>
class Subscriber {
   public:
    using ConstView = typename detail::PayloadTraits<P>::ConstView;
    Subscriber(Subscriber&&) noexcept = default;
    Subscriber& operator=(Subscriber&& other) noexcept {
        if (this != &other) {
            close();
            backend_ = std::move(other.backend_);
            validator_ = std::move(other.validator_);
        }
        return *this;
    }
    ~Subscriber() {
        close();
    }

    [[nodiscard]] tl::expected<tl::optional<Sample<ConstView>>, Error> tryTake() {
        Expects(backend_);
        return decodeOptional(backend_->tryTake());
    }
    [[nodiscard]] tl::expected<Sample<ConstView>, Error> take(Duration timeout) {
        return take(Deadline::after(timeout));
    }
    [[nodiscard]] tl::expected<Sample<ConstView>, Error> take(Deadline deadline) {
        Expects(backend_);
        auto storage = backend_->take(deadline);
        if (!storage)
            return tl::make_unexpected(storage.error());
        return decode(std::move(*storage));
    }
    [[nodiscard]] tl::expected<tl::optional<Sample<ConstView>>, Error> latestRetained() {
        Expects(backend_);
        return decodeOptional(backend_->latestRetained());
    }
    [[nodiscard]] tl::expected<SubscriberStats, Error> stats() const {
        Expects(backend_);
        return backend_->stats();
    }
    [[nodiscard]] tl::expected<tl::optional<Sample<ConstView>>, Error> tryTakeLatest() {
        Expects(backend_);
        return decodeOptional(backend_->tryTakeLatest());
    }
    [[nodiscard]] tl::expected<Sample<ConstView>, Error> takeLatest(Duration timeout) {
        return takeLatest(Deadline::after(timeout));
    }
    [[nodiscard]] tl::expected<Sample<ConstView>, Error> takeLatest(Deadline deadline) {
        Expects(backend_);
        auto storage = backend_->takeLatest(deadline);
        if (!storage)
            return tl::make_unexpected(storage.error());
        return decode(std::move(*storage));
    }
    [[nodiscard]] tl::expected<void, Error> renew(const CredentialsProvider& credentials) {
        Expects(backend_);
        return backend_->renew(credentials);
    }
    void close() noexcept {
        if (backend_)
            backend_->close();
    }

   private:
    friend class Domain;
    friend class WaitSet;
    friend class Dispatcher;
    Subscriber(std::shared_ptr<spi::SubscriberBackend> backend, PayloadValidator<P> validator)
        : backend_(std::move(backend)), validator_(std::move(validator)) {
    }

    tl::expected<Sample<ConstView>, Error> decode(spi::Sample storage) {
        auto info = storage->info();
        auto lease = detail::leaseFrom<P>(std::move(storage));
        if (validator_) {
            bool accepted = false;
            try {
                accepted = validator_(*lease);
            } catch (...) {
                return detail::fail(ErrorReason::kCallbackFailed);
            }
            if (!accepted)
                return detail::fail(ErrorReason::kValidationRejected);
        }
        return Sample<ConstView>(std::move(lease), info);
    }
    tl::expected<tl::optional<Sample<ConstView>>, Error> decodeOptional(
        tl::expected<tl::optional<spi::Sample>, Error> storage) {
        if (!storage)
            return tl::make_unexpected(storage.error());
        if (!*storage)
            return tl::nullopt;
        auto lease = decode(std::move(**storage));
        if (!lease)
            return tl::make_unexpected(lease.error());
        return tl::optional<Sample<ConstView>>(std::move(*lease));
    }

    std::shared_ptr<spi::SubscriberBackend> backend_;
    PayloadValidator<P> validator_;
};
} // namespace rosa::direct
