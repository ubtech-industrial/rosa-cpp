#pragma once

#include <stdint.h>

#include <cstddef>

namespace rosa::direct::spi {
struct LayoutSpec {
    size_t headerSize{0};
    size_t headerAlign{1};
    size_t elementSize{0};
    size_t elementAlign{1};
    uint64_t maxElements{0};
    uint64_t headerType{0};
    uint64_t elementType{0};
    bool isDynamic() const noexcept {
        return elementSize != 0;
    }
};
} // namespace rosa::direct::spi
