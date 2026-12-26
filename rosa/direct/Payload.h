#pragma once

#include <limits>
#include <new>

#include "rosa/direct/Layout.h"
#include "rosa/direct/spi/LayoutSpec.h"

namespace rosa::direct {

namespace detail {
constexpr uint64_t mixType(uint64_t type, uint64_t value) noexcept {
    return (type ^ value) * 1099511628211ULL;
}
template <class T>
constexpr uint64_t builtinWireId() noexcept {
    if constexpr (std::is_integral_v<T> && !std::is_same_v<T, bool> && !std::is_same_v<T, wchar_t> &&
                  !std::is_same_v<T, char16_t> && !std::is_same_v<T, char32_t>) {
        return 0x100 + sizeof(T) * 4 + (std::is_signed_v<T> ? 1 : 0) + (std::is_same_v<T, char> ? 2 : 0);
    } else if constexpr (std::is_same_v<T, float> || std::is_same_v<T, double>) {
        return 0x200 + sizeof(T);
    }
    return 0;
}
} // namespace detail

// Specialize for a reviewed pointer-free wire record. Change the ID when its schema changes.
template <class T>
struct LayoutTraits {
    static constexpr uint64_t id = detail::builtinWireId<T>();
};
template <>
struct LayoutTraits<Bool8> {
    static constexpr uint64_t id = 0x301;
};
template <>
struct LayoutTraits<std::byte> {
    static constexpr uint64_t id = 0x302;
};
template <size_t N>
struct LayoutTraits<InlineString<N>> {
    static constexpr uint64_t id = detail::mixType(0x401, N);
};
template <class T, size_t N>
struct LayoutTraits<InlineVector<T, N>> {
    static constexpr uint64_t id =
        LayoutTraits<T>::id ? detail::mixType(detail::mixType(0x402, LayoutTraits<T>::id), N) : 0;
};
template <class T>
struct LayoutTraits<InlineOptional<T>> {
    static constexpr uint64_t id = LayoutTraits<T>::id ? detail::mixType(0x403, LayoutTraits<T>::id) : 0;
};
template <class T, size_t N>
struct LayoutTraits<std::array<T, N>> {
    static constexpr uint64_t id =
        LayoutTraits<T>::id ? detail::mixType(detail::mixType(0x404, LayoutTraits<T>::id), N) : 0;
};

namespace detail {
template <class T>
constexpr bool isWireType =
    LayoutTraits<T>::id != 0 && !std::is_pointer_v<T> && !std::is_member_pointer_v<T> && !std::is_same_v<T, bool> &&
    std::is_same_v<T, std::remove_cv_t<T>> && std::is_standard_layout_v<T> && std::is_trivially_copyable_v<T> &&
    std::is_nothrow_default_constructible_v<T>;
enum class ElementInitialization {
    Value,
    Uninitialized
};
template <class T>
void initializePayload(void* address, size_t count) noexcept {
    // CWG 2382 applies retroactively. The global non-allocating placement form adds no cookie.
    if (count)
        ::new (address) T[count]{};
}
template <class T>
void initializeElements(void* address, size_t count, ElementInitialization mode) noexcept {
    if constexpr (std::is_trivially_default_constructible_v<T>) {
        if (mode == ElementInitialization::Uninitialized) {
            if (count)
                ::new (address) T[count];
            return;
        }
    }
    initializePayload<T>(address, count);
}
} // namespace detail
template <class T>
struct Fixed {
    static_assert(detail::isWireType<T>, "Fixed requires a registered pointer-free wire type");
    using ValueType = T;
};
template <class T>
struct Slice {
    static_assert(detail::isWireType<T>, "Slice requires a registered pointer-free wire type");
    using ElementType = T;
};
template <class Header, class Element>
struct Framed {
    static_assert(detail::isWireType<Header> && detail::isWireType<Element>,
                  "Framed requires registered pointer-free wire types");
    using HeaderType = Header;
    using ElementType = Element;
};

template <class H, class E>
class FramedView {
   public:
    FramedView(H& header, gsl::span<E> elements) noexcept : header_(&header), elements_(elements) {
    }
    FramedView(const FramedView&) noexcept = default;
    FramedView(FramedView&&) noexcept = default;
    FramedView& operator=(const FramedView&) = delete;
    FramedView& operator=(FramedView&&) = delete;
    H& header() const noexcept {
        return *header_;
    }
    gsl::span<E> elements() const noexcept {
        return elements_;
    }

   private:
    H* header_;
    gsl::span<E> elements_;
};

template <class H, class E>
class ConstFramedView {
   public:
    ConstFramedView(const H& header, gsl::span<const E> elements) noexcept : header_(&header), elements_(elements) {
    }
    const H& header() const noexcept {
        return *header_;
    }
    gsl::span<const E> elements() const noexcept {
        return elements_;
    }

   private:
    const H* header_;
    gsl::span<const E> elements_;
};

namespace detail {
template <class P>
struct PayloadTraits;
template <class T>
struct PayloadTraits<Fixed<T>> {
    using ConstView = typename Fixed<T>::ValueType;
    using MutableView = T;
    static constexpr bool dynamic = false;
    static constexpr bool supportsUninitialized = false;
    static spi::LayoutSpec layout(uint64_t) noexcept {
        return {sizeof(T), alignof(T), 0, 1, 0, LayoutTraits<T>::id, 0};
    }
    template <class S>
    static const T& read(S& storage) noexcept {
        return *static_cast<const T*>(storage.headerPtr());
    }
    template <class S>
    static T& write(S& storage) noexcept {
        return *static_cast<T*>(storage.headerPtr());
    }
    template <class S>
    static void initialize(S& s, ElementInitialization = ElementInitialization::Value) noexcept {
        initializePayload<T>(s.headerPtr(), 1);
    }
};
template <class T>
struct PayloadTraits<Slice<T>> {
    using Element = typename Slice<T>::ElementType;
    using ConstView = gsl::span<const Element>;
    using MutableView = gsl::span<Element>;
    static constexpr bool dynamic = true;
    static constexpr bool supportsUninitialized = std::is_trivially_default_constructible_v<T>;
    static spi::LayoutSpec layout(uint64_t max) noexcept {
        return {0, 1, sizeof(T), alignof(T), max, 0, LayoutTraits<T>::id};
    }
    template <class S>
    static ConstView read(S& s) noexcept {
        return {static_cast<const T*>(s.elementsPtr()), s.elementCount()};
    }
    template <class S>
    static MutableView write(S& s) noexcept {
        return {static_cast<T*>(s.elementsPtr()), s.elementCount()};
    }
    template <class S>
    static void initialize(S& s, ElementInitialization mode = ElementInitialization::Value) noexcept {
        initializeElements<T>(s.elementsPtr(), s.elementCount(), mode);
    }
};
template <class H, class E>
struct PayloadTraits<Framed<H, E>> {
    using ConstView = ConstFramedView<typename Framed<H, E>::HeaderType, typename Framed<H, E>::ElementType>;
    using MutableView = FramedView<H, E>;
    static constexpr bool dynamic = true;
    static constexpr bool supportsUninitialized = std::is_trivially_default_constructible_v<E>;
    static spi::LayoutSpec layout(uint64_t max) noexcept {
        return {sizeof(H), alignof(H), sizeof(E), alignof(E), max, LayoutTraits<H>::id, LayoutTraits<E>::id};
    }
    template <class S>
    static ConstView read(S& s) noexcept {
        return {*static_cast<const H*>(s.headerPtr()), {static_cast<const E*>(s.elementsPtr()), s.elementCount()}};
    }
    template <class S>
    static MutableView write(S& s) noexcept {
        return {*static_cast<H*>(s.headerPtr()), {static_cast<E*>(s.elementsPtr()), s.elementCount()}};
    }
    template <class S>
    static void initialize(S& s, ElementInitialization mode = ElementInitialization::Value) noexcept {
        initializePayload<H>(s.headerPtr(), 1);
        initializeElements<E>(s.elementsPtr(), s.elementCount(), mode);
    }
};
} // namespace detail
} // namespace rosa::direct
