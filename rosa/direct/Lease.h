#pragma once

#include <functional>
#include <gsl/assert>
#include <gsl/span>
#include <tl/optional.hpp>
#include <type_traits>

#include "rosa/direct/spi/Storage.h"

namespace rosa::direct {
template <class T>
class Lease;
template <class T>
class SharedLease;
template <class Header, class Element>
class ConstFramedView;

// Opt-in trait for trivially copyable read-only view structs whose spans or
// pointers reference storage owned by the underlying Lease.
template <class T>
struct IsReadView : std::false_type {};

namespace detail {
template <class T>
inline constexpr bool inlineDescriptor = IsReadView<T>::value && std::is_trivially_copyable_v<T>;
template <class T, size_t Extent>
inline constexpr bool inlineDescriptor<gsl::span<T, Extent>> = std::is_const_v<T>;
template <class H, class E>
inline constexpr bool inlineDescriptor<ConstFramedView<H, E>> = true;
template <>
inline constexpr bool inlineDescriptor<std::string_view> = true;

// Descriptors are copied inline. A projected reference must point into
// the leased payload, never into a temporary descriptor or external object.
template <class T>
class ReadView {
    static constexpr bool descriptor = inlineDescriptor<T>;
    static_assert(!descriptor || std::is_trivially_copyable_v<T>,
                  "read-only view descriptors must be trivially copyable");
    std::conditional_t<descriptor, T, const T*> data_;

   public:
    explicit ReadView(const T& value) noexcept
        : data_([&] {
              if constexpr (descriptor)
                  return value;
              else
                  return std::addressof(value);
          }()) {
    }
    const T& get() const noexcept {
        if constexpr (descriptor)
            return data_;
        else
            return *data_;
    }
};

struct LeaseFactory {
    template <class V, class T = std::decay_t<V>>
    static Lease<T> make(spi::Sample storage, V&& view);
};
} // namespace detail

template <class T>
class [[nodiscard]] SharedLease {
   public:
    SharedLease(const SharedLease&) = default;
    SharedLease& operator=(const SharedLease&) = default;
    SharedLease(SharedLease&&) noexcept = default;
    SharedLease& operator=(SharedLease&&) noexcept = default;

    explicit operator bool() const noexcept {
        return bool(storage_);
    }
    const T& operator*() const noexcept {
        Expects(storage_);
        return view_.get();
    }
    const T* operator->() const noexcept {
        return std::addressof(**this);
    }
    const T* get() const noexcept {
        return operator->();
    }

    template <class Projector, class V = std::invoke_result_t<Projector, const T&>, class U = std::decay_t<V>>
    [[nodiscard]] SharedLease<U> project(Projector&& projector) const {
        static_assert(!IsReadView<U>::value || std::is_trivially_copyable_v<U>,
                      "IsReadView specialization requires a trivially copyable read-only view");
        static_assert(std::is_lvalue_reference_v<V> || detail::inlineDescriptor<U>,
                      "projection requires a stable reference or a read-only descriptor");
        Expects(storage_);
        auto keep = storage_;
        detail::ReadView<U> view(std::invoke(std::forward<Projector>(projector), view_.get()));
        return SharedLease<U>(std::move(keep), std::move(view));
    }
    template <class Projector, class U = typename std::invoke_result_t<Projector, const T&>::value_type>
    [[nodiscard]] tl::expected<SharedLease<U>, Error> tryProject(Projector&& projector) const {
        static_assert(!IsReadView<U>::value || std::is_trivially_copyable_v<U>,
                      "IsReadView specialization requires a trivially copyable read-only view");
        static_assert(detail::inlineDescriptor<U>, "checked projection requires a read-only descriptor");
        Expects(storage_);
        auto keep = storage_;
        try {
            auto value = std::invoke(std::forward<Projector>(projector), view_.get());
            if (!value)
                return tl::make_unexpected(value.error());
            return SharedLease<U>(std::move(keep), detail::ReadView<U>(*value));
        } catch (...) {
            return detail::fail(ErrorReason::kCallbackFailed, "projector threw");
        }
    }
    void reset() noexcept {
        storage_.reset();
    }

   private:
    template <class>
    friend class Lease;
    template <class>
    friend class SharedLease;
    SharedLease(spi::Sample storage, detail::ReadView<T> view) noexcept
        : storage_(std::move(storage)), view_(std::move(view)) {
    }
    spi::Sample storage_;
    detail::ReadView<T> view_;
};

template <class T>
class [[nodiscard]] Lease {
   public:
    Lease(const Lease&) = delete;
    Lease& operator=(const Lease&) = delete;
    Lease(Lease&&) noexcept = default;
    Lease& operator=(Lease&&) noexcept = default;

    explicit operator bool() const noexcept {
        return bool(storage_);
    }
    const T& operator*() const noexcept {
        Expects(storage_);
        return view_.get();
    }
    const T* operator->() const noexcept {
        return std::addressof(**this);
    }
    const T* get() const noexcept {
        return operator->();
    }

    template <class Projector, class V = std::invoke_result_t<Projector, const T&>, class U = std::decay_t<V>>
    [[nodiscard]] Lease<U> project(Projector&& projector) && {
        static_assert(!IsReadView<U>::value || std::is_trivially_copyable_v<U>,
                      "IsReadView specialization requires a trivially copyable read-only view");
        static_assert(std::is_lvalue_reference_v<V> || detail::inlineDescriptor<U>,
                      "projection requires a stable reference or a read-only descriptor");
        Expects(storage_);
        auto keep = std::move(storage_);
        detail::ReadView<U> view(std::invoke(std::forward<Projector>(projector), view_.get()));
        return Lease<U>(std::move(keep), std::move(view));
    }
    template <class Projector, class U = typename std::invoke_result_t<Projector, const T&>::value_type>
    [[nodiscard]] tl::expected<Lease<U>, Error> tryProject(Projector&& projector) && {
        static_assert(!IsReadView<U>::value || std::is_trivially_copyable_v<U>,
                      "IsReadView specialization requires a trivially copyable read-only view");
        static_assert(detail::inlineDescriptor<U>, "checked projection requires a read-only descriptor");
        Expects(storage_);
        auto keep = std::move(storage_);
        try {
            auto value = std::invoke(std::forward<Projector>(projector), view_.get());
            if (!value)
                return tl::make_unexpected(value.error());
            return Lease<U>(std::move(keep), detail::ReadView<U>(*value));
        } catch (...) {
            return detail::fail(ErrorReason::kCallbackFailed, "projector threw");
        }
    }
    [[nodiscard]] SharedLease<T> share() && noexcept {
        Expects(storage_);
        return SharedLease<T>(std::move(storage_), std::move(view_));
    }
    void reset() noexcept {
        storage_.reset();
    }

   private:
    friend struct detail::LeaseFactory;
    template <class>
    friend class Lease;
    Lease(spi::Sample storage, detail::ReadView<T> view) noexcept
        : storage_(std::move(storage)), view_(std::move(view)) {
    }
    spi::Sample storage_;
    detail::ReadView<T> view_;
};

template <class V, class T>
Lease<T> detail::LeaseFactory::make(spi::Sample storage, V&& view) {
    return Lease<T>(std::move(storage), ReadView<T>(std::forward<V>(view)));
}
} // namespace rosa::direct
