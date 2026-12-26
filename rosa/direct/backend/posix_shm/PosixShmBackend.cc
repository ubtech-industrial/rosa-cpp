#include <fcntl.h>
#include <sys/file.h>
#include <sys/mman.h>
#include <sys/random.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <unistd.h>

#include <cerrno>
#include <cstdio>
#include <cstring>
#include <thread>

#include "rosa/direct/Transport.h"
#include "rosa/direct/backend/Region.h"

namespace rosa::direct::backend {
namespace {
constexpr uint64_t armedBit = uint64_t{1} << 63;
constexpr uint64_t hubVersion = 0x524f5341574b4503ULL;
struct Hub {
    uint64_t magic{};
    std::array<std::atomic<uint64_t>, 128> slots{};
    std::array<std::atomic<uint64_t>, 2> armed{};
    void markArmed(size_t index) noexcept {
        armed[index / 64].fetch_or(uint64_t{1} << (index % 64), std::memory_order_seq_cst);
    }
    void clearArmed(size_t index) noexcept {
        armed[index / 64].fetch_and(~(uint64_t{1} << (index % 64)), std::memory_order_seq_cst);
    }
};
static_assert(std::atomic<uint64_t>::is_always_lock_free);
int changeLock(int fd, int operation) noexcept {
    int status;
    do {
        status = flock(fd, operation);
    } while (status < 0 && errno == EINTR);
    return status;
}
bool isNamed(int fd, const std::string& name) noexcept {
    Fd current(shm_open(name.c_str(), O_RDWR | O_CLOEXEC, 0600));
    struct stat a{}, b{};
    return current && fstat(fd, &a) == 0 && fstat(current.get(), &b) == 0 && a.st_dev == b.st_dev &&
           a.st_ino == b.st_ino;
}
struct Address {
    sockaddr_un value{};
    socklen_t length{};
    Address(const std::string& directory, uint64_t id) noexcept {
        value.sun_family = AF_UNIX;
        const auto size = std::snprintf(value.sun_path, sizeof(value.sun_path), "%s/%016llx", directory.c_str(),
                                        static_cast<unsigned long long>(id & ~armedBit));
        Expects(size > 0 && static_cast<size_t>(size) < sizeof(value.sun_path));
        length = offsetof(sockaddr_un, sun_path) + size + 1;
    }
};

class PosixWake final : public WakeSource {
    class Driver final : public WaitDriver {
       public:
        Driver(PosixWake& owner, Fd fd, size_t index, uint64_t id)
            : owner_(owner), fd_(std::move(fd)), index_(index), id_(id), pid_(getpid()) {
        }
        ~Driver() override {
            if (getpid() == pid_) {
                owner_.hub_->clearArmed(index_);
                owner_.hub_->slots[index_].store(0, std::memory_order_release);
                unlink(Address(owner_.directory_, id_).value.sun_path);
            }
        }
        void arm() noexcept override {
            owner_.hub_->slots[index_].store(id_ | armedBit, std::memory_order_release);
            // The waiter rechecks channel state after publishing the summary bit.
            owner_.hub_->markArmed(index_);
        }
        void disarm() noexcept override {
            owner_.hub_->clearArmed(index_);
            owner_.hub_->slots[index_].store(id_, std::memory_order_release);
        }
        int nativeFd() const noexcept override {
            return fd_.get();
        }
        tl::expected<void, Error> drain() override {
            char byte;
            for (;;) {
                const auto received = recv(fd_.get(), &byte, 1, MSG_DONTWAIT);
                if (received > 0)
                    continue;
                if (received < 0 && errno == EINTR)
                    continue;
                break;
            }
            return {};
        }
        tl::expected<void, Error> wait(Deadline deadline) override {
            auto ready = waitForFd(nativeFd(), deadline);
            if (!ready)
                return tl::make_unexpected(ready.error());
            return *ready ? drain() : tl::expected<void, Error>{};
        }

       private:
        PosixWake& owner_;
        Fd fd_;
        size_t index_;
        uint64_t id_;
        pid_t pid_;
    };

   public:
    ~PosixWake() override {
        if (getpid() == creator_) {
            changeLock(file_.get(), LOCK_UN);
            if (!changeLock(file_.get(), LOCK_EX | LOCK_NB) && isNamed(file_.get(), name_)) {
                for (auto& slot : hub_->slots) {
                    const auto id = slot.load(std::memory_order_relaxed);
                    if (id)
                        unlink(Address(directory_, id).value.sun_path);
                }
                shm_unlink(name_.c_str());
            }
        }
        munmap(hub_, sizeof(Hub));
    }
    static tl::expected<std::shared_ptr<WakeSource>, Error> create(const std::string& key) {
        const auto name = "/rd-wake-" + key;
        const auto uid = geteuid();
        const auto directory = "/tmp/rosa-direct-" + std::to_string(uid);
        if (mkdir(directory.c_str(), 0700) != 0 && errno != EEXIST)
            return detail::fail(ErrorReason::kBackendFailure, errno, "create private notification directory");
        struct stat permissions{};
        if (lstat(directory.c_str(), &permissions) != 0 || !S_ISDIR(permissions.st_mode) || permissions.st_uid != uid ||
            (permissions.st_mode & 0777) != 0700)
            return detail::fail(ErrorReason::kBackendFailure, "notification directory must be owned and mode 0700");
        for (unsigned attempt = 0; attempt < 128; ++attempt) {
            Fd fd(shm_open(name.c_str(), O_RDWR | O_CREAT | O_CLOEXEC, 0600));
            if (!fd || changeLock(fd.get(), LOCK_SH) != 0)
                return detail::fail(ErrorReason::kBackendFailure, errno, "open notification hub");
            if (!isNamed(fd.get(), name))
                continue;
            struct stat info{};
            if (fstat(fd.get(), &info) != 0)
                return detail::fail(ErrorReason::kBackendFailure, errno, "stat notification hub");
            if (info.st_size != 0 && info.st_size != sizeof(Hub))
                return detail::fail(ErrorReason::kLayoutMismatch, "notification hub size");

            auto mapHub = [&]() -> Hub* {
                auto* bytes = mmap(nullptr, sizeof(Hub), PROT_READ | PROT_WRITE, MAP_SHARED, fd.get(), 0);
                return bytes == MAP_FAILED ? nullptr : static_cast<Hub*>(bytes);
            };
            Hub* hub = nullptr;
            if (info.st_size) {
                hub = mapHub();
                if (!hub)
                    return detail::fail(ErrorReason::kBackendFailure, errno, "map notification hub");
            }
            if (!hub || hub->magic == 0) {
                changeLock(fd.get(), LOCK_UN);
                if (changeLock(fd.get(), LOCK_EX | LOCK_NB) != 0) {
                    if (hub)
                        munmap(hub, sizeof(Hub));
                    std::this_thread::yield();
                    continue;
                }
                if (!isNamed(fd.get(), name)) {
                    if (hub)
                        munmap(hub, sizeof(Hub));
                    continue;
                }
                if (!hub) {
                    const auto allocated = posix_fallocate(fd.get(), 0, sizeof(Hub));
                    if (allocated) {
                        shm_unlink(name.c_str());
                        return detail::fail(ErrorReason::kCapacityExceeded, allocated, "reserve notification hub");
                    }
                    hub = mapHub();
                    if (!hub)
                        return detail::fail(ErrorReason::kBackendFailure, errno, "map notification hub");
                }
                if (!hub->magic) {
                    ::new (hub) Hub{};
                    hub->magic = hubVersion;
                }
                changeLock(fd.get(), LOCK_SH);
                if (!isNamed(fd.get(), name)) {
                    munmap(hub, sizeof(Hub));
                    continue;
                }
            }
            if (hub->magic != hubVersion) {
                munmap(hub, sizeof(Hub));
                return detail::fail(ErrorReason::kLayoutMismatch, "notification hub version");
            }
            Fd sender(socket(AF_UNIX, SOCK_DGRAM | SOCK_NONBLOCK | SOCK_CLOEXEC, 0));
            if (!sender) {
                munmap(hub, sizeof(Hub));
                return detail::fail(ErrorReason::kBackendFailure, errno, "create notification sender");
            }
            return std::shared_ptr<WakeSource>(new PosixWake(hub, std::move(fd), std::move(sender), name, directory));
        }
        return detail::fail(ErrorReason::kBackendFailure, "notification hub raced with removal");
    }
    void notify() noexcept override {
        for (size_t word = 0; word < hub_->armed.size(); ++word) {
            auto armed = hub_->armed[word].load(std::memory_order_seq_cst);
            while (armed) {
                const size_t bit = __builtin_ctzll(armed);
                armed &= armed - 1;
                auto& slot = hub_->slots[word * 64 + bit];
                const auto id = slot.load(std::memory_order_acquire);
                if (id & armedBit)
                    signal(slot, id);
            }
        }
    }
    tl::expected<std::unique_ptr<WaitDriver>, Error> createWaiter() override {
        Fd receiver(socket(AF_UNIX, SOCK_DGRAM | SOCK_NONBLOCK | SOCK_CLOEXEC, 0));
        if (!receiver)
            return detail::fail(ErrorReason::kBackendFailure, errno, "create notification listener");
        uint64_t id{};
        if (getrandom(&id, sizeof(id), 0) != sizeof(id))
            return detail::fail(ErrorReason::kBackendFailure, errno, "allocate notification address");
        id &= ~armedBit;
        if (!id)
            id = 1;
        Address address(directory_, id);
        if (bind(receiver.get(), reinterpret_cast<const sockaddr*>(&address.value), address.length) != 0)
            return detail::fail(ErrorReason::kBackendFailure, errno, "bind notification listener");
        for (unsigned attempt = 0; attempt < 2; ++attempt) {
            for (size_t i = 0; i < hub_->slots.size(); ++i) {
                uint64_t expected{};
                if (!hub_->slots[i].compare_exchange_strong(expected, id))
                    continue;
                // A dead generation can leave a stale bit. Only a slot owner
                // may clear it; a notifier could race with a new owner arming.
                hub_->clearArmed(i);
                try {
                    return std::make_unique<Driver>(*this, std::move(receiver), i, id);
                } catch (const std::bad_alloc&) {
                    hub_->slots[i].store(0, std::memory_order_release);
                    unlink(address.value.sun_path);
                    return detail::fail(ErrorReason::kCapacityExceeded, "allocate notification listener");
                }
            }
            for (auto& slot : hub_->slots) {
                auto registerId = slot.load();
                if (registerId)
                    signal(slot, registerId);
            }
        }
        unlink(address.value.sun_path);
        return detail::fail(ErrorReason::kCapacityExceeded, "notification listeners exhausted");
    }

   private:
    PosixWake(Hub* hub, Fd file, Fd sender, std::string name, std::string directory)
        : hub_(hub),
          file_(std::move(file)),
          sender_(std::move(sender)),
          name_(std::move(name)),
          directory_(std::move(directory)),
          creator_(getpid()) {
    }
    void signal(std::atomic<uint64_t>& slot, uint64_t id) noexcept {
        Address target(directory_, id);
        char byte = 0;
        ssize_t sent;
        do {
            sent = sendto(sender_.get(), &byte, sizeof(byte), MSG_DONTWAIT,
                          reinterpret_cast<const sockaddr*>(&target.value), target.length);
        } while (sent < 0 && errno == EINTR);
        if (sent < 0 && (errno == ENOENT || errno == ECONNREFUSED)) {
            if (slot.compare_exchange_strong(id, 0))
                unlink(target.value.sun_path);
        }
    }
    Hub* hub_;
    Fd file_;
    Fd sender_;
    std::string name_;
    std::string directory_;
    pid_t creator_;
};

} // namespace
} // namespace rosa::direct::backend
namespace rosa::direct::posix_shm {
Transport makeIceoryx2EventsTransport(ScopeName);
Transport makeTransport(ScopeName scope, NotificationMechanism mechanism) {
    if (mechanism == NotificationMechanism::kIceoryx2Event)
        return makeIceoryx2EventsTransport(std::move(scope));
    return spi::makeTransport(backend::makeBackend("posix_shm", std::string(scope.view()), backend::PosixWake::create,
                                                   backend::TransportMode::CrossProcess));
}
} // namespace rosa::direct::posix_shm
