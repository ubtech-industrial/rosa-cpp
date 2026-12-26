#pragma once

#include <functional>

#include "rosa/direct/Lease.h"
#include "rosa/direct/Payload.h"

namespace rosa::direct {

template <class P>
class Publisher;
template <class Req, class Rep>
class Client;
template <class Req, class Rep>
class IncomingCall;
template <class Rep>
class PendingCall;

namespace detail {
template <class P, class S>
class WritableLoan {
   public:
    using MutableView = typename PayloadTraits<P>::MutableView;
    using AccessView = std::conditional_t<PayloadTraits<P>::dynamic, const MutableView&, MutableView&>;
    using AccessPtr = std::conditional_t<PayloadTraits<P>::dynamic, const MutableView*, MutableView*>;
    WritableLoan(const WritableLoan&) = delete;
    WritableLoan& operator=(const WritableLoan&) = delete;
    WritableLoan(WritableLoan&&) noexcept = default;
    WritableLoan& operator=(WritableLoan&& other) noexcept {
        if (this != &other) {
            discard();
            storage_ = std::move(other.storage_);
            if constexpr (PayloadTraits<P>::dynamic) {
                view_.reset();
                other.view_.reset();
                if (storage_)
                    view_.emplace(PayloadTraits<P>::write(*storage_));
            }
        }
        return *this;
    }
    ~WritableLoan() {
        discard();
    }
    AccessView operator*() noexcept {
        Expects(storage_);
        if constexpr (PayloadTraits<P>::dynamic)
            return *view_;
        else
            return PayloadTraits<P>::write(*storage_);
    }
    AccessPtr operator->() noexcept {
        return std::addressof(**this);
    }
    AccessView view() noexcept {
        return **this;
    }
    template <class V = MutableView>
    auto elements() noexcept -> decltype(std::declval<const V&>().elements()) {
        return view().elements();
    }
    template <
        class V = MutableView,
        std::enable_if_t<PayloadTraits<P>::dynamic && std::is_same_v<V, gsl::span<typename V::element_type>>, int> = 0>
    V elements() noexcept {
        return view();
    }
    template <class V = MutableView>
    auto header() noexcept -> decltype(std::declval<const V&>().header()) {
        return view().header();
    }
    void discard() noexcept {
        if (storage_)
            std::exchange(storage_, {})->discard();
        if constexpr (PayloadTraits<P>::dynamic)
            view_.reset();
    }

   protected:
    explicit WritableLoan(std::shared_ptr<S> storage, ElementInitialization mode) noexcept
        : storage_(std::move(storage)) {
        PayloadTraits<P>::initialize(*storage_, mode);
        if constexpr (PayloadTraits<P>::dynamic)
            view_.emplace(PayloadTraits<P>::write(*storage_));
    }
    std::shared_ptr<S> consume() noexcept {
        Expects(storage_);
        if constexpr (PayloadTraits<P>::dynamic)
            view_.reset();
        return std::exchange(storage_, {});
    }
    bool active() const noexcept {
        return bool(storage_);
    }

   private:
    std::shared_ptr<S> storage_;
    std::conditional_t<PayloadTraits<P>::dynamic, tl::optional<MutableView>, std::nullptr_t> view_{};
};

} // namespace detail
template <class P>
using PayloadValidator = std::function<bool(const typename detail::PayloadTraits<P>::ConstView&)>;

template <class P>
class [[nodiscard]] PublishLoan : private detail::WritableLoan<P, spi::PublishLoanStorage> {
    using Base = detail::WritableLoan<P, spi::PublishLoanStorage>;

   public:
    using typename Base::MutableView;
    using Base::operator*;
    using Base::operator->;
    using Base::discard;
    using Base::elements;
    using Base::header;
    using Base::view;
    explicit operator bool() const noexcept {
        return this->active();
    }
    PublishLoan(const PublishLoan&) = delete;
    PublishLoan& operator=(const PublishLoan&) = delete;
    PublishLoan(PublishLoan&&) noexcept = default;
    PublishLoan& operator=(PublishLoan&&) noexcept = default;
    ~PublishLoan() = default;

    [[nodiscard]] tl::expected<void, Error> publish(const CredentialsProvider& credentials = {}) && noexcept {
        auto storage = this->consume();
        bool accepted = true;
        if (validator_) {
            try {
                accepted = (*validator_)(detail::PayloadTraits<P>::read(*storage));
            } catch (...) {
                storage->discard();
                return detail::fail(ErrorReason::kCallbackFailed);
            }
        }
        if (accepted)
            return storage->publish(credentials);
        storage->discard();
        return detail::fail(ErrorReason::kValidationRejected);
    }

   private:
    friend class Publisher<P>;
    PublishLoan(std::shared_ptr<spi::PublishLoanStorage> storage, std::shared_ptr<const PayloadValidator<P>> validator,
                detail::ElementInitialization mode) noexcept
        : Base(std::move(storage), mode), validator_(std::move(validator)) {
    }
    std::shared_ptr<const PayloadValidator<P>> validator_;
};

template <class Req, class Rep>
class [[nodiscard]] RequestLoan : private detail::WritableLoan<Req, spi::RequestLoanStorage> {
    using Base = detail::WritableLoan<Req, spi::RequestLoanStorage>;

   public:
    using typename Base::MutableView;
    using Base::operator*;
    using Base::operator->;
    using Base::discard;
    using Base::elements;
    using Base::header;
    using Base::view;
    explicit operator bool() const noexcept {
        return this->active();
    }
    RequestLoan(const RequestLoan&) = delete;
    RequestLoan& operator=(const RequestLoan&) = delete;
    RequestLoan(RequestLoan&&) noexcept = default;
    RequestLoan& operator=(RequestLoan&&) noexcept = default;
    ~RequestLoan() = default;

    [[nodiscard]] tl::expected<PendingCall<Rep>, Error> startCall(Duration timeout,
                                                                  const CredentialsProvider& credentials = {}) && {
        return std::move(*this).startCall(Deadline::after(timeout), credentials);
    }
    [[nodiscard]] tl::expected<PendingCall<Rep>, Error> startCall(Deadline deadline,
                                                                  const CredentialsProvider& credentials = {}) &&;
    [[nodiscard]] tl::expected<Lease<typename detail::PayloadTraits<Rep>::ConstView>, Error> call(
        Duration timeout, const CredentialsProvider& credentials = {}) && {
        return std::move(*this).call(Deadline::after(timeout), credentials);
    }
    [[nodiscard]] tl::expected<Lease<typename detail::PayloadTraits<Rep>::ConstView>, Error> call(
        Deadline deadline, const CredentialsProvider& credentials = {}) &&;

   private:
    friend class Client<Req, Rep>;
    explicit RequestLoan(std::shared_ptr<spi::RequestLoanStorage> storage, detail::ElementInitialization mode) noexcept
        : Base(std::move(storage), mode) {
    }
};

template <class Rep>
class [[nodiscard]] ResponseLoan : private detail::WritableLoan<Rep, spi::ResponseLoanStorage> {
    using Base = detail::WritableLoan<Rep, spi::ResponseLoanStorage>;

   public:
    using typename Base::MutableView;
    using Base::operator*;
    using Base::operator->;
    using Base::discard;
    using Base::elements;
    using Base::header;
    using Base::view;
    explicit operator bool() const noexcept {
        return this->active();
    }
    ResponseLoan(const ResponseLoan&) = delete;
    ResponseLoan& operator=(const ResponseLoan&) = delete;
    ResponseLoan(ResponseLoan&&) noexcept = default;
    ResponseLoan& operator=(ResponseLoan&&) noexcept = default;
    ~ResponseLoan() = default;

    [[nodiscard]] tl::expected<void, Error> reply() && noexcept {
        return this->consume()->reply();
    }

   private:
    template <class, class>
    friend class IncomingCall;
    explicit ResponseLoan(std::shared_ptr<spi::ResponseLoanStorage> storage,
                          detail::ElementInitialization mode) noexcept
        : Base(std::move(storage), mode) {
    }
};
} // namespace rosa::direct
