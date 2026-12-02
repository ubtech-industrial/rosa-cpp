#pragma once

#include <stdint.h>

#include <cstring>
#include <string>
#include <tl/optional.hpp>
#include <vector>

#include "rosa/direct/Values.h"

// Conversions between the public std values and the fixed-size wire values,
// shared by the device wires. Writing returns false when a value exceeds its
// capacity; reading returns false for a length, flag or optional byte that is
// not well formed.
namespace rosa::hardware::direct::detail::wire {

using ::rosa::direct::InplaceOptional;
using ::rosa::direct::InplaceString;
using ::rosa::direct::InplaceVector;

template <size_t N>
bool assign(InplaceString<N>& wire, const std::string& value) noexcept {
    return wire.assign(value);
}
template <size_t N>
bool assign(InplaceOptional<InplaceString<N>>& wire, const ::tl::optional<std::string>& value) {
    if (!value) {
        wire.reset();
        return true;
    }
    InplaceString<N> text;
    if (!text.assign(*value))
        return false;
    wire = text;
    return true;
}
template <size_t N>
bool assign(InplaceVector<double, N>& wire, const std::vector<double>& values) noexcept {
    wire.clear();
    for (double value : values)
        if (!wire.push_back(value))
            return false;
    return true;
}
inline uint8_t flag(bool value) noexcept {
    return value ? 1 : 0;
}
inline InplaceOptional<uint8_t> flag(const ::tl::optional<bool>& value) noexcept {
    return value ? InplaceOptional<uint8_t>(flag(*value)) : InplaceOptional<uint8_t>{};
}

template <size_t N>
bool read(const InplaceString<N>& wire, std::string& value, bool required) {
    if (!wire.valid() || (required && wire.empty()))
        return false;
    value.assign(wire.view());
    return true;
}
template <size_t N>
bool read(const InplaceOptional<InplaceString<N>>& wire, ::tl::optional<std::string>& value) {
    if (!wire.valid())
        return false;
    if (!wire) {
        value = ::tl::nullopt;
        return true;
    }
    if (!wire->valid())
        return false;
    value = std::string(wire->view());
    return true;
}
template <size_t N>
bool read(const InplaceVector<double, N>& wire, std::vector<double>& values) {
    if (!wire.valid())
        return false;
    values.assign(wire.begin(), wire.end());
    return true;
}
inline bool read(uint8_t wire, bool& value) noexcept {
    if (wire > 1)
        return false;
    value = wire == 1;
    return true;
}
inline bool read(const InplaceOptional<uint8_t>& wire, ::tl::optional<bool>& value) noexcept {
    if (!wire.valid() || (wire && *wire > 1))
        return false;
    value = wire ? ::tl::optional<bool>(*wire == 1) : ::tl::nullopt;
    return true;
}
template <class T>
bool read(const InplaceOptional<T>& wire, ::tl::optional<T>& value) {
    if (!wire.valid())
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
