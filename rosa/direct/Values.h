#pragma once

#include <stddef.h>
#include <stdint.h>

#include <array>
#include <cstring>
#include <gsl/assert>
#include <gsl/span>
#include <iosfwd>
#include <string_view>
#include <tl/optional.hpp>
#include <type_traits>

namespace rosa::direct {

// Pointer-free value types stored in place, so they can live in transport-owned
// memory. Named after C++26 std::inplace_vector and spelled like std/tl, so
// direct data reads like the RPC contracts.
// Bytes are portable only between peers built from the same schema, endianness
// and ABI. Received values are untrusted: check valid() before trusting sizes.

// The empty state of an InplaceOptional: `target.effort = direct::nullopt;`.
struct nullopt_t {
    explicit constexpr nullopt_t(int) noexcept {
    }
};
inline constexpr nullopt_t nullopt{0};

// A bounded string stored inline. Assigning more than N bytes through the
// operator/constructor is a precondition violation; use assign() to test.
template <size_t N>
class InplaceString {
    static_assert(N > 0 && N <= UINT32_MAX, "invalid string capacity");

   public:
    InplaceString() noexcept = default;
    InplaceString(std::string_view value) noexcept {
        Expects(assign(value));
    }
    InplaceString(const char* value) noexcept : InplaceString(std::string_view(value)) {
    }
    InplaceString& operator=(std::string_view value) noexcept {
        Expects(assign(value));
        return *this;
    }
    InplaceString& operator=(const char* value) noexcept {
        return *this = std::string_view(value);
    }

    // Leaves the current value untouched and returns false when value is too long.
    [[nodiscard]] bool assign(std::string_view value) noexcept {
        if (value.size() > N)
            return false;
        bytes_.fill(0);
        if (!value.empty())
            std::memcpy(bytes_.data(), value.data(), value.size());
        size_ = static_cast<uint32_t>(value.size());
        return true;
    }
    static constexpr size_t capacity() noexcept {
        return N;
    }
    bool valid() const noexcept {
        return size_ <= N;
    }
    // Reads the stored length once, so a peer rewriting it cannot widen a view.
    size_t size() const noexcept {
        const size_t size = size_;
        return size <= N ? size : 0;
    }
    bool empty() const noexcept {
        return size() == 0;
    }
    // Not NUL-terminated when size() == N; use size() or view().
    const char* data() const noexcept {
        return bytes_.data();
    }
    const char* begin() const noexcept {
        return bytes_.data();
    }
    const char* end() const noexcept {
        return bytes_.data() + size();
    }
    std::string_view view() const noexcept {
        return {bytes_.data(), size()};
    }
    operator std::string_view() const noexcept {
        return view();
    }
    friend bool operator==(const InplaceString& left, const InplaceString& right) noexcept {
        return left.view() == right.view();
    }
    friend bool operator!=(const InplaceString& left, const InplaceString& right) noexcept {
        return !(left == right);
    }
    friend bool operator==(const InplaceString& left, std::string_view right) noexcept {
        return left.view() == right;
    }
    friend bool operator!=(const InplaceString& left, std::string_view right) noexcept {
        return !(left == right);
    }
    friend bool operator==(std::string_view left, const InplaceString& right) noexcept {
        return right == left;
    }
    friend bool operator!=(std::string_view left, const InplaceString& right) noexcept {
        return !(right == left);
    }
    friend bool operator==(const InplaceString& left, const char* right) noexcept {
        return left.view() == std::string_view(right);
    }
    friend bool operator!=(const InplaceString& left, const char* right) noexcept {
        return !(left == right);
    }
    friend bool operator==(const char* left, const InplaceString& right) noexcept {
        return right == left;
    }
    friend bool operator!=(const char* left, const InplaceString& right) noexcept {
        return !(right == left);
    }
    template <class CharT, class Traits>
    friend std::basic_ostream<CharT, Traits>& operator<<(std::basic_ostream<CharT, Traits>& out,
                                                         const InplaceString& value) {
        return out << value.view();
    }

   private:
    std::array<char, N> bytes_{};
    uint32_t size_{};
};

// An inline optional for trivial values, spelled like tl::optional. `o = {}`
// and `o = direct::nullopt` clear it; `o = value` sets it.
template <class T>
class InplaceOptional {
    static_assert(std::is_trivially_copyable<T>::value && std::is_trivially_destructible<T>::value,
                  "optional values must be trivial");

   public:
    InplaceOptional() noexcept = default;
    InplaceOptional(nullopt_t) noexcept {
    }
    // Assignment goes through these too, so `o = {}` clears instead of storing T{}.
    InplaceOptional(const T& value) noexcept : value_(value), present_(1) {
    }
    InplaceOptional(const tl::optional<T>& value) noexcept {
        if (value)
            *this = *value;
    }

    bool valid() const noexcept {
        return present_ <= 1;
    }
    bool has_value() const noexcept {
        return present_ == 1;
    }
    explicit operator bool() const noexcept {
        return has_value();
    }
    const T& operator*() const noexcept {
        Expects(has_value());
        return value_;
    }
    T& operator*() noexcept {
        Expects(has_value());
        return value_;
    }
    const T* operator->() const noexcept {
        Expects(has_value());
        return &value_;
    }
    T* operator->() noexcept {
        Expects(has_value());
        return &value_;
    }
    // Same as operator*: an empty optional is a precondition violation, not an exception.
    const T& value() const noexcept {
        return **this;
    }
    T& value() noexcept {
        return **this;
    }
    T value_or(const T& fallback) const noexcept {
        return has_value() ? value_ : fallback;
    }
    tl::optional<T> toOptional() const {
        return has_value() ? tl::optional<T>(value_) : tl::nullopt;
    }
    void reset() noexcept {
        value_ = T{};
        present_ = 0;
    }

    friend bool operator==(const InplaceOptional& value, nullopt_t) noexcept {
        return !value.has_value();
    }
    friend bool operator==(nullopt_t, const InplaceOptional& value) noexcept {
        return !value.has_value();
    }
    friend bool operator!=(const InplaceOptional& value, nullopt_t) noexcept {
        return value.has_value();
    }
    friend bool operator!=(nullopt_t, const InplaceOptional& value) noexcept {
        return value.has_value();
    }
    // Prints the value, or "nullopt" when empty.
    template <class CharT, class Traits>
    friend std::basic_ostream<CharT, Traits>& operator<<(std::basic_ostream<CharT, Traits>& out,
                                                         const InplaceOptional& value) {
        if (value.has_value())
            return out << *value;
        return out << "nullopt";
    }

   private:
    T value_{};
    uint8_t present_{};
};

// A bounded vector stored inline, spelled like std::vector.
template <class T, size_t N>
class InplaceVector {
    static_assert(N > 0 && N <= UINT32_MAX, "invalid array capacity");
    static_assert(std::is_trivially_copyable<T>::value && std::is_trivially_destructible<T>::value,
                  "array elements must be trivial");

   public:
    static constexpr size_t capacity() noexcept {
        return N;
    }
    bool valid() const noexcept {
        return size_ <= N;
    }
    // Reads the stored length once, so a peer rewriting it cannot widen a view.
    size_t size() const noexcept {
        const size_t size = size_;
        return size <= N ? size : 0;
    }
    bool empty() const noexcept {
        return size() == 0;
    }
    // Returns false and leaves the array unchanged when full.
    [[nodiscard]] bool push_back(const T& value) noexcept {
        const size_t size = this->size();
        if (size >= N)
            return false;
        values_[size] = value;
        size_ = static_cast<uint32_t>(size + 1);
        return true;
    }
    // Growing value-initializes the new elements; returns false above capacity.
    [[nodiscard]] bool resize(size_t size) noexcept {
        if (size > N)
            return false;
        for (size_t index = this->size(); index < size; ++index)
            values_[index] = T{};
        size_ = static_cast<uint32_t>(size);
        return true;
    }
    void clear() noexcept {
        size_ = 0;
    }
    T& operator[](size_t index) noexcept {
        Expects(index < size());
        return values_[index];
    }
    const T& operator[](size_t index) const noexcept {
        Expects(index < size());
        return values_[index];
    }
    T* data() noexcept {
        return values_.data();
    }
    const T* data() const noexcept {
        return values_.data();
    }
    T* begin() noexcept {
        return values_.data();
    }
    T* end() noexcept {
        return values_.data() + size();
    }
    const T* begin() const noexcept {
        return values_.data();
    }
    const T* end() const noexcept {
        return values_.data() + size();
    }
    gsl::span<T> view() noexcept {
        return {values_.data(), size()};
    }
    gsl::span<const T> view() const noexcept {
        return {values_.data(), size()};
    }

   private:
    std::array<T, N> values_{};
    uint32_t size_{};
};

} // namespace rosa::direct
