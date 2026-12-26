#include <fcntl.h>
#include <sys/file.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

#include <algorithm>
#include <cerrno>
#include <charconv>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <limits>
#include <thread>

#include "rosa/direct/backend/Engine.h"

namespace rosa::direct::backend {
namespace {
constexpr uint64_t regionVersion = 0x524f534144495208ULL;
static_assert(sizeof(Control) % alignof(Snapshot<TopicState>) == 0);
static_assert(sizeof(Control) % alignof(Snapshot<RpcState>) == 0);

bool sameSchema(const spi::LayoutSpec& a, const spi::LayoutSpec& b) {
    return a.headerSize == b.headerSize && a.headerAlign == b.headerAlign && a.elementSize == b.elementSize &&
           a.elementAlign == b.elementAlign && a.headerType == b.headerType && a.elementType == b.elementType;
}
bool sameSpec(const Spec& a, const Spec& b, ChannelOpen mode) {
    if (a.rpc != b.rpc || !sameSchema(a.request, b.request) || !sameSchema(a.response, b.response) ||
        std::strncmp(a.name, b.name, sizeof(a.name)) != 0)
        return false;
    if (mode == ChannelOpen::Attach)
        return true;
    return a.request.maxElements == b.request.maxElements && a.response.maxElements == b.response.maxElements &&
           a.readers == b.readers && a.queue == b.queue && a.history == b.history && a.leases == b.leases &&
           a.loans == b.loans && a.clients == b.clients && a.inFlight == b.inFlight && a.overflow == b.overflow;
}
bool hasBounds(const Spec& spec) {
    return (!spec.request.isDynamic() || spec.request.maxElements) &&
           (!spec.response.isDynamic() || spec.response.maxElements);
}
size_t aligned(size_t value, size_t alignment) {
    return (value + alignment - 1) & ~(alignment - 1);
}

} // namespace

tl::expected<Geometry, Error> Region::geometry(const Spec& spec) {
    if (!hasBounds(spec))
        return detail::fail(ErrorReason::kInvalidConfiguration, "missing dynamic element bound");
    if ((!spec.rpc &&
         (!spec.readers || spec.readers > maxSubscribers || !spec.queue || spec.queue > maxQueue ||
          spec.history > maxHistory ||
          (spec.overflow != OverflowPolicy::kDropOldest && spec.overflow != OverflowPolicy::kRejectPublish) ||
          !spec.leases || spec.leases > maxQueue || !spec.loans || spec.loans > maxTopicSlots)) ||
        (spec.rpc && (!spec.clients || spec.clients > maxClients || !spec.inFlight || spec.inFlight > maxCalls)))
        return detail::fail(ErrorReason::kCapacityExceeded, "channel options exceed implementation limits");
    constexpr size_t maxBytes = size_t{1} << 32;
    auto valid = [](const spi::LayoutSpec& layout) {
        auto validAlignment = [](size_t n) { return n && !(n & (n - 1)) && n <= 4096; };
        return validAlignment(layout.headerAlign) && validAlignment(layout.elementAlign) &&
               layout.headerSize < maxBytes / 2 && layout.maxElements <= UINT32_MAX &&
               (layout.elementSize == 0 || layout.maxElements <= maxBytes / 2 / layout.elementSize);
    };
    if (!valid(spec.request) || !valid(spec.response))
        return detail::fail(ErrorReason::kCapacityExceeded);
    auto makeBuffer = [](const spi::LayoutSpec& layout, size_t header) {
        const auto elements = aligned(header + layout.headerSize, layout.elementAlign);
        return Buffer{header, elements, elements + layout.elementSize * layout.maxElements};
    };

    Geometry result{};
    result.alignment = std::max({alignof(Control), spec.request.headerAlign, spec.request.elementAlign,
                                 spec.response.headerAlign, spec.response.elementAlign});
    result.request = makeBuffer(spec.request, 0);
    result.response = makeBuffer(spec.response, aligned(result.request.stride, spec.response.headerAlign));
    result.request.stride = aligned(result.response.stride, result.alignment);
    result.response.stride = result.request.stride;
    size_t stateSize = spec.rpc ? sizeof(Snapshot<RpcState>) : sizeof(Snapshot<TopicState>);
    result.slotCount = spec.rpc ? size_t{spec.clients} * spec.inFlight
                                : size_t{spec.readers} * (spec.queue + spec.leases) + spec.loans + spec.history;
    const size_t publications = spec.rpc ? 0 : result.slotCount * sizeof(Publication);
    result.payloadOffset = aligned(sizeof(Control) + 2 * stateSize + publications, result.alignment);
    if (!result.slotCount || result.slotCount > (spec.rpc ? maxCalls : maxTopicSlots) || !result.request.stride ||
        result.request.stride > (maxBytes - result.payloadOffset) / result.slotCount) {
        return detail::fail(ErrorReason::kCapacityExceeded, "channel pool exceeds supported geometry");
    }
    result.mapSize = result.payloadOffset + result.request.stride * result.slotCount;
    return result;
}
namespace {
tl::expected<void, Error> initialize(Control* memory, const Spec& spec, bool ipc) {
    auto* control = ::new (memory) Control{};
    control->spec = spec;
    pthread_mutexattr_t attributes;
    int status = pthread_mutexattr_init(&attributes);
    if (status)
        return detail::fail(ErrorReason::kBackendFailure, status, "pthread_mutexattr_init");
    if (ipc) {
        status = pthread_mutexattr_setpshared(&attributes, PTHREAD_PROCESS_SHARED);
        if (!status)
            status = pthread_mutexattr_setrobust(&attributes, PTHREAD_MUTEX_ROBUST);
    }
    if (!status)
        status = pthread_mutex_init(&control->mutex, &attributes);
    pthread_mutexattr_destroy(&attributes);
    if (status)
        return detail::fail(ErrorReason::kBackendFailure, status, "pthread_mutex_init");
    auto* state = reinterpret_cast<unsigned char*>(control) + sizeof(Control);
    if (spec.rpc) {
        ::new (state) Snapshot<RpcState>{};
        ::new (state + sizeof(Snapshot<RpcState>)) Snapshot<RpcState>{};
    } else {
        ::new (state) Snapshot<TopicState>{};
        ::new (state + sizeof(Snapshot<TopicState>)) Snapshot<TopicState>{};
    }
    control->magic = regionVersion;
    return {};
}
int fileLock(int fd, int operation) noexcept {
    int result;
    do {
        result = flock(fd, operation);
    } while (result < 0 && errno == EINTR);
    return result;
}
bool sameFile(int fd, const char* name) {
    Fd current(shm_open(name, O_RDWR | O_CLOEXEC, 0600));
    struct stat a{}, b{};
    return current && fstat(fd, &a) == 0 && fstat(current.get(), &b) == 0 && a.st_ino == b.st_ino &&
           a.st_dev == b.st_dev;
}
uint64_t birthOf(pid_t pid) noexcept {
    char path[64];
    std::snprintf(path, sizeof(path), "/proc/%d/stat", pid);
    Fd fd(::open(path, O_RDONLY | O_CLOEXEC));
    if (!fd)
        return errno == ENOENT || errno == ESRCH ? 0 : UINT64_MAX;
    char record[4096];
    ssize_t readSize;
    do {
        readSize = ::read(fd.get(), record, sizeof(record) - 1);
    } while (readSize < 0 && errno == EINTR);
    if (readSize <= 0)
        return UINT64_MAX;
    record[readSize] = 0;
    auto* field = std::strrchr(record, ')');
    if (!field || field[1] != ' ' || field[2] == '\0')
        return UINT64_MAX;
    if (field[2] == 'Z' || field[2] == 'X')
        return 0;
    field += 2;
    for (int n = 3; n < 22; ++n) {
        field = std::strchr(field, ' ');
        if (!field)
            return UINT64_MAX;
        ++field;
    }
    uint64_t result{};
    auto parsed = std::from_chars(field, record + readSize, result);
    return parsed.ec == std::errc{} ? result : UINT64_MAX;
}
} // namespace

Fd& Fd::operator=(Fd&& other) noexcept {
    if (this != &other) {
        if (value_ >= 0)
            ::close(value_);
        value_ = std::exchange(other.value_, -1);
    }
    return *this;
}
Fd::~Fd() {
    if (value_ >= 0)
        ::close(value_);
}

void Ring::push(uint16_t slot, size_t capacity) noexcept {
    Expects(count < capacity);
    entries[(head + count) % capacity] = slot;
    ++count;
}
uint16_t Ring::pop(size_t capacity) noexcept {
    Expects(count && capacity);
    auto slot = entries[head];
    head = (head + 1) % capacity;
    --count;
    return slot;
}
uint16_t Ring::latest(size_t capacity) const noexcept {
    Expects(count && capacity);
    return entries[(head + count - 1) % capacity];
}
void dropFrame(TopicState& state, uint16_t slot) noexcept {
    Expects(state.frames[slot].references);
    --state.frames[slot].references;
}
void closeReader(TopicState& state, Reader& reader, size_t capacity) noexcept {
    while (reader.queue.count)
        dropFrame(state, reader.queue.pop(capacity));
    reader.open = false;
    if (!reader.borrowed)
        reader.peer = 0;
}
void releaseCall(RpcState& state, Call& call) noexcept {
    if (call.clientRef || call.serverPeer || call.responseRef || call.responseWriting)
        return;
    auto client = call.client;
    call = {};
    if (!state.clients[client].open) {
        for (const auto& current : state.calls) {
            if (current.phase != Phase::free && current.client == client)
                return;
        }
        state.clients[client] = {};
    }
}
void failCall(Call& call, Error error) noexcept {
    call.error = error;
    call.phase = Phase::failed;
}
Deadline callDeadline(const Call& call) noexcept {
    return Deadline::at(
        Clock::time_point(std::chrono::duration_cast<Duration>(std::chrono::nanoseconds(call.deadline))));
}

tl::expected<std::shared_ptr<Region>, Error> Region::open(const std::string& key, const Spec& spec,
                                                          TransportMode transportMode, ChannelOpen mode) {
    const bool ipc = transportMode == TransportMode::CrossProcess;
    if (mode == ChannelOpen::Declare && !hasBounds(spec))
        return detail::fail(ErrorReason::kInvalidConfiguration, "dynamic channel needs a declared element bound");
    if (!ipc) {
        if (mode == ChannelOpen::Attach)
            return detail::fail(ErrorReason::kPeerUnavailable);
        auto layout = geometry(spec);
        if (!layout)
            return tl::make_unexpected(layout.error());
        void* bytes{};
        int status = posix_memalign(&bytes, layout->alignment, layout->mapSize);
        if (status)
            return detail::fail(ErrorReason::kCapacityExceeded, status, "allocate channel");
        auto* control = static_cast<Control*>(bytes);
        auto initial = initialize(control, spec, false);
        if (!initial) {
            std::free(bytes);
            return tl::make_unexpected(initial.error());
        }
        auto region = std::shared_ptr<Region>(new Region(control, *layout, Fd{}, {}));
        if (!region->registerPeer())
            return detail::fail(ErrorReason::kCapacityExceeded);
        return region;
    }

    for (unsigned attempt = 0; attempt < 8; ++attempt) {
        Fd fd(shm_open(key.c_str(), O_RDWR | O_CLOEXEC | (mode == ChannelOpen::Declare ? O_CREAT : 0), 0600));
        if (!fd && errno == ENOENT)
            return detail::fail(ErrorReason::kPeerUnavailable);
        if (!fd || fileLock(fd.get(), LOCK_EX) < 0)
            return detail::fail(ErrorReason::kBackendFailure, errno, "open channel shared memory");
        if (!sameFile(fd.get(), key.c_str()))
            continue;

        struct stat info{};
        if (fstat(fd.get(), &info) != 0)
            return detail::fail(ErrorReason::kBackendFailure, errno, "stat channel shared memory");

        bool fresh = true;
        bool compatible = true;
        Spec effective = spec;
        if (info.st_size >= static_cast<off_t>(sizeof(Control))) {
            auto* header = mmap(nullptr, sizeof(Control), PROT_READ | PROT_WRITE, MAP_SHARED, fd.get(), 0);
            if (header == MAP_FAILED)
                return detail::fail(ErrorReason::kBackendFailure, errno, "map channel header");
            auto* existing = static_cast<const Control*>(header);
            const auto version = existing->magic;
            fresh = version == 0;
            if (version == regionVersion) {
                compatible = sameSpec(existing->spec, spec, mode);
                effective = existing->spec;
            }
            munmap(header, sizeof(Control));
            if (!fresh && version != regionVersion)
                return detail::fail(ErrorReason::kLayoutMismatch, "channel storage version differs");
        }
        if (fresh && mode == ChannelOpen::Attach)
            return detail::fail(ErrorReason::kPeerUnavailable);
        auto layout = geometry(effective);
        if (!layout) {
            if (fresh)
                shm_unlink(key.c_str());
            return tl::make_unexpected(layout.error());
        }
        if (!fresh && info.st_size != static_cast<off_t>(layout->mapSize))
            return detail::fail(ErrorReason::kLayoutMismatch, "channel mapping size differs");
        if (fresh) {
            int status = posix_fallocate(fd.get(), 0, static_cast<off_t>(layout->mapSize));
            if (!status && ftruncate(fd.get(), static_cast<off_t>(layout->mapSize)) != 0)
                status = errno;
            if (status) {
                shm_unlink(key.c_str());
                char message[128];
                std::snprintf(message, sizeof(message), "reserve %zu shared bytes for %zu slots (stride %zu)",
                              layout->mapSize, layout->slotCount, layout->request.stride);
                return detail::fail(ErrorReason::kCapacityExceeded, status, message);
            }
        }
        auto* bytes = mmap(nullptr, layout->mapSize, PROT_READ | PROT_WRITE, MAP_SHARED, fd.get(), 0);
        if (bytes == MAP_FAILED) {
            if (fresh)
                shm_unlink(key.c_str());
            return detail::fail(ErrorReason::kBackendFailure, errno, "map channel shared memory");
        }
        auto* control = static_cast<Control*>(bytes);
        if (fresh) {
            auto initial = initialize(control, effective, true);
            if (!initial) {
                munmap(bytes, layout->mapSize);
                shm_unlink(key.c_str());
                return tl::make_unexpected(initial.error());
            }
        }
        auto region = std::shared_ptr<Region>(new Region(control, *layout, std::move(fd), key));
        if (!fresh) {
            const bool orphaned = effective.rpc ? region->sweep<RpcState>(SweepSelf::KeepSelf)
                                                : region->sweep<TopicState>(SweepSelf::KeepSelf);
            if (orphaned) {
                if (shm_unlink(key.c_str()) != 0 && errno != ENOENT)
                    return detail::fail(ErrorReason::kBackendFailure, errno, "unlink orphaned channel");
                if (mode == ChannelOpen::Attach)
                    return detail::fail(ErrorReason::kPeerUnavailable);
                continue;
            }
            if (!compatible)
                return detail::fail(ErrorReason::kLayoutMismatch, "channel configuration or schema differs");
        }
        const bool registered = region->registerPeer();
        fileLock(region->fd_.get(), LOCK_UN);
        if (!registered)
            return detail::fail(ErrorReason::kCapacityExceeded, "too many channel participants");
        return region;
    }
    return detail::fail(ErrorReason::kBackendFailure, "channel creation raced with removal");
}

Region::~Region() {
    if (!fd_) {
        pthread_mutex_destroy(&control_->mutex);
        std::free(control_);
        return;
    }
    if (peer_ && getpid() == creatorPid_ && fileLock(fd_.get(), LOCK_EX) == 0) {
        const bool empty =
            spec().rpc ? sweep<RpcState>(SweepSelf::RemoveSelf) : sweep<TopicState>(SweepSelf::RemoveSelf);
        if (empty && sameFile(fd_.get(), key_.c_str()))
            shm_unlink(key_.c_str());
        fileLock(fd_.get(), LOCK_UN);
    }
    munmap(control_, geometry_.mapSize);
}
bool Region::registerPeer() noexcept {
    creatorPid_ = getpid();
    const Peer peer{creatorPid_, fd_ ? birthOf(creatorPid_) : 1};
    auto registerIn = [&](auto state) {
        using State = typename decltype(state)::type;
        std::lock_guard lock(*this);
        const auto index = current();
        const auto& before = snapshot<State>(index);
        for (size_t i = 0; i < before.peers.size(); ++i) {
            if (before.peers[i].pid)
                continue;
            copySnapshot<State>(1 - index, index);
            auto& after = snapshot<State>(1 - index);
            after.peers[i] = peer;
            peer_ = i + 1;
            commit(1 - index);
            return true;
        }
        return false;
    };
    return spec().rpc ? registerIn(TypeTag<RpcState>{}) : registerIn(TypeTag<TopicState>{});
}
bool Region::matches(const Spec& other, ChannelOpen mode) const noexcept {
    return sameSpec(spec(), other, mode);
}
unsigned char* Region::data(uint16_t slot, BufferRole role) const noexcept {
    auto* bytes = reinterpret_cast<unsigned char*>(control_);
    return bytes + geometry_.payloadOffset + slot * buffer(role).stride;
}
const Buffer& Region::buffer(BufferRole role) const noexcept {
    return role == BufferRole::Response ? geometry_.response : geometry_.request;
}
bool Region::validCount(size_t count, BufferRole role) const noexcept {
    const auto& layout = role == BufferRole::Response ? spec().response : spec().request;
    return count <= layout.maxElements;
}
unsigned char* Region::snapshotBytes(unsigned index) noexcept {
    if (spec().rpc)
        return reinterpret_cast<unsigned char*>(&snapshot<RpcState>(index));
    return reinterpret_cast<unsigned char*>(&snapshot<TopicState>(index));
}
void Region::remember(unsigned index, size_t offset, size_t bytes) noexcept {
    const auto count = control_->undoCount.load(std::memory_order_relaxed);
    for (unsigned i = 0; i < count; ++i) {
        const auto& entry = control_->undo[i];
        if (entry.offset == offset && entry.size == bytes)
            return;
        Expects(offset + bytes <= entry.offset || entry.offset + entry.size <= offset);
    }
    Expects(count < control_->undo.size());
    std::memcpy(snapshotBytes(1 - index) + offset, snapshotBytes(index) + offset, bytes);
    control_->undo[count] = {offset, bytes};
    // Publish the undo record before the caller can mutate the active image.
    control_->undoCount.store(count + 1, std::memory_order_seq_cst);
}
void Region::rollback() noexcept {
    const auto count = control_->undoCount.load(std::memory_order_acquire);
    if (!count)
        return;
    const auto index = current();
    const size_t limit = spec().rpc ? sizeof(Snapshot<RpcState>) : sizeof(Snapshot<TopicState>);
    const auto safeCount = std::min<unsigned>(count, static_cast<unsigned>(control_->undo.size()));
    for (unsigned i = 0; i < safeCount; ++i) {
        const auto& entry = control_->undo[i];
        if (entry.offset > limit || entry.size > limit - entry.offset)
            continue;
        std::memcpy(snapshotBytes(index) + entry.offset, snapshotBytes(1 - index) + entry.offset, entry.size);
    }
    clearUndo();
}
void Region::lock() noexcept {
    int status = pthread_mutex_lock(&control_->mutex);
    if (status == EOWNERDEAD) {
        rollback();
        status = pthread_mutex_consistent(&control_->mutex);
    }
    Expects(!status);
}
bool Region::try_lock() noexcept {
    int status = pthread_mutex_trylock(&control_->mutex);
    if (status == EBUSY) {
        // The readiness probe may have just drained the channel's notification.
        // Request a new notification and recheck in case the owner just unlocked.
        control_->notifyAfterUnlock.store(true, std::memory_order_release);
        status = pthread_mutex_trylock(&control_->mutex);
        if (status == EBUSY)
            return false;
    }
    if (status == EOWNERDEAD) {
        rollback();
        status = pthread_mutex_consistent(&control_->mutex);
    }
    Expects(!status);
    return true;
}
bool Region::try_lock_until(Deadline deadline) noexcept {
    if (deadline.timePoint() == Clock::time_point::max()) {
        lock();
        return true;
    }
    if (try_lock())
        return true;
    const auto remaining = std::chrono::duration_cast<std::chrono::nanoseconds>(deadline.remaining());
    if (remaining <= std::chrono::nanoseconds::zero())
        return false;
#if defined(__SANITIZE_THREAD__)
    while (!deadline.isExpired()) {
        const auto step =
            std::min(deadline.remaining(), std::chrono::duration_cast<Duration>(std::chrono::microseconds(500)));
        if (step > Duration::zero())
            std::this_thread::sleep_for(step);
        if (try_lock())
            return true;
    }
    control_->notifyAfterUnlock.store(true, std::memory_order_release);
    return false;
#else
    timespec ts{};
    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) {
        lock();
        return true;
    }
    const int64_t addSec = remaining.count() / 1'000'000'000LL;
    const int64_t addNsec = remaining.count() % 1'000'000'000LL;
    constexpr int64_t maxSeconds = std::numeric_limits<time_t>::max() - 2;
    if (addSec >= maxSeconds - ts.tv_sec) {
        ts.tv_sec = maxSeconds;
        ts.tv_nsec = 0;
    } else {
        ts.tv_sec += addSec;
        ts.tv_nsec += addNsec;
        if (ts.tv_nsec >= 1'000'000'000LL) {
            ++ts.tv_sec;
            ts.tv_nsec -= 1'000'000'000LL;
        }
    }
    int status = pthread_mutex_clocklock(&control_->mutex, CLOCK_MONOTONIC, &ts);
    if (status == ETIMEDOUT) {
        control_->notifyAfterUnlock.store(true, std::memory_order_release);
        return false;
    }
    if (status == EOWNERDEAD) {
        rollback();
        status = pthread_mutex_consistent(&control_->mutex);
    }
    Expects(!status);
    return true;
#endif
}
void Region::unlock() noexcept {
    int status = pthread_mutex_unlock(&control_->mutex);
    Expects(!status);
    if (resources && control_->notifyAfterUnlock.load(std::memory_order_acquire) &&
        control_->notifyAfterUnlock.exchange(false, std::memory_order_acq_rel)) {
        resources->wake->notify();
    }
}
bool Region::maintain(MaintenanceMode mode) noexcept {
    if (!fd_)
        return false;
    const bool forced = mode == MaintenanceMode::Forced;
    const auto now = detail::steadyNanos(Deadline::at(Clock::now()));
    auto next = nextMaintenance_.load(std::memory_order_relaxed);
    if (!forced && now < next)
        return false;
    nextMaintenance_.store(now + std::chrono::duration_cast<std::chrono::nanoseconds>(maintenanceInterval).count(),
                           std::memory_order_relaxed);
    if (spec().rpc)
        sweep<RpcState>(SweepSelf::KeepSelf, mode);
    else
        sweep<TopicState>(SweepSelf::KeepSelf, mode);
    return true;
}

template <class State>
bool Region::sweep(SweepSelf selfMode, MaintenanceMode mode) noexcept {
    const bool removeSelf = selfMode == SweepSelf::RemoveSelf;
    const bool force = mode == MaintenanceMode::Forced;
    std::array<Peer, maxPeers> observed{};
    {
        std::unique_lock lock(*this, std::defer_lock);
        if (force)
            lock.lock();
        else if (!lock.try_lock())
            return false;
        observed = snapshot<State>(current()).peers;
    }
    std::array<bool, maxPeers> remove{};
    bool anyRemoval = false;
    bool anyLive = false;
    for (size_t i = 0; i < observed.size(); ++i) {
        const auto peer = observed[i];
        if (!peer.pid)
            continue;
        const auto id = i + 1;
        if (id == peer_ && removeSelf) {
            remove[i] = true;
            anyRemoval = true;
            continue;
        }
        const uint64_t birth = peer.pid == creatorPid_ ? peer.birth : birthOf(peer.pid);
        if (birth != UINT64_MAX && (birth == 0 || birth != peer.birth)) {
            remove[i] = true;
            anyRemoval = true;
        } else {
            anyLive = true;
        }
    }
    if (!anyRemoval)
        return !anyLive;
    std::unique_lock lock(*this, std::defer_lock);
    if (force)
        lock.lock();
    else if (!lock.try_lock())
        return false;
    const auto index = current();
    const auto& original = snapshot<State>(index);
    auto& edited = snapshot<State>(1 - index);
    bool dirty = false;
    anyLive = false;
    for (size_t i = 0; i < original.peers.size(); ++i) {
        const auto peer = original.peers[i];
        if (!peer.pid)
            continue;
        const auto id = i + 1;
        const bool sameObserved = peer.pid == observed[i].pid && peer.birth == observed[i].birth;
        if (sameObserved && remove[i]) {
            if (!dirty) {
                copySnapshot<State>(1 - index, index);
                dirty = true;
            }
            removePeer(edited, static_cast<uint16_t>(id));
        } else {
            anyLive = true;
        }
    }
    if (dirty) {
        commit(1 - index);
        lock.unlock();
        if (resources)
            resources->wake->notify();
    }
    return !anyLive;
}
template <class State>
void Region::removePeer(Snapshot<State>& edited, uint16_t peer) noexcept {
    edited.peers[peer - 1] = {};
    auto& state = edited.state;
    if constexpr (std::is_same_v<State, TopicState>) {
        if (state.publisher == peer) {
            state.publisher = 0;
            state.publisherOpen = false;
            state.loans = 0;
            for (auto& frame : state.frames) {
                if (frame.writing)
                    frame = {};
            }
        }
        for (auto& reader : state.readers) {
            if (reader.peer != peer)
                continue;
            for (size_t i = 0; i < spec().leases; ++i) {
                if (reader.leases[i] != emptySlot)
                    dropFrame(state, reader.leases[i]);
            }
            reader.borrowed = 0;
            closeReader(state, reader, spec().queue);
        }
    } else {
        const bool serverGone = state.server == peer;
        if (serverGone)
            state.server = 0;
        for (auto& client : state.clients) {
            if (client.peer == peer)
                client.open = false;
        }
        for (auto& call : state.calls) {
            if (call.phase == Phase::free)
                continue;
            if (call.serverPeer == peer) {
                call.serverPeer = 0;
                call.responseWriting = false;
                if (call.phase == Phase::active)
                    failCall(call, Error(ErrorReason::kPeerUnavailable));
            }
            if (serverGone && call.phase == Phase::queued)
                failCall(call, Error(ErrorReason::kPeerUnavailable));
            if (state.clients[call.client].peer == peer) {
                call.clientRef = false;
                call.responseRef = false;
                if (call.phase == Phase::queued || call.phase == Phase::active)
                    failCall(call, Error(ErrorReason::kCanceled));
            }
            releaseCall(state, call);
        }
        for (auto& client : state.clients) {
            if (client.peer != peer)
                continue;
            const auto index = &client - state.clients.data();
            const bool referenced = std::any_of(state.calls.begin(), state.calls.end(), [index](const auto& call) {
                return call.phase != Phase::free && call.client == index;
            });
            if (!referenced)
                client = {};
        }
    }
}
} // namespace rosa::direct::backend
