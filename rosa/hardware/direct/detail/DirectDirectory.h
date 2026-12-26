#pragma once

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <set>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

#include "rosa/direct/Domain.h"
#include "rosa/hardware/direct/detail/DirectRuntime.h"

namespace rosa::hardware::direct::detail {

// Presence directory for rosa::hardware::direct device discovery (Camera, IMU,
// Lidar2D, and probe tools) without modifying rosa::direct.
//
// - For the default process-wide posix_shm domain: stores lock-held presence
//   files under /tmp/rosa-hw-direct-<uid>/default/. Each live host holds an
//   exclusive BSD flock() on its entry; the kernel releases the lock
//   immediately on process crash (including SIGKILL), and readers prune stale
//   entries atomically.
// - For test-scoped override domains (ScopedDirectDomain): tracks entries in
//   an in-process registry keyed by Domain* so inproc and isolated posix_shm
//   test scopes never collide.
class DirectDirectoryRegistration final {
   public:
    DirectDirectoryRegistration() noexcept = default;
    DirectDirectoryRegistration(const DirectDirectoryRegistration&) = delete;
    DirectDirectoryRegistration& operator=(const DirectDirectoryRegistration&) = delete;
    DirectDirectoryRegistration(DirectDirectoryRegistration&& other) noexcept
        : domain_(std::exchange(other.domain_, nullptr)),
          name_(std::move(other.name_)),
          fd_(std::exchange(other.fd_, -1)),
          path_(std::move(other.path_)) {
    }
    DirectDirectoryRegistration& operator=(DirectDirectoryRegistration&& other) noexcept {
        if (this != &other) {
            release();
            domain_ = std::exchange(other.domain_, nullptr);
            name_ = std::move(other.name_);
            fd_ = std::exchange(other.fd_, -1);
            path_ = std::move(other.path_);
        }
        return *this;
    }
    ~DirectDirectoryRegistration() noexcept {
        release();
    }

    void release() noexcept;

   private:
    friend class DirectDirectory;
    DirectDirectoryRegistration(const ::rosa::direct::Domain* domain, std::string name) noexcept
        : domain_(domain), name_(std::move(name)) {
    }
    DirectDirectoryRegistration(int fd, std::string path) noexcept : fd_(fd), path_(std::move(path)) {
    }

    const ::rosa::direct::Domain* domain_{nullptr};
    std::string name_;
    int fd_{-1};
    std::string path_;
};

class DirectDirectory final {
   public:
    static DirectDirectoryRegistration announce(const ::rosa::direct::Domain& domain, std::string_view channelName) {
        if (!isDefaultDirectDomain(&domain)) {
            auto& reg = inProcRegistry();
            std::lock_guard<std::mutex> lock(reg.mutex);
            reg.entries[&domain].insert(std::string(channelName));
            return DirectDirectoryRegistration(&domain, std::string(channelName));
        }

        const std::string dir = directoryPath();
        if (!ensureDirectory(dir)) {
            return {};
        }
        const std::string path = dir + "/" + encodeName(channelName);
        for (int attempt = 0; attempt < 4; ++attempt) {
            int fd = ::open(path.c_str(), O_CREAT | O_RDWR | O_CLOEXEC, 0600);
            if (fd < 0) {
                return {};
            }
            if (::flock(fd, LOCK_EX | LOCK_NB) != 0) {
                ::close(fd);
                return {};
            }
            struct stat fdStat{};
            struct stat pathStat{};
            if (::fstat(fd, &fdStat) == 0 && ::stat(path.c_str(), &pathStat) == 0 && fdStat.st_ino == pathStat.st_ino &&
                fdStat.st_dev == pathStat.st_dev) {
                return DirectDirectoryRegistration(fd, path);
            }
            ::close(fd);
        }
        return {};
    }

    static std::vector<std::string> list(const ::rosa::direct::Domain& domain, std::string_view prefix) {
        std::vector<std::string> result;
        if (!isDefaultDirectDomain(&domain)) {
            auto& reg = inProcRegistry();
            std::lock_guard<std::mutex> lock(reg.mutex);
            auto it = reg.entries.find(&domain);
            if (it != reg.entries.end()) {
                for (const auto& name : it->second) {
                    if (name.size() >= prefix.size() && name.compare(0, prefix.size(), prefix) == 0) {
                        result.push_back(name);
                    }
                }
            }
            std::sort(result.begin(), result.end());
            result.erase(std::unique(result.begin(), result.end()), result.end());
            return result;
        }

        const std::string dir = directoryPath();
        DIR* handle = ::opendir(dir.c_str());
        if (!handle) {
            return result;
        }
        while (struct dirent* entry = ::readdir(handle)) {
            if (entry->d_name[0] == '.') {
                continue;
            }
            const std::string encoded(entry->d_name);
            std::string decoded;
            if (!decodeName(encoded, decoded)) {
                continue;
            }
            if (decoded.size() < prefix.size() || decoded.compare(0, prefix.size(), prefix) != 0) {
                continue;
            }
            const std::string path = dir + "/" + encoded;
            int fd = ::open(path.c_str(), O_RDONLY | O_CLOEXEC);
            if (fd < 0) {
                continue;
            }
            if (::flock(fd, LOCK_EX | LOCK_NB) != 0) {
                if (errno == EWOULDBLOCK || errno == EAGAIN) {
                    result.push_back(std::move(decoded));
                }
                ::close(fd);
                continue;
            }
            // Acquired lock: owner process is gone. Remove stale file safely if inode still matches.
            struct stat fdStat{};
            struct stat pathStat{};
            if (::fstat(fd, &fdStat) == 0 && ::stat(path.c_str(), &pathStat) == 0 && fdStat.st_ino == pathStat.st_ino &&
                fdStat.st_dev == pathStat.st_dev) {
                ::unlink(path.c_str());
            }
            ::close(fd);
        }
        ::closedir(handle);
        std::sort(result.begin(), result.end());
        result.erase(std::unique(result.begin(), result.end()), result.end());
        return result;
    }

   private:
    friend class DirectDirectoryRegistration;

    struct InProcRegistry {
        std::mutex mutex;
        std::unordered_map<const ::rosa::direct::Domain*, std::multiset<std::string>> entries;
    };

    static InProcRegistry& inProcRegistry() {
        static auto* registry = new InProcRegistry();
        return *registry;
    }

    static std::string directoryPath() {
        return "/tmp/rosa-hw-direct-" + std::to_string(static_cast<unsigned long>(::getuid())) + "/default";
    }

    static bool ensureDirectory(const std::string& path) {
        const std::string root = "/tmp/rosa-hw-direct-" + std::to_string(static_cast<unsigned long>(::getuid()));
        if (::mkdir(root.c_str(), 0700) != 0 && errno != EEXIST) {
            return false;
        }
        if (::mkdir(path.c_str(), 0700) != 0 && errno != EEXIST) {
            return false;
        }
        return true;
    }

    static std::string encodeName(std::string_view name) {
        static constexpr char kHex[] = "0123456789ABCDEF";
        std::string out;
        out.reserve(name.size() + 16);
        for (unsigned char c : name) {
            if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-' || c == '_' ||
                c == '.') {
                out.push_back(static_cast<char>(c));
            } else {
                out.push_back('%');
                out.push_back(kHex[(c >> 4) & 0x0F]);
                out.push_back(kHex[c & 0x0F]);
            }
        }
        return out;
    }

    static bool decodeHex(char c, unsigned char& value) noexcept {
        if (c >= '0' && c <= '9') {
            value = static_cast<unsigned char>(c - '0');
            return true;
        }
        if (c >= 'A' && c <= 'F') {
            value = static_cast<unsigned char>(10 + (c - 'A'));
            return true;
        }
        if (c >= 'a' && c <= 'f') {
            value = static_cast<unsigned char>(10 + (c - 'a'));
            return true;
        }
        return false;
    }

    static bool decodeName(std::string_view encoded, std::string& out) {
        out.clear();
        out.reserve(encoded.size());
        for (size_t i = 0; i < encoded.size(); ++i) {
            if (encoded[i] == '%') {
                if (i + 2 >= encoded.size()) {
                    return false;
                }
                unsigned char hi = 0;
                unsigned char lo = 0;
                if (!decodeHex(encoded[i + 1], hi) || !decodeHex(encoded[i + 2], lo)) {
                    return false;
                }
                out.push_back(static_cast<char>((hi << 4) | lo));
                i += 2;
            } else {
                out.push_back(encoded[i]);
            }
        }
        return true;
    }
};

inline void DirectDirectoryRegistration::release() noexcept {
    if (domain_ != nullptr) {
        auto& reg = DirectDirectory::inProcRegistry();
        std::lock_guard<std::mutex> lock(reg.mutex);
        auto it = reg.entries.find(domain_);
        if (it != reg.entries.end()) {
            auto entryIt = it->second.find(name_);
            if (entryIt != it->second.end()) {
                it->second.erase(entryIt);
            }
            if (it->second.empty()) {
                reg.entries.erase(it);
            }
        }
        domain_ = nullptr;
        name_.clear();
    }
    if (fd_ >= 0) {
        if (!path_.empty()) {
            struct stat fdStat{};
            struct stat pathStat{};
            if (::fstat(fd_, &fdStat) == 0 && ::stat(path_.c_str(), &pathStat) == 0 &&
                fdStat.st_ino == pathStat.st_ino && fdStat.st_dev == pathStat.st_dev) {
                ::unlink(path_.c_str());
            }
        }
        ::close(fd_);
        fd_ = -1;
        path_.clear();
    }
}

} // namespace rosa::hardware::direct::detail
