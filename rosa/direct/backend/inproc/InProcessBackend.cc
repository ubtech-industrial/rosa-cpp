#include <sys/eventfd.h>
#include <unistd.h>

#include <cerrno>
#include <vector>

#include "rosa/direct/Transport.h"
#include "rosa/direct/backend/Region.h"

namespace rosa::direct::backend {
namespace {
class LocalWake final : public WakeSource {
    class Driver final : public WaitDriver {
       public:
        Driver(LocalWake& wake, Fd fd) : wake_(wake), fd_(std::move(fd)) {
        }
        ~Driver() override {
            std::lock_guard lock(wake_.mutex_);
            auto it = std::find(wake_.drivers_.begin(), wake_.drivers_.end(), this);
            if (it != wake_.drivers_.end())
                wake_.drivers_.erase(it);
        }
        void arm() noexcept override {
            std::lock_guard lock(wake_.mutex_);
            armed_ = true;
        }
        void disarm() noexcept override {
            std::lock_guard lock(wake_.mutex_);
            armed_ = false;
        }
        int nativeFd() const noexcept override {
            return fd_.get();
        }
        tl::expected<void, Error> drain() override {
            uint64_t value;
            const auto consumed = ::read(fd_.get(), &value, sizeof(value));
            static_cast<void>(consumed);
            return {};
        }
        tl::expected<void, Error> wait(Deadline deadline) override {
            auto result = waitForFd(nativeFd(), deadline);
            if (!result)
                return tl::make_unexpected(result.error());
            return *result ? drain() : tl::expected<void, Error>{};
        }

       private:
        friend class LocalWake;
        LocalWake& wake_;
        Fd fd_;
        bool armed_{};
    };

   public:
    void notify() noexcept override {
        std::lock_guard lock(mutex_);
        for (const auto* driver : drivers_) {
            if (driver->armed_) {
                uint64_t one = 1;
                ssize_t written;
                do {
                    written = ::write(driver->nativeFd(), &one, sizeof(one));
                } while (written < 0 && errno == EINTR);
            }
        }
    }
    tl::expected<std::unique_ptr<WaitDriver>, Error> createWaiter() override {
        Fd fd(eventfd(0, EFD_CLOEXEC | EFD_NONBLOCK));
        if (!fd)
            return detail::fail(ErrorReason::kCapacityExceeded, errno, "create local eventfd");
        auto driver = std::make_unique<Driver>(*this, std::move(fd));
        {
            std::lock_guard lock(mutex_);
            drivers_.push_back(driver.get());
        }
        return driver;
    }

   private:
    std::mutex mutex_;
    std::vector<Driver*> drivers_;
};

tl::expected<std::shared_ptr<WakeSource>, Error> localWake(const std::string&) {
    return std::make_shared<LocalWake>();
}
} // namespace
} // namespace rosa::direct::backend
namespace rosa::direct::inproc {
Transport makeTransport() {
    return spi::makeTransport(
        backend::makeBackend("inproc", {}, backend::localWake, backend::TransportMode::InProcess));
}
} // namespace rosa::direct::inproc
