#pragma once

#include <chrono>
#include <functional>
#include <string>

#include "rosa/direct/Error.h"

namespace rosa::direct {
using Clock = std::chrono::steady_clock;
using Duration = Clock::duration;

namespace detail {
struct WaitTokenAccess;
}

class Deadline {
   public:
    static Deadline after(Duration duration) noexcept;
    static Deadline at(Clock::time_point point) noexcept {
        return Deadline(point);
    }
    Clock::time_point timePoint() const noexcept {
        return point_;
    }
    bool isExpired() const noexcept {
        return Clock::now() >= point_;
    }
    Duration remaining() const noexcept;
    bool operator==(Deadline other) const noexcept {
        return point_ == other.point_;
    }
    bool operator!=(Deadline other) const noexcept {
        return point_ != other.point_;
    }
    bool operator<(Deadline other) const noexcept {
        return point_ < other.point_;
    }
    bool operator<=(Deadline other) const noexcept {
        return point_ <= other.point_;
    }
    bool operator>(Deadline other) const noexcept {
        return point_ > other.point_;
    }
    bool operator>=(Deadline other) const noexcept {
        return point_ >= other.point_;
    }

   private:
    explicit Deadline(Clock::time_point point) noexcept : point_(point) {
    }
    Clock::time_point point_;
};

namespace detail {
inline int64_t steadyNanos(Deadline deadline) noexcept {
    return std::chrono::duration_cast<std::chrono::nanoseconds>(deadline.timePoint().time_since_epoch()).count();
}
} // namespace detail

class ChannelName {
   public:
    static constexpr size_t kMaxLength = 192;
    [[nodiscard]] static tl::expected<ChannelName, Error> parse(std::string_view raw);
    std::string_view view() const noexcept {
        return value_;
    }
    bool operator==(const ChannelName& other) const noexcept {
        return value_ == other.value_;
    }
    bool operator!=(const ChannelName& other) const noexcept {
        return !(*this == other);
    }
    bool operator<(const ChannelName& other) const noexcept {
        return value_ < other.value_;
    }

   private:
    explicit ChannelName(std::string value) : value_(std::move(value)) {
    }
    std::string value_;
};

class ScopeName {
   public:
    static constexpr size_t kMaxLength = 192;
    [[nodiscard]] static tl::expected<ScopeName, Error> parse(std::string_view raw);
    [[nodiscard]] static ScopeName defaultScope();
    std::string_view view() const noexcept {
        return value_;
    }
    bool operator==(const ScopeName& other) const noexcept {
        return value_ == other.value_;
    }
    bool operator!=(const ScopeName& other) const noexcept {
        return !(*this == other);
    }
    bool operator<(const ScopeName& other) const noexcept {
        return value_ < other.value_;
    }

   private:
    explicit ScopeName(std::string value) : value_(std::move(value)) {
    }
    std::string value_;
};

class WaitToken {
   public:
    constexpr WaitToken() noexcept = default;
    constexpr bool operator==(WaitToken other) const noexcept {
        return value_ == other.value_;
    }
    constexpr bool operator!=(WaitToken other) const noexcept {
        return !(*this == other);
    }
    constexpr bool operator<(WaitToken other) const noexcept {
        return value_ < other.value_;
    }

   private:
    friend struct detail::WaitTokenAccess;
    friend struct std::hash<WaitToken>;
    explicit constexpr WaitToken(uint64_t value) noexcept : value_(value) {
    }
    constexpr uint64_t raw() const noexcept {
        return value_;
    }
    uint64_t value_{};
};

namespace detail {
struct WaitTokenAccess {
    static constexpr WaitToken fromRaw(uint64_t value) noexcept {
        return WaitToken(value);
    }
    static constexpr uint64_t raw(WaitToken token) noexcept {
        return token.raw();
    }
};
} // namespace detail
} // namespace rosa::direct

namespace std {
template <>
struct hash<rosa::direct::WaitToken> {
    size_t operator()(rosa::direct::WaitToken token) const noexcept {
        return std::hash<uint64_t>{}(token.value_);
    }
};
} // namespace std
