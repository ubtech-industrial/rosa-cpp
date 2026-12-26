#pragma once

#include <stdint.h>

#include <array>
#include <cstring>
#include <gsl/assert>
#include <gsl/span>
#include <string_view>
#include <tl/optional.hpp>
#include <type_traits>

#include "rosa/direct/Error.h"

namespace rosa::direct {

namespace detail {
template <class T>
inline constexpr bool isSafeInlineElement =
    !std::is_same_v<T, bool> && !std::is_pointer_v<T> && !std::is_member_pointer_v<T> &&
    std::is_same_v<T, std::remove_cv_t<T>> && std::is_standard_layout_v<T> && std::is_trivially_copyable_v<T> &&
    std::is_nothrow_default_constructible_v<T>;
}

class Bool8 {
   public:
    static constexpr Bool8 kFalse() noexcept {
        return Bool8(0);
    }
    static constexpr Bool8 kTrue() noexcept {
        return Bool8(1);
    }
    static constexpr Bool8 fromBool(bool value) noexcept {
        return value ? kTrue() : kFalse();
    }
    constexpr Bool8() noexcept = default;
    constexpr bool isValid() const noexcept {
        return byte_ <= 1;
    }
    tl::optional<bool> tryRead() const noexcept {
        auto byte = byte_;
        if (byte > 1)
            return tl::nullopt;
        return byte == 1;
    }
    bool value() const noexcept {
        auto result = tryRead();
        Expects(result.has_value());
        return *result;
    }

   private:
    explicit constexpr Bool8(uint8_t byte) noexcept : byte_(byte) {
    }
    uint8_t byte_{};
};
static_assert(sizeof(Bool8) == 1 && std::is_trivially_copyable_v<Bool8>);

template <size_t N>
class InlineString {
    static_assert(N > 0 && N <= UINT32_MAX);

   public:
    static constexpr size_t capacity() noexcept {
        return N;
    }
    [[nodiscard]] bool tryAssign(std::string_view value) noexcept {
        if (value.size() > N)
            return false;
        if (!value.empty())
            std::memmove(data_.data(), value.data(), value.size());
        length_ = static_cast<uint32_t>(value.size());
        return true;
    }
    void clear() noexcept {
        length_ = 0;
    }
    bool isValid() const noexcept {
        return length_ <= N;
    }
    size_t size() const noexcept {
        auto length = length_;
        return length <= N ? length : 0;
    }
    bool empty() const noexcept {
        return size() == 0;
    }
    std::string_view view() const noexcept {
        return {data_.data(), size()};
    }
    tl::optional<std::string_view> tryView() const noexcept {
        auto length = length_;
        if (length > N)
            return tl::nullopt;
        return std::string_view{data_.data(), length};
    }
    friend bool operator==(const InlineString& lhs, const InlineString& rhs) noexcept {
        return lhs.isValid() && rhs.isValid() && lhs.view() == rhs.view();
    }
    friend bool operator!=(const InlineString& lhs, const InlineString& rhs) noexcept {
        return !(lhs == rhs);
    }
    friend bool operator==(const InlineString& lhs, std::string_view rhs) noexcept {
        return lhs.isValid() && lhs.view() == rhs;
    }
    friend bool operator==(std::string_view lhs, const InlineString& rhs) noexcept {
        return rhs == lhs;
    }
    friend bool operator!=(const InlineString& lhs, std::string_view rhs) noexcept {
        return !(lhs == rhs);
    }
    friend bool operator!=(std::string_view lhs, const InlineString& rhs) noexcept {
        return !(rhs == lhs);
    }

   private:
    uint32_t length_{};
    std::array<char, N> data_{};
};

template <class T, size_t N>
class InlineVector {
    static_assert(N > 0 && N <= UINT32_MAX);
    static_assert(detail::isSafeInlineElement<T>,
                  "InlineVector requires a standard-layout, pointer-free, non-bool trivial type");

   public:
    static constexpr size_t capacity() noexcept {
        return N;
    }
    [[nodiscard]] bool tryPushBack(const T& value) noexcept {
        auto length = length_;
        if (length >= N)
            return false;
        std::memmove(&data_[length], &value, sizeof(T));
        length_ = length + 1;
        return true;
    }
    [[nodiscard]] bool tryResize(size_t count) noexcept {
        if (count > N || !isValid())
            return false;
        for (size_t i = length_; i < count; ++i) {
            const T initial{};
            std::memcpy(&data_[i], &initial, sizeof(T));
        }
        length_ = static_cast<uint32_t>(count);
        return true;
    }
    void clear() noexcept {
        length_ = 0;
    }
    bool isValid() const noexcept {
        return length_ <= N;
    }
    size_t size() const noexcept {
        auto length = length_;
        return length <= N ? length : 0;
    }
    bool empty() const noexcept {
        return size() == 0;
    }
    gsl::span<T> view() noexcept {
        return {data_.data(), size()};
    }
    gsl::span<const T> view() const noexcept {
        return {data_.data(), size()};
    }
    tl::optional<gsl::span<T>> tryView() noexcept {
        auto length = length_;
        if (length > N)
            return tl::nullopt;
        return gsl::span<T>{data_.data(), length};
    }
    tl::optional<gsl::span<const T>> tryView() const noexcept {
        auto length = length_;
        if (length > N)
            return tl::nullopt;
        return gsl::span<const T>{data_.data(), length};
    }
    T& operator[](size_t index) noexcept {
        return view()[index];
    }
    const T& operator[](size_t index) const noexcept {
        return view()[index];
    }

   private:
    uint32_t length_{};
    std::array<T, N> data_{};
};

struct InlineNulloptTag {
    explicit constexpr InlineNulloptTag(int) noexcept {
    }
};
inline constexpr InlineNulloptTag kInlineNullopt{0};

template <class T>
class InlineOptional {
    static_assert(detail::isSafeInlineElement<T> && std::is_nothrow_copy_constructible_v<T>,
                  "InlineOptional requires a standard-layout, pointer-free, non-bool trivial type");

   public:
    InlineOptional() noexcept = default;
    InlineOptional(InlineNulloptTag) noexcept {
    }
    InlineOptional(const T& value) noexcept : present_(1), value_(value) {
    }
    InlineOptional(const tl::optional<T>& value) noexcept : present_(value ? 1 : 0), value_(value ? *value : T{}) {
    }
    bool isValid() const noexcept {
        return present_ <= 1;
    }
    bool hasValue() const noexcept {
        return present_ == 1;
    }
    void reset() noexcept {
        present_ = 0;
    }
    tl::optional<T> toOptional() const noexcept {
        if (hasValue())
            return value_;
        return tl::nullopt;
    }
    [[nodiscard]] tl::expected<tl::optional<T>, Error> tryRead() const noexcept {
        auto present = present_;
        if (present > 1)
            return detail::fail(ErrorReason::kCorruptedPayload, "corrupted InlineOptional tag");
        if (present == 1)
            return tl::optional<T>(value_);
        return tl::optional<T>(tl::nullopt);
    }
    const T& value() const noexcept {
        Expects(hasValue());
        return value_;
    }
    T& value() noexcept {
        Expects(hasValue());
        return value_;
    }
    T valueOr(const T& fallback) const noexcept {
        return hasValue() ? value_ : fallback;
    }

   private:
    uint8_t present_{};
    T value_{};
};
} // namespace rosa::direct
