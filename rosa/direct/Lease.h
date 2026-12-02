#pragma once

#include <gsl/assert>
#include <utility>

#include "rosa/direct/detail/HandleCallbacks.h"

namespace rosa::direct {

namespace detail {
class HandleFactory;
}

// Read-only access to a value that stays in transport-owned memory. Destroying
// the lease returns it. A lease may move across threads and outlive the
// Reader and service it came from; views into it stay valid while it lives.
template <class T>
class [[nodiscard]] Lease {
   public:
    Lease() noexcept = default;
    Lease(const Lease&) = delete;
    Lease& operator=(const Lease&) = delete;
    Lease(Lease&& other) noexcept {
        moveFrom(other);
    }
    Lease& operator=(Lease&& other) noexcept {
        if (this != &other) {
            reset();
            moveFrom(other);
        }
        return *this;
    }
    ~Lease() {
        reset();
    }

    explicit operator bool() const noexcept {
        return data_ != nullptr;
    }
    const T* get() const noexcept {
        return data_;
    }
    const T& operator*() const noexcept {
        Expects(data_ != nullptr);
        return *data_;
    }
    const T* operator->() const noexcept {
        Expects(data_ != nullptr);
        return data_;
    }
    // Returns the value early; the lease becomes empty.
    void reset() noexcept {
        auto release = std::exchange(release_, nullptr);
        auto context = std::exchange(context_, nullptr);
        auto data = std::exchange(data_, nullptr);
        if (release != nullptr)
            release(context, data);
    }

   private:
    friend class detail::HandleFactory;

    Lease(const T* data, void* context, detail::LeaseRelease<T> release) noexcept
        : data_(data), context_(context), release_(release) {
        Expects(data != nullptr && release != nullptr);
    }
    void moveFrom(Lease& other) noexcept {
        data_ = std::exchange(other.data_, nullptr);
        context_ = std::exchange(other.context_, nullptr);
        release_ = std::exchange(other.release_, nullptr);
    }

    const T* data_{nullptr};
    void* context_{nullptr};
    detail::LeaseRelease<T> release_{nullptr};
};

} // namespace rosa::direct
