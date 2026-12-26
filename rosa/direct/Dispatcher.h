#pragma once
#include <atomic>

#include "rosa/direct/Options.h"
#include "rosa/direct/WaitSet.h"

namespace rosa::direct {
namespace detail {
struct DispatchEntry;
struct DispatchState;
template <class T, class = void>
struct UsesBool : std::false_type {};
template <class T>
struct UsesBool<T, std::void_t<decltype(static_cast<bool>(std::declval<const T&>()))>> : std::true_type {};
} // namespace detail

class [[nodiscard]] DispatchRegistration {
   public:
    DispatchRegistration(DispatchRegistration&&) noexcept = default;
    DispatchRegistration& operator=(DispatchRegistration&&) noexcept;
    ~DispatchRegistration();
    void detach() noexcept;
    [[nodiscard]] tl::expected<void, Error> detachAndWait() noexcept;

   private:
    friend class Dispatcher;
    DispatchRegistration(const std::shared_ptr<detail::DispatchState>&,
                         std::shared_ptr<detail::DispatchEntry>) noexcept;
    std::weak_ptr<detail::DispatchState> state_;
    std::weak_ptr<detail::DispatchEntry> entry_;
};

enum class DispatcherState {
    kStopped,
    kRunning,
    kStopping
};

class Dispatcher {
   public:
    using ErrorHandler = std::function<void(const Error&)>;
    Dispatcher(Dispatcher&&) noexcept = default;
    Dispatcher& operator=(Dispatcher&&) noexcept;
    // A worker destroying its Dispatcher requests stop. In-flight callbacks
    // may finish after this destructor returns on that worker.
    ~Dispatcher();

    template <class P, class OnSample>
    [[nodiscard]] tl::expected<DispatchRegistration, Error> attach(Subscriber<P>&& endpoint, OnSample&& callback,
                                                                   ErrorHandler onError = {}) {
        return attachEndpoint(std::move(endpoint), std::forward<OnSample>(callback), std::move(onError));
    }
    template <class Req, class Rep, class OnRequest>
    [[nodiscard]] tl::expected<DispatchRegistration, Error> attach(Server<Req, Rep>&& endpoint, OnRequest&& callback,
                                                                   ErrorHandler onError = {}) {
        return attachEndpoint(std::move(endpoint), std::forward<OnRequest>(callback), std::move(onError));
    }
    [[nodiscard]] tl::expected<void, Error> start();
    void requestStop() noexcept;
    [[nodiscard]] tl::expected<void, Error> stop() noexcept;
    DispatcherState state() const noexcept;
    [[nodiscard]] tl::optional<Error> fatalError() const noexcept;

   private:
    friend class Domain;
    Dispatcher(std::shared_ptr<spi::WaitSetBackend>, DispatcherOptions);
    using Invoke = std::function<tl::expected<void, Error>(const std::atomic<bool>&, bool&)>;
    tl::expected<DispatchRegistration, Error> attachTo(const std::shared_ptr<spi::Waitable>&, Invoke, ErrorHandler);
    template <class Endpoint, class Callback>
    tl::expected<DispatchRegistration, Error> attachEndpoint(Endpoint&& endpoint, Callback&& callback,
                                                             ErrorHandler onError) {
        Expects(state_ && endpoint.backend_);
        if constexpr (detail::UsesBool<std::decay_t<Callback>>::value)
            Expects(static_cast<bool>(callback));
        std::shared_ptr<Endpoint> owned;
        std::shared_ptr<std::decay_t<Callback>> fn;
        try {
            owned = std::make_shared<Endpoint>(std::move(endpoint));
            fn = std::make_shared<std::decay_t<Callback>>(std::forward<Callback>(callback));
        } catch (const std::bad_alloc&) {
            if (owned)
                endpoint = std::move(*owned);
            return detail::fail(ErrorReason::kCapacityExceeded, "allocate dispatch endpoint");
        } catch (...) {
            if (owned)
                endpoint = std::move(*owned);
            return detail::fail(ErrorReason::kCallbackFailed, "construct dispatch callback");
        }
        auto restore = [&] {
            if (owned)
                endpoint = std::move(*owned);
        };
        try {
            auto invoke = [owned, fn](const std::atomic<bool>& attached, bool& delivered) -> tl::expected<void, Error> {
                auto item = owned->tryTake();
                if (!item)
                    return tl::make_unexpected(item.error());
                if (!*item || !attached.load())
                    return {};
                delivered = true;
                using R = std::invoke_result_t<decltype(*fn), decltype(std::move(**item))>;
                static_assert(std::is_void_v<R> || std::is_same_v<R, tl::expected<void, Error>>,
                              "dispatch handler must return void or tl::expected<void, Error>");
                if constexpr (std::is_void_v<R>)
                    std::invoke(*fn, std::move(**item));
                else
                    return std::invoke(*fn, std::move(**item));
                return {};
            };
            auto handle = attachTo(owned->backend_, std::move(invoke), std::move(onError));
            if (!handle)
                restore();
            return handle;
        } catch (const std::bad_alloc&) {
            restore();
            return detail::fail(ErrorReason::kCapacityExceeded, "allocate dispatch callback");
        }
    }

    std::shared_ptr<detail::DispatchState> state_;
};
} // namespace rosa::direct
