#pragma once

#include <stdint.h>

#include <cstring>
#include <string>
#include <tl/optional.hpp>
#include <vector>

#include "rosa/direct/Layout.h"

// Conversions between the public std values and the fixed-size wire values,
// shared by the device wires. Writing returns false when a value exceeds its
// capacity; reading returns false for a length, flag or optional byte that is
// not well formed.
namespace rosa::hardware::direct::detail::wire {

using ::rosa::direct::InlineOptional;
using ::rosa::direct::InlineString;
using ::rosa::direct::InlineVector;

template <size_t N>
bool assign(InlineString<N>& wire, const std::string& value) noexcept {
    return wire.tryAssign(value);
}
template <size_t N>
bool assign(InlineOptional<InlineString<N>>& wire, const ::tl::optional<std::string>& value) {
    if (!value) {
        wire.reset();
        return true;
    }
    InlineString<N> text;
    if (!text.tryAssign(*value))
        return false;
    wire = text;
    return true;
}
template <size_t N>
bool assign(InlineVector<double, N>& wire, const std::vector<double>& values) noexcept {
    wire.clear();
    for (double value : values)
        if (!wire.tryPushBack(value))
            return false;
    return true;
}
inline uint8_t flag(bool value) noexcept {
    return value ? 1 : 0;
}
inline InlineOptional<uint8_t> flag(const ::tl::optional<bool>& value) noexcept {
    return value ? InlineOptional<uint8_t>(flag(*value)) : InlineOptional<uint8_t>{};
}

template <size_t N>
bool read(const InlineString<N>& wire, std::string& value, bool required) {
    if (!wire.isValid() || (required && wire.empty()))
        return false;
    value.assign(wire.view());
    return true;
}
template <size_t N>
bool read(const InlineOptional<InlineString<N>>& wire, ::tl::optional<std::string>& value) {
    if (!wire.isValid())
        return false;
    if (!wire.hasValue()) {
        value = ::tl::nullopt;
        return true;
    }
    if (!wire.value().isValid())
        return false;
    value = std::string(wire.value().view());
    return true;
}
template <size_t N>
bool read(const InlineVector<double, N>& wire, std::vector<double>& values) {
    if (!wire.isValid())
        return false;
    const auto span = wire.view();
    values.assign(span.begin(), span.end());
    return true;
}
inline bool read(uint8_t wire, bool& value) noexcept {
    if (wire > 1)
        return false;
    value = wire == 1;
    return true;
}
inline bool read(const InlineOptional<uint8_t>& wire, ::tl::optional<bool>& value) noexcept {
    if (!wire.isValid() || (wire.hasValue() && wire.value() > 1))
        return false;
    value = wire.hasValue() ? ::tl::optional<bool>(wire.value() == 1) : ::tl::nullopt;
    return true;
}
template <class T>
bool read(const InlineOptional<T>& wire, ::tl::optional<T>& value) {
    if (!wire.isValid())
        return false;
    value = wire.toOptional();
    return true;
}

// Reads a bool's byte without loading it as bool, which a byte other than 0
// or 1 would make undefined.
inline bool validFlag(const bool& value) noexcept {
    unsigned char byte = 0;
    std::memcpy(&byte, &value, sizeof(byte));
    return byte <= 1;
}

} // namespace rosa::hardware::direct::detail::wire

namespace rosa::hardware::direct::detail {

// Known enumerators only, by the generated toString; received values may be anything.
template <class Enum>
bool knownEnumerator(Enum value) noexcept {
    return !toString(value).empty();
}

} // namespace rosa::hardware::direct::detail
