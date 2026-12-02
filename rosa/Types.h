// ts2x-generated: DO NOT EDIT.
// ts2x Foundation runtime scalar and temporal types, release 0.1.0.
#pragma once

#include <stdint.h>

#include <stdexcept>

namespace rosa {

/** The value used when a Contract operation has no payload. */
struct Empty {};

/** A UTC Gregorian date and time, year 1–9999, with nanosecond precision. */
class DateTime {
   public:
    /** Creates the Unix epoch calendar value. */
    constexpr DateTime() noexcept = default;
    /** Validates UTC components; leap seconds are not supported. */
    constexpr DateTime(int32_t year, uint32_t month, uint32_t day, uint32_t hour = 0, uint32_t minute = 0,
                       uint32_t second = 0, uint32_t nanosecond = 0)
        : year_(year),
          month_(month),
          day_(day),
          hour_(hour),
          minute_(minute),
          second_(second),
          nanosecond_(nanosecond) {
        if (!isValid(year, month, day, hour, minute, second, nanosecond)) {
            throw std::invalid_argument("invalid UTC DateTime components");
        }
    }
    static constexpr bool isValid(int32_t year, uint32_t month, uint32_t day, uint32_t hour, uint32_t minute,
                                  uint32_t second, uint32_t nanosecond) noexcept {
        if (year < 1 || year > 9999 || month < 1 || month > 12 || day < 1 || hour > 23 || minute > 59 || second > 59 ||
            nanosecond > 999999999)
            return false;
        constexpr uint32_t days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
        const bool leap = year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
        return day <= days[month - 1] + (month == 2 && leap ? 1u : 0u);
    }
    constexpr int32_t year() const noexcept {
        return year_;
    }
    constexpr uint32_t month() const noexcept {
        return month_;
    }
    constexpr uint32_t day() const noexcept {
        return day_;
    }
    constexpr uint32_t hour() const noexcept {
        return hour_;
    }
    constexpr uint32_t minute() const noexcept {
        return minute_;
    }
    constexpr uint32_t second() const noexcept {
        return second_;
    }
    constexpr uint32_t nanosecond() const noexcept {
        return nanosecond_;
    }

    friend constexpr bool operator==(const DateTime& left, const DateTime& right) noexcept {
        return left.year_ == right.year_ && left.month_ == right.month_ && left.day_ == right.day_ &&
               left.hour_ == right.hour_ && left.minute_ == right.minute_ && left.second_ == right.second_ &&
               left.nanosecond_ == right.nanosecond_;
    }
    friend constexpr bool operator!=(const DateTime& left, const DateTime& right) noexcept {
        return !(left == right);
    }

   private:
    int32_t year_ = 1970;
    uint32_t month_ = 1;
    uint32_t day_ = 1;
    uint32_t hour_ = 0;
    uint32_t minute_ = 0;
    uint32_t second_ = 0;
    uint32_t nanosecond_ = 0;
};

} // namespace rosa
