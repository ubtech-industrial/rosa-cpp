#pragma once

#include <functional>

#include "rosa/direct/Error.h"
#include "rosa/direct/Payload.h"

namespace rosa::direct {
template <class T>
class Untrusted {
    static_assert(detail::isWireType<T> && std::is_nothrow_copy_constructible_v<T>);

   public:
    template <class Validator>
    [[nodiscard]] tl::expected<T, Error> snapshotAndValidate(Validator&& validator) const noexcept {
        const auto value = snapshotUnchecked();
        try {
            if (std::invoke(std::forward<Validator>(validator), value))
                return value;
        } catch (...) {
            return detail::fail(ErrorReason::kCallbackFailed, "snapshot validator threw");
        }
        return detail::fail(ErrorReason::kCorruptedPayload);
    }
    T snapshotUnchecked() const noexcept {
        T snapshot{};
        std::memcpy(&snapshot, raw_.data(), sizeof(T));
        return snapshot;
    }
    void assign(const T& value) noexcept {
        std::memcpy(raw_.data(), &value, sizeof(T));
    }

   private:
    alignas(T) std::array<unsigned char, sizeof(T)> raw_{};
};

template <class T>
struct LayoutTraits<Untrusted<T>> {
    static constexpr uint64_t id = LayoutTraits<T>::id ? detail::mixType(0x405, LayoutTraits<T>::id) : 0;
};
} // namespace rosa::direct
