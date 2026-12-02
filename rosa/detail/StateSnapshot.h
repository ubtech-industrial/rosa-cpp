// ts2x-generated: DO NOT EDIT.
// Immutable snapshots share their payload across caches and subscribers.
#pragma once
#include <rosa/detail/Reactive.h>

#include <memory>
#include <stdexcept>
#include <tl/optional.hpp>
#include <utility>
#include <variant>
namespace rosa {
namespace detail {
template <typename Value, typename Issue = NoIssue>
class StateSnapshot;
template <typename Value>
class StateSnapshot<Value, NoIssue> {
   public:
    using ValueHandle = std::shared_ptr<const Value>;
    /** Creates a current observation from a copied or moved value. */
    static StateSnapshot current(Value value) {
        return current(std::make_shared<const Value>(std::move(value)));
    }
    /** Creates a current observation; rejects a null value handle. */
    static StateSnapshot current(ValueHandle value) {
        if (!value)
            throw std::invalid_argument("null state value");
        return StateSnapshot(std::move(value));
    }
    constexpr bool isCurrent() const noexcept {
        return true;
    }
    constexpr bool isStale() const noexcept {
        return false;
    }
    constexpr bool isUnavailable() const noexcept {
        return false;
    }
    const Value& current() const noexcept {
        return *value_;
    }
    /** Returns a shared value for current or stale observations, or no value when unavailable. */
    ::tl::optional<ValueHandle> valueHandle() const noexcept {
        return value_;
    }

   private:
    explicit StateSnapshot(ValueHandle value) : value_(std::move(value)) {
    }
    ValueHandle value_;
};
template <typename Value, typename Issue>
class StateSnapshot {
   public:
    using ValueHandle = std::shared_ptr<const Value>;
    struct Stale {
        ValueHandle value;
        Issue issue;
        const Value& last() const {
            return *value;
        }
    };
    struct Unavailable {
        Issue issue;
    };
    /** Creates a current observation from a copied or moved value. */
    static StateSnapshot current(Value value) {
        return current(std::make_shared<const Value>(std::move(value)));
    }
    /** Creates a current observation; rejects a null value handle. */
    static StateSnapshot current(ValueHandle value) {
        if (!value)
            throw std::invalid_argument("null state value");
        return StateSnapshot(std::move(value));
    }
    /** Creates a stale observation with the last value and its issue. */
    static StateSnapshot stale(Value last, Issue issue) {
        return stale(std::make_shared<const Value>(std::move(last)), std::move(issue));
    }
    /** Creates a stale observation; rejects a null last-value handle. */
    static StateSnapshot stale(ValueHandle last, Issue issue) {
        if (!last)
            throw std::invalid_argument("null stale value");
        return StateSnapshot(Stale{std::move(last), std::move(issue)});
    }
    /** Creates an unavailable observation carrying its issue. */
    static StateSnapshot unavailable(Issue issue) {
        return StateSnapshot(Unavailable{std::move(issue)});
    }
    bool isCurrent() const noexcept {
        return std::holds_alternative<ValueHandle>(*data_);
    }
    bool isStale() const noexcept {
        return std::holds_alternative<Stale>(*data_);
    }
    bool isUnavailable() const noexcept {
        return std::holds_alternative<Unavailable>(*data_);
    }
    const Value& current() const {
        return *std::get<ValueHandle>(*data_);
    }
    const Stale& staleValue() const {
        return std::get<Stale>(*data_);
    }
    const Unavailable& unavailableValue() const {
        return std::get<Unavailable>(*data_);
    }
    /** Returns a shared value for current or stale observations, or no value when unavailable. */
    ::tl::optional<ValueHandle> valueHandle() const {
        if (isCurrent())
            return std::get<ValueHandle>(*data_);
        if (isStale())
            return staleValue().value;
        return ::tl::nullopt;
    }

   private:
    using Data = std::variant<ValueHandle, Stale, Unavailable>;
    explicit StateSnapshot(ValueHandle value) : data_(std::make_shared<const Data>(std::move(value))) {
    }
    explicit StateSnapshot(Stale value) : data_(std::make_shared<const Data>(std::move(value))) {
    }
    explicit StateSnapshot(Unavailable value) : data_(std::make_shared<const Data>(std::move(value))) {
    }
    std::shared_ptr<const Data> data_;
};
} // namespace detail
} // namespace rosa
