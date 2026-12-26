#pragma once

#include <rosa/ErrorHandling.h>
#include <rosa/direct/Dispatcher.h>
#include <rosa/direct/Domain.h>
#include <rosa/direct/Lease.h>
#include <rosa/direct/Loan.h>
#include <rosa/direct/Topic.h>
#include <rosa/hardware/direct/detail/DirectRuntime.h>
#include <rosa/remote/TransportError.h>

#include <atomic>
#include <chrono>
#include <functional>
#include <gsl/assert>
#include <memory>
#include <tl/expected.hpp>
#include <tl/optional.hpp>
#include <utility>

namespace rosa::hardware::direct {

namespace detail {

class DirectChannelAccess;

template <class T>
class LoanConcept {
   public:
    using FailureType = ::rosa::ErrorInfo<::rosa::remote::TransportError>;
    virtual ~LoanConcept() = default;
    virtual T* value() noexcept = 0;
    virtual const void* owner() const noexcept = 0;
    virtual tl::expected<void, FailureType> commit() = 0;
};

template <class T>
class ReaderConcept {
   public:
    using FailureType = ::rosa::ErrorInfo<::rosa::remote::TransportError>;
    using OnSample = std::function<void(::rosa::direct::Lease<T>)>;
    using OnError = std::function<void(const FailureType&)>;
    virtual ~ReaderConcept() = default;
    virtual tl::expected<::rosa::direct::Lease<T>, FailureType> read(std::chrono::nanoseconds timeout) = 0;
    virtual tl::expected<::tl::optional<::rosa::direct::Lease<T>>, FailureType> tryRead() = 0;
    virtual tl::expected<::tl::optional<::rosa::direct::Lease<T>>, FailureType> latestRetained() = 0;
    virtual tl::expected<std::function<void()>, FailureType> startListening(OnSample onSample, OnError onError) = 0;
};

} // namespace detail

// RAII subscription handle backed by rosa::direct::DispatchRegistration
// (or a local stop callback for in-process hostless servants).
class [[nodiscard]] Listener {
   public:
    Listener() noexcept = default;
    explicit Listener(std::function<void()> cancel) noexcept : cancel_(std::move(cancel)) {
    }
    Listener(const Listener&) = delete;
    Listener& operator=(const Listener&) = delete;
    Listener(Listener&& other) noexcept : cancel_(std::exchange(other.cancel_, nullptr)) {
    }
    Listener& operator=(Listener&& other) noexcept {
        if (this != &other) {
            cancel();
            cancel_ = std::exchange(other.cancel_, nullptr);
        }
        return *this;
    }
    ~Listener() noexcept {
        cancel();
    }

    explicit operator bool() const noexcept {
        return static_cast<bool>(cancel_);
    }

    void cancel() noexcept {
        auto fn = std::exchange(cancel_, nullptr);
        if (fn) {
            try {
                fn();
            } catch (...) {
            }
        }
    }

   private:
    std::function<void()> cancel_;
};

// Move-only writable handle backed by rosa::direct::PublishLoan / RequestLoan
// (or a local in-process buffer when a servant runs without a Host).
template <class T>
class [[nodiscard]] Loan {
   public:
    using FailureType = ::rosa::ErrorInfo<::rosa::remote::TransportError>;

    Loan() noexcept = default;
    Loan(const Loan&) = delete;
    Loan& operator=(const Loan&) = delete;
    Loan(Loan&&) noexcept = default;
    Loan& operator=(Loan&&) noexcept = default;
    ~Loan() noexcept = default;

    explicit operator bool() const noexcept {
        return storage_ != nullptr;
    }

    T& operator*() noexcept {
        Expects(storage_ != nullptr);
        return *storage_->value();
    }
    T* operator->() noexcept {
        Expects(storage_ != nullptr);
        return storage_->value();
    }
    T* get() noexcept {
        return storage_ ? storage_->value() : nullptr;
    }

    void release() noexcept {
        storage_.reset();
    }

   private:
    friend class detail::DirectChannelAccess;
    explicit Loan(std::unique_ptr<detail::LoanConcept<T>> storage) noexcept : storage_(std::move(storage)) {
    }
    std::unique_ptr<detail::LoanConcept<T>> storage_;
};

// Move-only stream reader backed by rosa::direct::Subscriber + rosa::direct::Dispatcher.
template <class T>
class [[nodiscard]] Reader {
   public:
    using FailureType = ::rosa::ErrorInfo<::rosa::remote::TransportError>;
    using LeaseType = ::rosa::direct::Lease<T>;
    using OnSample = std::function<void(LeaseType)>;
    using OnError = std::function<void(const FailureType&)>;

    Reader() noexcept = default;
    Reader(const Reader&) = delete;
    Reader& operator=(const Reader&) = delete;
    Reader(Reader&&) noexcept = default;
    Reader& operator=(Reader&&) noexcept = default;
    ~Reader() noexcept = default;

    explicit operator bool() const noexcept {
        return storage_ != nullptr;
    }

    [[nodiscard]] tl::expected<LeaseType, FailureType> read(std::chrono::nanoseconds timeout) {
        if (!storage_) {
            return tl::make_unexpected(FailureType(::rosa::remote::TransportError::kDisconnected));
        }
        return storage_->read(timeout);
    }

    [[nodiscard]] tl::expected<::tl::optional<LeaseType>, FailureType> tryRead() {
        if (!storage_) {
            return tl::make_unexpected(FailureType(::rosa::remote::TransportError::kDisconnected));
        }
        return storage_->tryRead();
    }

    [[nodiscard]] tl::expected<::tl::optional<LeaseType>, FailureType> latestRetained() {
        if (!storage_) {
            return tl::make_unexpected(FailureType(::rosa::remote::TransportError::kDisconnected));
        }
        return storage_->latestRetained();
    }

    [[nodiscard]] tl::expected<Listener, FailureType> listen(OnSample onSample, OnError onError) {
        if (!storage_) {
            return tl::make_unexpected(FailureType(::rosa::remote::TransportError::kDisconnected));
        }
        if (!onSample || !onError) {
            return tl::make_unexpected(FailureType(::rosa::remote::TransportError::kProtocol));
        }
        auto stopper = storage_->startListening(std::move(onSample), std::move(onError));
        if (!stopper) {
            return tl::make_unexpected(stopper.error());
        }
        return Listener(std::move(*stopper));
    }

   private:
    friend class detail::DirectChannelAccess;
    explicit Reader(std::unique_ptr<detail::ReaderConcept<T>> storage) noexcept : storage_(std::move(storage)) {
    }
    std::unique_ptr<detail::ReaderConcept<T>> storage_;
};

namespace detail {

class DirectChannelAccess {
   public:
    template <class T>
    static Loan<T> makeLoan(std::unique_ptr<LoanConcept<T>> storage) noexcept {
        return Loan<T>(std::move(storage));
    }
    template <class T>
    static LoanConcept<T>* storageOf(Loan<T>& loan) noexcept {
        return loan.storage_.get();
    }
    template <class T>
    static bool ownedBy(const Loan<T>& loan, const void* owner) noexcept {
        return loan.storage_ != nullptr && loan.storage_->owner() == owner;
    }
    template <class T>
    static tl::expected<void, ::rosa::ErrorInfo<::rosa::remote::TransportError>> writeLoan(Loan<T>&& loan) {
        auto storage = std::move(loan.storage_);
        if (!storage) {
            return tl::make_unexpected(
                ::rosa::ErrorInfo<::rosa::remote::TransportError>(::rosa::remote::TransportError::kProtocol));
        }
        return storage->commit();
    }
    template <class T>
    static Reader<T> makeReader(std::unique_ptr<ReaderConcept<T>> storage) noexcept {
        return Reader<T>(std::move(storage));
    }
    template <class T>
    static ::rosa::direct::Lease<T> emptyLease() noexcept {
        static const T kEmpty{};
        return ::rosa::direct::detail::LeaseFactory::make(::rosa::direct::spi::Sample{}, kEmpty);
    }
};

// Local heap-backed Lease storage for hostless in-process servants & fakes.
template <class T>
class LocalSampleStorage final : public ::rosa::direct::spi::LeaseStorage {
   public:
    explicit LocalSampleStorage(T value) : value_(std::move(value)) {
    }
    const void* headerPtr() const noexcept override {
        return &value_;
    }
    const void* elementsPtr() const noexcept override {
        return nullptr;
    }
    size_t elementCount() const noexcept override {
        return 0;
    }
    ::rosa::direct::SampleInfo info() const noexcept override {
        return {};
    }
    const T& value() const noexcept {
        return value_;
    }

   private:
    T value_;
};

template <class T>
::rosa::direct::Lease<T> makeLocalLease(T value) {
    if constexpr (::rosa::direct::IsReadView<T>::value) {
        struct EmptyStorage final : ::rosa::direct::spi::LeaseStorage {
            const void* headerPtr() const noexcept override {
                return nullptr;
            }
            const void* elementsPtr() const noexcept override {
                return nullptr;
            }
            size_t elementCount() const noexcept override {
                return 0;
            }
            ::rosa::direct::SampleInfo info() const noexcept override {
                return {};
            }
        };
        return ::rosa::direct::detail::LeaseFactory::make(std::make_shared<EmptyStorage>(), value);
    } else {
        auto storage = std::make_shared<LocalSampleStorage<T>>(std::move(value));
        const T& ref = storage->value();
        return ::rosa::direct::detail::LeaseFactory::make(std::move(storage), ref);
    }
}

// Wraps a native rosa::direct::Subscriber<Payload> + optional view projector into Reader<T>.
template <class Payload, class T, class Projector>
class DirectSubscriberReader final : public ReaderConcept<T> {
   public:
    using FailureType = typename ReaderConcept<T>::FailureType;
    using OnSample = typename ReaderConcept<T>::OnSample;
    using OnError = typename ReaderConcept<T>::OnError;
    using ConstView = typename ::rosa::direct::Subscriber<Payload>::ConstView;

    DirectSubscriberReader(::rosa::direct::Subscriber<Payload> subscriber, Projector projector)
        : subscriber_(std::move(subscriber)), projector_(std::move(projector)) {
    }

    tl::expected<::rosa::direct::Lease<T>, FailureType> read(std::chrono::nanoseconds timeout) override {
        if (!subscriber_) {
            return tl::make_unexpected(FailureType(::rosa::remote::TransportError::kDisconnected));
        }
        const auto deadline = ::rosa::direct::Deadline::after(timeout);
        constexpr auto kLivenessPoll = std::chrono::milliseconds(25);
        for (;;) {
            const auto now = ::rosa::direct::Clock::now();
            const auto nextCheck = (now < ::rosa::direct::Clock::time_point::max() - kLivenessPoll)
                                       ? (now + kLivenessPoll)
                                       : ::rosa::direct::Clock::time_point::max();
            const auto stepDeadline = ::rosa::direct::Deadline::at(std::min(deadline.timePoint(), nextCheck));
            auto sample = subscriber_->take(stepDeadline);
            if (!sample) {
                if (sample.error().reason() == ::rosa::direct::ErrorReason::kTimeout) {
                    auto stats = subscriber_->stats();
                    if (stats && !stats->publisherOpen) {
                        return tl::make_unexpected(FailureType(::rosa::remote::TransportError::kDisconnected));
                    }
                    if (!deadline.isExpired()) {
                        continue;
                    }
                }
                return tl::make_unexpected(mapDirectError(sample.error()));
            }
            auto projected = project(std::move(*sample));
            if (projected) {
                return std::move(*projected);
            }
            if (deadline.isExpired()) {
                return tl::make_unexpected(projected.error());
            }
        }
    }

    tl::expected<::tl::optional<::rosa::direct::Lease<T>>, FailureType> tryRead() override {
        if (!subscriber_) {
            return tl::make_unexpected(FailureType(::rosa::remote::TransportError::kDisconnected));
        }
        for (;;) {
            auto sample = subscriber_->tryTake();
            if (!sample) {
                return tl::make_unexpected(mapDirectError(sample.error()));
            }
            if (!sample->has_value()) {
                auto stats = subscriber_->stats();
                if (stats && !stats->publisherOpen) {
                    return tl::make_unexpected(FailureType(::rosa::remote::TransportError::kDisconnected));
                }
                return ::tl::optional<::rosa::direct::Lease<T>>{};
            }
            auto projected = project(std::move(sample->value()));
            if (projected) {
                return ::tl::optional<::rosa::direct::Lease<T>>(std::move(*projected));
            }
        }
    }

    tl::expected<::tl::optional<::rosa::direct::Lease<T>>, FailureType> latestRetained() override {
        if (!subscriber_) {
            return tl::make_unexpected(FailureType(::rosa::remote::TransportError::kDisconnected));
        }
        auto sample = subscriber_->latestRetained();
        if (!sample) {
            return tl::make_unexpected(mapDirectError(sample.error()));
        }
        if (!sample->has_value()) {
            return ::tl::optional<::rosa::direct::Lease<T>>{};
        }
        auto projected = project(std::move(sample->value()));
        if (!projected) {
            return tl::make_unexpected(projected.error());
        }
        return ::tl::optional<::rosa::direct::Lease<T>>(std::move(*projected));
    }

    tl::expected<std::function<void()>, FailureType> startListening(OnSample onSample, OnError onError) override {
        if (!subscriber_) {
            return tl::make_unexpected(FailureType(::rosa::remote::TransportError::kDisconnected));
        }
        auto waitLoop = sharedDirectWaitLoop();
        if (!waitLoop) {
            return tl::make_unexpected(waitLoop.error());
        }
        auto sub = std::move(*subscriber_);
        subscriber_.reset();
        auto projector = projector_;
        return (*waitLoop)->attachSubscriber(
            std::move(sub),
            [onSample = std::move(onSample), onError,
             projector = std::move(projector)](::rosa::direct::Sample<ConstView> sample) mutable {
                auto lease = std::move(sample).takeLease();
                auto projected = projectLease(std::move(lease), projector);
                if (projected) {
                    onSample(std::move(*projected));
                } else {
                    onError(projected.error());
                }
            },
            std::move(onError));
    }

   private:
    static tl::expected<::rosa::direct::Lease<T>, FailureType> projectLease(::rosa::direct::Lease<ConstView> lease,
                                                                            const Projector& projector) {
        if constexpr (std::is_same_v<Projector, std::nullptr_t>) {
            return std::move(lease);
        } else {
            auto projected = std::move(lease).tryProject(projector);
            if (!projected) {
                return tl::make_unexpected(mapDirectError(projected.error()));
            }
            return std::move(*projected);
        }
    }

    tl::expected<::rosa::direct::Lease<T>, FailureType> project(::rosa::direct::Sample<ConstView> sample) {
        return projectLease(std::move(sample).takeLease(), projector_);
    }

    tl::optional<::rosa::direct::Subscriber<Payload>> subscriber_;
    Projector projector_;
};

template <class Payload, class T = typename ::rosa::direct::Subscriber<Payload>::ConstView,
          class Projector = std::nullptr_t>
Reader<T> makeDirectReader(::rosa::direct::Subscriber<Payload> subscriber, Projector projector = nullptr) {
    return DirectChannelAccess::makeReader<T>(
        std::make_unique<DirectSubscriberReader<Payload, T, Projector>>(std::move(subscriber), std::move(projector)));
}

// Wraps a native rosa::direct::PublishLoan<Fixed<T>> into Loan<T>.
template <class T, class Prepare>
class DirectFixedLoan final : public LoanConcept<T> {
   public:
    using FailureType = typename LoanConcept<T>::FailureType;
    DirectFixedLoan(::rosa::direct::PublishLoan<::rosa::direct::Fixed<T>> loan, const void* owner, Prepare prepare)
        : loan_(std::move(loan)), owner_(owner), prepare_(std::move(prepare)) {
    }
    T* value() noexcept override {
        return &(*loan_);
    }
    const void* owner() const noexcept override {
        return owner_;
    }
    tl::expected<void, FailureType> commit() override {
        if (!prepare_(*loan_)) {
            return tl::make_unexpected(FailureType(::rosa::remote::TransportError::kProtocol));
        }
        auto result = std::move(loan_).publish();
        if (!result) {
            return tl::make_unexpected(mapDirectError(result.error()));
        }
        return {};
    }

   private:
    ::rosa::direct::PublishLoan<::rosa::direct::Fixed<T>> loan_;
    const void* owner_;
    Prepare prepare_;
};

template <class T, class Prepare>
Loan<T> makeFixedLoan(::rosa::direct::PublishLoan<::rosa::direct::Fixed<T>> loan, const void* owner, Prepare prepare) {
    return DirectChannelAccess::makeLoan<T>(
        std::make_unique<DirectFixedLoan<T, Prepare>>(std::move(loan), owner, std::move(prepare)));
}

// Wraps a native rosa::direct::PublishLoan<Framed<Header, Element>> + View (e.g. CameraFrame, LaserScan) into
// Loan<View>.
template <class Header, class Element, class View, class Prepare>
class DirectFramedLoan final : public LoanConcept<View> {
   public:
    using FailureType = typename LoanConcept<View>::FailureType;
    DirectFramedLoan(::rosa::direct::PublishLoan<::rosa::direct::Framed<Header, Element>> loan, View view,
                     const void* owner, Prepare prepare)
        : loan_(std::move(loan)), view_(std::move(view)), owner_(owner), prepare_(std::move(prepare)) {
    }
    View* value() noexcept override {
        return &view_;
    }
    const void* owner() const noexcept override {
        return owner_;
    }
    tl::expected<void, FailureType> commit() override {
        if (!prepare_(loan_->header(), view_)) {
            return tl::make_unexpected(FailureType(::rosa::remote::TransportError::kProtocol));
        }
        auto result = std::move(loan_).publish();
        if (!result) {
            return tl::make_unexpected(mapDirectError(result.error()));
        }
        return {};
    }

   private:
    ::rosa::direct::PublishLoan<::rosa::direct::Framed<Header, Element>> loan_;
    View view_;
    const void* owner_;
    Prepare prepare_;
};

template <class Header, class Element, class View, class Prepare>
Loan<View> makeFramedLoan(::rosa::direct::PublishLoan<::rosa::direct::Framed<Header, Element>> loan, View view,
                          const void* owner, Prepare prepare) {
    return DirectChannelAccess::makeLoan<View>(std::make_unique<DirectFramedLoan<Header, Element, View, Prepare>>(
        std::move(loan), std::move(view), owner, std::move(prepare)));
}

// Local heap-backed Loan for hostless in-process servants & tests.
template <class T>
class LocalCallbackLoan final : public LoanConcept<T> {
   public:
    using FailureType = typename LoanConcept<T>::FailureType;
    using CommitFn = std::function<tl::expected<void, FailureType>(T&)>;
    LocalCallbackLoan(T initial, const void* owner, CommitFn commitFn)
        : value_(std::move(initial)), owner_(owner), commitFn_(std::move(commitFn)) {
    }
    T* value() noexcept override {
        return &value_;
    }
    const void* owner() const noexcept override {
        return owner_;
    }
    tl::expected<void, FailureType> commit() override {
        if (!commitFn_) {
            return {};
        }
        return commitFn_(value_);
    }

   private:
    T value_;
    const void* owner_;
    CommitFn commitFn_;
};

template <class T>
Loan<T> makeLocalLoan(
    T initial, const void* owner,
    std::function<tl::expected<void, ::rosa::ErrorInfo<::rosa::remote::TransportError>>(T&)> commitFn = {}) {
    return DirectChannelAccess::makeLoan<T>(
        std::make_unique<LocalCallbackLoan<T>>(std::move(initial), owner, std::move(commitFn)));
}

} // namespace detail
} // namespace rosa::hardware::direct
