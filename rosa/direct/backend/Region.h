#pragma once

#include <stddef.h>
#include <sys/types.h>

#include <array>
#include <atomic>
#include <cstring>
#include <gsl/assert>
#include <mutex>

#include "rosa/direct/backend/Backend.h"

namespace rosa::direct::backend {
inline constexpr size_t maxPeers = 64;
inline constexpr size_t maxSubscribers = 32;
inline constexpr size_t maxQueue = 64;
inline constexpr size_t maxHistory = 64;
inline constexpr size_t maxTopicSlots = 2048;
inline constexpr size_t maxCalls = 256;
inline constexpr size_t maxClients = 64;
inline constexpr uint16_t emptySlot = UINT16_MAX;
inline constexpr std::chrono::milliseconds maintenanceInterval{50};

struct Ring {
    uint16_t head{};
    uint16_t count{};
    std::array<uint16_t, maxQueue> entries{};
    void push(uint16_t slot, size_t capacity) noexcept;
    uint16_t pop(size_t capacity) noexcept;
    uint16_t latest(size_t capacity) const noexcept;
};
struct Peer {
    pid_t pid{};
    uint64_t birth{};
};
struct Grant {
    detail::Identity identity{};
    uint64_t authority{};
    int64_t expires{INT64_MAX};
    bool history{};
    bool sinceAdmission{};
    bool revoked{};
    tl::expected<void, Error> renewFrom(const Grant& other, uint64_t current) noexcept {
        if (!current || !valid(current) || !other.valid(current))
            return detail::fail(ErrorReason::kAuthorizationRevoked);
        if (identity.authenticated != other.identity.authenticated || identity.subject != other.identity.subject ||
            identity.pid != other.identity.pid || history != other.history || sinceAdmission != other.sinceAdmission)
            return detail::fail(ErrorReason::kPermissionDenied, "changed admission requires reopening");
        expires = other.expires;
        return {};
    }
    bool valid(uint64_t source) const noexcept {
        return !revoked && authority == source &&
               (!authority || detail::steadyNanos(Deadline::at(Clock::now())) < expires);
    }
};
struct Reader {
    Grant grant{};
    uint64_t admittedAfter{};
    uint16_t peer{};
    uint16_t borrowed{};
    bool open{};
    uint64_t dropped{};
    uint64_t skipped{};
    Ring queue{};
    std::array<uint16_t, maxQueue> leases{};
};
// Written while exclusively loaned. Once published these facts have exactly
// the lifetime of the payload and need no second copy in the transaction log.
struct Publication {
    detail::Identity source{};
    uint64_t sequence{};
};
struct Frame {
    uint32_t count{};
    uint16_t references{};
    bool writing{};
};
struct TopicState {
    uint64_t authority{};
    uint64_t sequence{};
    uint16_t publisher{};
    bool publisherOpen{};
    bool publisherRevoked{};
    uint32_t loans{};
    Ring history{};
    std::array<Reader, maxSubscribers> readers{};
    std::array<Frame, maxTopicSlots> frames{};
};
struct RpcClient {
    Grant grant{};
    uint16_t peer{};
    bool open{};
};
enum class Phase : uint8_t {
    free,
    writing,
    queued,
    active,
    replied,
    failed,
    taken
};
struct Call {
    Grant caller{};
    bool rejected{};
    Phase phase{};
    uint16_t client{};
    uint16_t serverPeer{};
    bool clientRef{};
    bool responseRef{};
    bool responseWriting{};
    uint32_t requestCount{};
    uint32_t responseCount{};
    uint64_t sequence{};
    int64_t deadline{};
    Error error{ErrorReason::kUnknown};
};
struct RpcState {
    int64_t serverExpires{INT64_MAX};
    uint64_t authority{};
    uint16_t server{};
    uint64_t sequence{};
    std::array<RpcClient, maxClients> clients{};
    std::array<Call, maxCalls> calls{};
};
template <class State>
struct Snapshot {
    std::array<Peer, maxPeers> peers{};
    State state{};
};
struct Spec {
    spi::LayoutSpec request;
    spi::LayoutSpec response;
    uint32_t readers{};
    uint32_t queue{};
    uint32_t history{};
    uint32_t leases{};
    uint32_t loans{};
    uint32_t clients{};
    uint32_t inFlight{};
    OverflowPolicy overflow{};
    bool rpc{};
    char name[ChannelName::kMaxLength + 1]{};
};
struct Buffer {
    size_t header{};
    size_t elements{};
    size_t stride{};
};
struct Geometry {
    Buffer request;
    Buffer response;
    size_t payloadOffset{};
    size_t slotCount{};
    size_t mapSize{};
    size_t alignment{};
};
template <class T>
struct TypeTag {
    using type = T;
};
struct UndoEntry {
    size_t offset;
    size_t size;
};
enum class ChannelOpen : uint8_t {
    Declare,
    Attach
};
enum class BufferRole : uint8_t {
    Request,
    Response
};
enum class MaintenanceMode : uint8_t {
    Periodic,
    Forced
};
enum class SweepSelf : uint8_t {
    KeepSelf,
    RemoveSelf
};
struct Control {
    uint64_t magic{};
    Spec spec{};
    pthread_mutex_t mutex{};
    std::atomic<unsigned> current{0};
    std::atomic<unsigned> undoCount{0};
    std::atomic<bool> notifyAfterUnlock{false};
    std::array<UndoEntry, 512> undo{};
};
static_assert(std::atomic<unsigned>::is_always_lock_free);

class Fd {
   public:
    explicit Fd(int value = -1) noexcept : value_(value) {
    }
    Fd(const Fd&) = delete;
    Fd& operator=(const Fd&) = delete;
    Fd(Fd&& other) noexcept : value_(std::exchange(other.value_, -1)) {
    }
    Fd& operator=(Fd&& other) noexcept;
    ~Fd();
    int get() const noexcept {
        return value_;
    }
    explicit operator bool() const noexcept {
        return value_ >= 0;
    }

   private:
    int value_;
};

struct ChannelResources;
class Region {
   public:
    Region(const Region&) = delete;
    Region& operator=(const Region&) = delete;
    ~Region();
    static tl::expected<std::shared_ptr<Region>, Error> open(const std::string& key, const Spec& spec,
                                                             TransportMode mode,
                                                             ChannelOpen openMode = ChannelOpen::Declare);

    std::shared_ptr<ChannelResources> resources;
    const Spec& spec() const noexcept {
        return control_->spec;
    }
    bool matches(const Spec& other, ChannelOpen mode) const noexcept;
    static tl::expected<Geometry, Error> geometry(const Spec& spec);
    size_t slots() const noexcept {
        return geometry_.slotCount;
    }
    uint16_t peer() const noexcept {
        return peer_;
    }
    bool isIpc() const noexcept {
        return bool(fd_);
    }
    unsigned char* data(uint16_t slot, BufferRole role = BufferRole::Request) const noexcept;
    Publication* publication(uint16_t slot) const noexcept {
        Expects(!spec().rpc && slot < slots());
        auto* bytes = reinterpret_cast<unsigned char*>(control_) + sizeof(Control) + 2 * sizeof(Snapshot<TopicState>);
        return reinterpret_cast<Publication*>(bytes + sizeof(Publication) * slot);
    }
    const Buffer& buffer(BufferRole role = BufferRole::Request) const noexcept;
    bool validCount(size_t count, BufferRole role = BufferRole::Request) const noexcept;
    bool maintain(MaintenanceMode mode = MaintenanceMode::Periodic) noexcept;
    void lock() noexcept;
    bool try_lock() noexcept;
    bool try_lock_until(Deadline deadline) noexcept;
    void unlock() noexcept;

    template <class State>
    Snapshot<State>& snapshot(unsigned index) noexcept {
        auto* base = reinterpret_cast<unsigned char*>(control_) + sizeof(Control);
        return *(reinterpret_cast<Snapshot<State>*>(base) + index);
    }
    template <class State>
    void copySnapshot(unsigned destination, unsigned source) noexcept {
        auto& to = snapshot<State>(destination);
        const auto& from = snapshot<State>(source);
        to.peers = from.peers;
        to.state.authority = from.state.authority;
        to.state.sequence = from.state.sequence;
        if constexpr (std::is_same_v<State, TopicState>) {
            to.state.publisher = from.state.publisher;
            to.state.publisherRevoked = from.state.publisherRevoked;
            to.state.publisherOpen = from.state.publisherOpen;
            to.state.loans = from.state.loans;
            to.state.history = from.state.history;
            std::copy_n(from.state.readers.begin(), spec().readers, to.state.readers.begin());
            std::copy_n(from.state.frames.begin(), slots(), to.state.frames.begin());
        } else {
            to.state.serverExpires = from.state.serverExpires;
            to.state.server = from.state.server;
            std::copy_n(from.state.clients.begin(), spec().clients, to.state.clients.begin());
            std::copy_n(from.state.calls.begin(), slots(), to.state.calls.begin());
        }
    }
    unsigned current() const noexcept {
        return control_->current.load(std::memory_order_acquire);
    }
    void remember(unsigned index, size_t offset, size_t bytes) noexcept;
    void clearUndo() noexcept {
        control_->undoCount.store(0, std::memory_order_seq_cst);
    }
    void commit(unsigned index) noexcept {
        control_->current.store(index, std::memory_order_release);
    }

   private:
    Region(Control* control, Geometry geometry, Fd fd, std::string key)
        : control_(control), geometry_(geometry), fd_(std::move(fd)), key_(std::move(key)) {
    }
    bool registerPeer() noexcept;
    unsigned char* snapshotBytes(unsigned index) noexcept;
    void rollback() noexcept;
    template <class State>
    void removePeer(Snapshot<State>& snapshot, uint16_t peer) noexcept;
    template <class State>
    bool sweep(SweepSelf selfMode, MaintenanceMode mode = MaintenanceMode::Forced) noexcept;
    Control* control_;
    Geometry geometry_;
    Fd fd_;
    std::string key_;
    uint16_t peer_{};
    pid_t creatorPid_{};
    std::atomic<int64_t> nextMaintenance_{0};
};

template <class State>
class Transaction {
   public:
    explicit Transaction(Region& region) noexcept : region_(region), lock_(region), index_(region.current()) {
    }
    Transaction(Region& region, std::try_to_lock_t) noexcept : region_(region), lock_(region, std::defer_lock) {
        if (region_.isIpc()) {
            if (!lock_.try_lock())
                return;
        } else {
            lock_.lock();
        }
        index_ = region_.current();
    }
    Transaction(Region& region, Deadline deadline) noexcept : region_(region), lock_(region, std::defer_lock) {
        if (region_.isIpc()) {
            if (!region_.try_lock_until(deadline))
                return;
            lock_ = std::unique_lock<Region>(region_, std::adopt_lock);
        } else {
            lock_.lock();
        }
        index_ = region_.current();
    }
    explicit operator bool() const noexcept {
        return lock_.owns_lock();
    }
    State& edit() noexcept {
        if (!region_.isIpc())
            return region_.snapshot<State>(index_).state;
        Expects(!journal_);
        if (!dirty_) {
            region_.copySnapshot<State>(1 - index_, index_);
            dirty_ = true;
        }
        return region_.snapshot<State>(1 - index_).state;
    }
    const State& read() noexcept {
        return region_.snapshot<State>(dirty_ ? 1 - index_ : index_).state;
    }
    template <class T>
    T& modify(const T& field) noexcept {
        return modifyRange(field, 0, sizeof(T));
    }
    // Taking or returning a lease changes the reader counters, FIFO and one
    // lease slot. Admission and all later slots stay untouched. Keep this a
    // single undo record so the publication barrier still covers every edit.
    Reader& modifyLease(const Reader& reader, size_t slot) noexcept {
        static_assert(std::is_standard_layout_v<Reader>);
        Expects(slot < reader.leases.size());
        return modifyRange(reader, offsetof(Reader, peer),
                           offsetof(Reader, leases) + (slot + 1) * sizeof(reader.leases[0]));
    }
    Ring& modifyRing(const Ring& ring, size_t capacity) noexcept {
        static_assert(std::is_standard_layout_v<Ring>);
        Expects(capacity && capacity <= ring.entries.size());
        return modifyRange(ring, 0, offsetof(Ring, entries) + capacity * sizeof(ring.entries[0]));
    }
    ~Transaction() {
        if (dirty_)
            region_.commit(1 - index_);
        if (journal_)
            region_.clearUndo();
    }

   private:
    template <class T>
    T& modifyRange(const T& field, size_t begin, size_t end) noexcept {
        static_assert(std::is_trivially_copyable_v<T>);
        if (region_.isIpc() && !dirty_) {
            auto active = reinterpret_cast<uintptr_t>(&region_.snapshot<State>(index_));
            auto fieldAddress = reinterpret_cast<uintptr_t>(&field);
            Expects(fieldAddress >= active && fieldAddress - active <= sizeof(Snapshot<State>) - sizeof(T));
            Expects(begin < end && end <= sizeof(T));
            region_.remember(index_, fieldAddress - active + begin, end - begin);
            journal_ = true;
        }
        return const_cast<T&>(field);
    }
    Region& region_;
    std::unique_lock<Region> lock_;
    unsigned index_{};
    bool dirty_{};
    bool journal_{};
};

void dropFrame(TopicState& state, uint16_t slot) noexcept;
void closeReader(TopicState& state, Reader& reader, size_t capacity) noexcept;
void releaseCall(RpcState& state, Call& call) noexcept;
void failCall(Call& call, Error error) noexcept;
Deadline callDeadline(const Call& call) noexcept;
} // namespace rosa::direct::backend
