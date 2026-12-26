#pragma once

#include "rosa/direct/CallContext.h"
#include "rosa/direct/Topic.h"

namespace rosa::direct {
template <class Rep>
class [[nodiscard]] PendingCall {
   public:
    using ConstView = typename detail::PayloadTraits<Rep>::ConstView;
    PendingCall(PendingCall&&) noexcept = default;
    PendingCall& operator=(PendingCall&& other) noexcept {
        if (this != &other) {
            cancel();
            backend_ = std::move(other.backend_);
        }
        return *this;
    }
    ~PendingCall() {
        cancel();
    }

    Deadline deadline() const noexcept {
        Expects(backend_);
        return backend_->deadline();
    }
    bool isExpired() const noexcept {
        return deadline().isExpired();
    }
    [[nodiscard]] tl::expected<tl::optional<Lease<ConstView>>, Error> tryTake() {
        Expects(backend_);
        auto storage = backend_->tryTake();
        if (!storage)
            return tl::make_unexpected(storage.error());
        if (!*storage)
            return tl::nullopt;
        return tl::optional<Lease<ConstView>>(detail::leaseFrom<Rep>(std::move(**storage)));
    }
    [[nodiscard]] tl::expected<Lease<ConstView>, Error> take(Duration timeout) {
        return take(Deadline::after(timeout));
    }
    [[nodiscard]] tl::expected<Lease<ConstView>, Error> take(Deadline deadline) {
        Expects(backend_);
        auto storage = backend_->wait(deadline);
        if (!storage)
            return tl::make_unexpected(storage.error());
        return detail::leaseFrom<Rep>(std::move(*storage));
    }
    void cancel() noexcept {
        if (backend_)
            backend_->cancel();
    }

   private:
    template <class, class>
    friend class RequestLoan;
    friend class WaitSet;
    explicit PendingCall(std::shared_ptr<spi::PendingCallBackend> backend) noexcept : backend_(std::move(backend)) {
    }
    std::shared_ptr<spi::PendingCallBackend> backend_;
};

template <class Req, class Rep>
tl::expected<PendingCall<Rep>, Error> RequestLoan<Req, Rep>::startCall(Deadline deadline,
                                                                       const CredentialsProvider& credentials) && {
    auto pending = this->consume()->send(deadline, credentials);
    if (!pending)
        return tl::make_unexpected(pending.error());
    return PendingCall<Rep>(std::move(*pending));
}
template <class Req, class Rep>
tl::expected<Lease<typename detail::PayloadTraits<Rep>::ConstView>, Error> RequestLoan<Req, Rep>::call(
    Deadline deadline, const CredentialsProvider& credentials) && {
    auto pending = std::move(*this).startCall(deadline, credentials);
    if (!pending)
        return tl::make_unexpected(pending.error());
    return pending->take(deadline);
}

template <class Req, class Rep>
class Client {
   public:
    Client(Client&&) noexcept = default;
    Client& operator=(Client&& other) noexcept {
        if (this != &other) {
            close();
            backend_ = std::move(other.backend_);
        }
        return *this;
    }
    ~Client() {
        close();
    }

    template <class Q = Req, std::enable_if_t<!detail::PayloadTraits<Q>::dynamic && std::is_same_v<Q, Req>, int> = 0>
    [[nodiscard]] tl::expected<RequestLoan<Req, Rep>, Error> loanRequest() {
        return issue(0);
    }
    template <class Q = Req, std::enable_if_t<detail::PayloadTraits<Q>::dynamic && std::is_same_v<Q, Req>, int> = 0>
    [[nodiscard]] tl::expected<RequestLoan<Req, Rep>, Error> loanRequest(size_t count) {
        return issue(count);
    }
    template <class Q = Req,
              std::enable_if_t<detail::PayloadTraits<Q>::supportsUninitialized && std::is_same_v<Req, Q>, int> = 0>
    [[nodiscard]] tl::expected<RequestLoan<Req, Rep>, Error> loanRequestForOverwrite(size_t count) {
        return issue(count, detail::ElementInitialization::Uninitialized);
    }
    template <class Q = Req, std::enable_if_t<!detail::PayloadTraits<Q>::dynamic && std::is_same_v<Q, Req>, int> = 0>
    [[nodiscard]] tl::expected<Lease<typename detail::PayloadTraits<Rep>::ConstView>, Error> call(
        const typename Q::ValueType& value, Duration timeout, const CredentialsProvider& credentials = {}) {
        return call(value, Deadline::after(timeout), credentials);
    }
    template <class Q = Req, std::enable_if_t<!detail::PayloadTraits<Q>::dynamic && std::is_same_v<Q, Req>, int> = 0>
    [[nodiscard]] tl::expected<Lease<typename detail::PayloadTraits<Rep>::ConstView>, Error> call(
        const typename Q::ValueType& value, Deadline deadline, const CredentialsProvider& credentials = {}) {
        auto loan = loanRequest();
        if (!loan)
            return tl::make_unexpected(loan.error());
        std::memcpy(std::addressof(**loan), std::addressof(value), sizeof(value));
        return std::move(*loan).call(deadline, credentials);
    }
    template <class Q = Req, std::enable_if_t<!detail::PayloadTraits<Q>::dynamic && std::is_same_v<Q, Req>, int> = 0>
    [[nodiscard]] tl::expected<PendingCall<Rep>, Error> startCall(const typename Q::ValueType& value, Duration timeout,
                                                                  const CredentialsProvider& credentials = {}) {
        return startCall(value, Deadline::after(timeout), credentials);
    }
    template <class Q = Req, std::enable_if_t<!detail::PayloadTraits<Q>::dynamic && std::is_same_v<Q, Req>, int> = 0>
    [[nodiscard]] tl::expected<PendingCall<Rep>, Error> startCall(const typename Q::ValueType& value, Deadline deadline,
                                                                  const CredentialsProvider& credentials = {}) {
        auto loan = loanRequest();
        if (!loan)
            return tl::make_unexpected(loan.error());
        std::memcpy(std::addressof(**loan), std::addressof(value), sizeof(value));
        return std::move(*loan).startCall(deadline, credentials);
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
    explicit Client(std::shared_ptr<spi::ClientBackend> backend) : backend_(std::move(backend)) {
    }
    tl::expected<RequestLoan<Req, Rep>, Error> issue(
        size_t count, detail::ElementInitialization mode = detail::ElementInitialization::Value) {
        Expects(backend_);
        auto loan = backend_->loanRequest(count);
        if (!loan)
            return tl::make_unexpected(loan.error());
        return RequestLoan<Req, Rep>(std::move(*loan), mode);
    }
    std::shared_ptr<spi::ClientBackend> backend_;
};

template <class Req, class Rep>
class [[nodiscard]] IncomingCall {
   public:
    using RequestView = typename detail::PayloadTraits<Req>::ConstView;
    IncomingCall(IncomingCall&&) noexcept = default;
    IncomingCall& operator=(IncomingCall&& other) noexcept {
        if (this != &other) {
            abandon();
            backend_ = std::move(other.backend_);
            view_ = std::move(other.view_);
        }
        return *this;
    }
    ~IncomingCall() {
        abandon();
    }
    const RequestView& request() const noexcept {
        Expects(backend_);
        return view_.get();
    }
    CallContext context() const noexcept {
        Expects(backend_);
        return CallContext(backend_);
    }
    Deadline deadline() const noexcept {
        Expects(backend_);
        return backend_->deadline();
    }
    bool isExpired() const noexcept {
        return deadline().isExpired();
    }
    template <class Q = Rep, std::enable_if_t<!detail::PayloadTraits<Q>::dynamic && std::is_same_v<Q, Rep>, int> = 0>
    [[nodiscard]] tl::expected<ResponseLoan<Rep>, Error> loanResponse() {
        return issue(0);
    }
    template <class Q = Rep, std::enable_if_t<detail::PayloadTraits<Q>::dynamic && std::is_same_v<Q, Rep>, int> = 0>
    [[nodiscard]] tl::expected<ResponseLoan<Rep>, Error> loanResponse(size_t count) {
        return issue(count);
    }
    template <class Q = Rep,
              std::enable_if_t<detail::PayloadTraits<Q>::supportsUninitialized && std::is_same_v<Rep, Q>, int> = 0>
    [[nodiscard]] tl::expected<ResponseLoan<Rep>, Error> loanResponseForOverwrite(size_t count) {
        return issue(count, detail::ElementInitialization::Uninitialized);
    }
    template <class Q = Rep, std::enable_if_t<!detail::PayloadTraits<Q>::dynamic && std::is_same_v<Q, Rep>, int> = 0>
    [[nodiscard]] tl::expected<void, Error> reply(const typename Q::ValueType& response) && {
        auto loan = loanResponse();
        if (!loan) {
            abandon();
            backend_.reset();
            return tl::make_unexpected(loan.error());
        }
        std::memcpy(std::addressof(**loan), std::addressof(response), sizeof(response));
        auto consumed = std::exchange(backend_, {});
        return std::move(*loan).reply();
    }
    [[nodiscard]] tl::expected<void, Error> reject(const Error& error) && {
        Expects(backend_);
        return std::exchange(backend_, {})->reject(error);
    }

   private:
    template <class, class>
    friend class Server;
    explicit IncomingCall(std::shared_ptr<spi::IncomingCallBackend> backend)
        : backend_(std::move(backend)), view_(detail::PayloadTraits<Req>::read(backend_->requestStorage())) {
    }
    tl::expected<ResponseLoan<Rep>, Error> issue(
        size_t count, detail::ElementInitialization mode = detail::ElementInitialization::Value) {
        Expects(backend_);
        auto loan = backend_->loanResponse(count);
        if (!loan)
            return tl::make_unexpected(loan.error());
        return ResponseLoan<Rep>(std::move(*loan), mode);
    }
    void abandon() noexcept {
        if (backend_)
            backend_->abandon();
    }
    std::shared_ptr<spi::IncomingCallBackend> backend_;
    detail::ReadView<RequestView> view_;
};

template <class Req, class Rep>
class Server {
   public:
    Server(Server&&) noexcept = default;
    Server& operator=(Server&& other) noexcept {
        if (this != &other) {
            close();
            backend_ = std::move(other.backend_);
        }
        return *this;
    }
    ~Server() {
        close();
    }
    [[nodiscard]] tl::expected<tl::optional<IncomingCall<Req, Rep>>, Error> tryTake() {
        Expects(backend_);
        auto pending = backend_->tryTake();
        if (!pending)
            return tl::make_unexpected(pending.error());
        if (!*pending)
            return tl::nullopt;
        return tl::optional<IncomingCall<Req, Rep>>(IncomingCall<Req, Rep>(std::move(**pending)));
    }
    [[nodiscard]] tl::expected<IncomingCall<Req, Rep>, Error> take(Duration timeout) {
        return take(Deadline::after(timeout));
    }
    [[nodiscard]] tl::expected<IncomingCall<Req, Rep>, Error> take(Deadline deadline) {
        Expects(backend_);
        auto pending = backend_->take(deadline);
        if (!pending)
            return tl::make_unexpected(pending.error());
        return IncomingCall<Req, Rep>(std::move(*pending));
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
    friend class WaitSet;
    friend class Dispatcher;
    explicit Server(std::shared_ptr<spi::ServerBackend> backend) : backend_(std::move(backend)) {
    }
    std::shared_ptr<spi::ServerBackend> backend_;
};
} // namespace rosa::direct
