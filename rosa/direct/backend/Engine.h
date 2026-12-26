#pragma once

#include <functional>
#include <new>
#include <string>
#include <vector>

#include "rosa/direct/backend/Region.h"

namespace rosa::direct::backend {
class Arena {
    static constexpr size_t blockSize = 320;
    struct alignas(std::max_align_t) Block {
        unsigned char bytes[blockSize];
    };

   public:
    explicit Arena(size_t count) : blocks_(count), available_(count), size_(count) {
        for (size_t i = 0; i < count; ++i)
            available_[i] = i;
    }
    void* acquire(size_t bytes, size_t alignment) {
        if (bytes <= blockSize && alignment <= alignof(Block)) {
            std::lock_guard lock(mutex_);
            if (size_)
                return blocks_[available_[--size_]].bytes;
        }
        return ::operator new(bytes, std::align_val_t(alignment));
    }
    void release(void* pointer, size_t alignment) noexcept {
        const auto address = reinterpret_cast<uintptr_t>(pointer);
        const auto start = reinterpret_cast<uintptr_t>(blocks_.data());
        if (address >= start && address - start < sizeof(Block) * blocks_.size()) {
            std::lock_guard lock(mutex_);
            available_[size_++] = (address - start) / sizeof(Block);
        } else {
            ::operator delete(pointer, std::align_val_t(alignment));
        }
    }
    template <class T>
    class Allocator {
       public:
        using value_type = T;
        explicit Allocator(std::shared_ptr<Arena> arena) noexcept : arena_(std::move(arena)) {
        }
        template <class U>
        Allocator(const Allocator<U>& other) noexcept : arena_(other.arena_) {
        }
        T* allocate(size_t count) {
            if (count > SIZE_MAX / sizeof(T))
                throw std::bad_alloc();
            return static_cast<T*>(arena_->acquire(count * sizeof(T), alignof(T)));
        }
        void deallocate(T* pointer, size_t) noexcept {
            arena_->release(pointer, alignof(T));
        }
        template <class U>
        bool operator==(const Allocator<U>& other) const noexcept {
            return arena_ == other.arena_;
        }
        template <class>
        friend class Allocator;

       private:
        std::shared_ptr<Arena> arena_;
    };

   private:
    std::vector<Block> blocks_;
    std::vector<size_t> available_;
    size_t size_;
    std::mutex mutex_;
};

struct ChannelResources {
    ChannelResources(std::shared_ptr<WakeSource> signal, size_t handles)
        : wake(std::move(signal)), arena(std::make_shared<Arena>(handles)) {
    }

    template <class T, class... Args>
    std::shared_ptr<T> allocate(Args&&... args) noexcept {
        try {
            return std::allocate_shared<T>(Arena::Allocator<T>(arena), std::forward<Args>(args)...);
        } catch (const std::bad_alloc&) {
            return {};
        }
    }
    tl::expected<std::unique_ptr<WaitDriver>, Error> takeWaiter() {
        {
            std::lock_guard lock(waitersMutex_);
            if (waiterCount_)
                return std::move(waiters_[--waiterCount_]);
        }
        return wake->createWaiter();
    }
    void returnWaiter(std::unique_ptr<WaitDriver> waiter) noexcept {
        if (!waiter)
            return;
        waiter->disarm();
        std::lock_guard lock(waitersMutex_);
        if (waiterCount_ < waiters_.size())
            waiters_[waiterCount_++] = std::move(waiter);
    }
    std::shared_ptr<WakeSource> wake;
    std::shared_ptr<Arena> arena;

   private:
    std::mutex waitersMutex_;
    std::array<std::unique_ptr<WaitDriver>, 16> waiters_{};
    size_t waiterCount_{};
};

struct Runtime {
    Runtime(std::string key, TransportMode transportMode) : key(std::move(key)), mode(transportMode) {
    }
    bool isIpc() const noexcept {
        return mode == TransportMode::CrossProcess;
    }
    DomainOptions defaults;
    std::string key;
    TransportMode mode;
    std::atomic<bool> closed{false};
};

class Channel {
   public:
    Channel(std::shared_ptr<Runtime> runtime, std::shared_ptr<Region> region) noexcept
        : runtime_(std::move(runtime)), region_(std::move(region)) {
    }
    const void* identity() const noexcept {
        return runtime_.get();
    }
    bool isClosed() const noexcept {
        return runtime_->closed.load(std::memory_order_acquire);
    }
    void maintain() noexcept {
        region_->maintain();
    }
    void notify() const noexcept {
        region_->resources->wake->notify();
    }
    const std::shared_ptr<WakeSource>& wakeSource() const noexcept {
        return region_->resources->wake;
    }
    template <class Take>
    static auto until(const Channel& channel, Take&& take, Deadline deadline)
        -> tl::expected<typename std::invoke_result_t<Take, Deadline>::value_type::value_type, Error> {
        struct BorrowedWaiter {
            ChannelResources& resources;
            std::unique_ptr<WaitDriver> value;
            ~BorrowedWaiter() {
                resources.returnWaiter(std::move(value));
            }
        } driver{*channel.region_->resources, {}};
        for (;;) {
            auto sample = take(deadline);
            if (!sample)
                return tl::make_unexpected(sample.error());
            if (*sample)
                return std::move(**sample);
            if (deadline.isExpired())
                return detail::fail(ErrorReason::kTimeout);
            // Scan peers only on an empty channel. A successful wake should
            // deliver the sample before any /proc I/O. A sweep can itself
            // complete a pending RPC, so probe again before sleeping.
            if (channel.region_->maintain())
                continue;
            if (!driver.value) {
                auto made = channel.region_->resources->takeWaiter();
                if (!made)
                    return tl::make_unexpected(made.error());
                driver.value = std::move(*made);
                driver.value->arm();
                continue;
            }
            const auto poll = Deadline::after(maintenanceInterval);
            auto next =
                channel.runtime_->isIpc() ? std::min(deadline.timePoint(), poll.timePoint()) : deadline.timePoint();
            auto ready = driver.value->wait(Deadline::at(next));
            if (!ready)
                return tl::make_unexpected(ready.error());
        }
    }

   protected:
    std::shared_ptr<Runtime> runtime_;
    std::shared_ptr<Region> region_;
};

class BufferAccess {
   public:
    BufferAccess(std::shared_ptr<Region> region, uint16_t slot, uint32_t count,
                 BufferRole role = BufferRole::Request) noexcept
        : region_(std::move(region)), slot_(slot), count_(count), role_(role) {
    }
    void* header() const noexcept {
        return region_->data(slot_, role_) + region_->buffer(role_).header;
    }
    void* elements() const noexcept {
        return region_->data(slot_, role_) + region_->buffer(role_).elements;
    }
    size_t count() const noexcept {
        return count_;
    }

   protected:
    std::shared_ptr<Region> region_;
    uint16_t slot_;
    uint32_t count_;
    BufferRole role_;
};
class SampleAccess : public spi::LeaseStorage, protected BufferAccess {
   public:
    using BufferAccess::BufferAccess;
    const void* headerPtr() const noexcept final {
        return header();
    }
    const void* elementsPtr() const noexcept final {
        return elements();
    }
    size_t elementCount() const noexcept final {
        return count();
    }
};

template <class Interface>
class LoanAccess : public Interface, protected BufferAccess {
   public:
    using BufferAccess::BufferAccess;
    void* headerPtr() noexcept final {
        return header();
    }
    void* elementsPtr() noexcept final {
        return elements();
    }
    size_t elementCount() const noexcept final {
        return count();
    }
};

tl::expected<std::shared_ptr<spi::PublisherBackend>, Error> makePublisher(std::shared_ptr<Runtime>,
                                                                          std::shared_ptr<Region>, const TopicOptions&);
tl::expected<std::shared_ptr<spi::SubscriberBackend>, Error> makeSubscriber(std::shared_ptr<Runtime>,
                                                                            std::shared_ptr<Region>,
                                                                            const SubscriberOptions&);
tl::expected<std::shared_ptr<spi::ClientBackend>, Error> makeClient(std::shared_ptr<Runtime>, std::shared_ptr<Region>,
                                                                    const ClientOptions&);
tl::expected<std::shared_ptr<spi::ServerBackend>, Error> makeServer(std::shared_ptr<Runtime>, std::shared_ptr<Region>,
                                                                    const RpcOptions&);
} // namespace rosa::direct::backend
