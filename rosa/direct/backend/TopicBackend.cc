#include "rosa/direct/backend/Authority.h"

namespace rosa::direct::backend {
namespace {
void returnLoan(Transaction<TopicState>& tx, Frame& frame) noexcept {
    const auto& state = tx.read();
    frame.writing = false;
    if (--tx.modify(state.loans) == 0 && !state.publisherOpen)
        tx.modify(state.publisher) = 0;
}
void dropFrame(Transaction<TopicState>& tx, uint16_t slot) noexcept {
    auto& frame = tx.modify(tx.read().frames[slot]);
    Expects(frame.references);
    --frame.references;
}
class PublishStorage final : public LoanAccess<spi::PublishLoanStorage> {
   public:
    PublishStorage(std::shared_ptr<Runtime> runtime, std::shared_ptr<Region> region, uint16_t slot, size_t count,
                   Grant grant, std::shared_ptr<const AccessPolicy> policy)
        : LoanAccess(std::move(region), slot, count),
          runtime_(std::move(runtime)),
          grant_(grant),
          policy_(std::move(policy)) {
    }
    ~PublishStorage() override {
        discard();
    }
    void discard() noexcept override {
        if (!std::exchange(active_, false))
            return;
        Transaction<TopicState> tx(*region_);
        returnLoan(tx, tx.modify(tx.read().frames[slot_]));
    }
    tl::expected<void, Error> publish(const CredentialsProvider& credentials) noexcept override {
        auto source = grant_.identity;
        if (credentials) {
            if (!policy_) {
                discard();
                return detail::fail(ErrorReason::kUnauthenticated);
            }
            auto result = authenticatePublisher(*runtime_, *region_, *policy_, grant_.authority, credentials);
            if (!result) {
                discard();
                return tl::make_unexpected(result.error());
            }
            source = result->identity;
        } else if (policy_ && !checkAccess(*policy_, {{grant_.identity.pid},
                                                      grant_.identity.principal(),
                                                      region_->spec().name,
                                                      Operation::kPublish})) {
            discard();
            return detail::fail(ErrorReason::kPermissionDenied);
        }
        Expects(std::exchange(active_, false));
        {
            Transaction<TopicState> tx(*region_);
            const auto& state = tx.read();
            auto& frame = tx.modify(state.frames[slot_]);
            returnLoan(tx, frame);
            if (!state.publisherOpen || runtime_->closed.load())
                return detail::fail(ErrorReason::kChannelClosed);

            if (!grant_.valid(state.authority) || state.publisherRevoked)
                return detail::fail(ErrorReason::kAuthorizationRevoked);
            const auto& opts = region_->spec();
            if (opts.overflow == OverflowPolicy::kRejectPublish) {
                for (size_t i = 0; i < opts.readers; ++i) {
                    const auto& reader = state.readers[i];
                    if (reader.open && reader.grant.valid(state.authority) && reader.queue.count == opts.queue)
                        return detail::fail(ErrorReason::kQueueFull);
                }
            }
            const uint64_t sequence = state.authority && opts.history ? ++tx.modify(state.sequence) : 0;
            ::new (region_->publication(slot_)) Publication{source, sequence};
            for (size_t i = 0; i < opts.readers; ++i) {
                const auto& reader = state.readers[i];
                if (!reader.open || !reader.grant.valid(state.authority))
                    continue;
                auto& queue = tx.modifyRing(reader.queue, opts.queue);
                if (queue.count == opts.queue) {
                    ++tx.modify(reader.dropped);
                    dropFrame(tx, queue.pop(opts.queue));
                }
                queue.push(slot_, opts.queue);
                ++frame.references;
            }
            if (opts.history) {
                auto& history = tx.modifyRing(state.history, opts.history);
                if (history.count == opts.history)
                    dropFrame(tx, history.pop(opts.history));
                history.push(slot_, opts.history);
                ++frame.references;
            }
        }
        region_->resources->wake->notify();
        return {};
    }

   private:
    std::shared_ptr<Runtime> runtime_;
    Grant grant_;
    std::shared_ptr<const AccessPolicy> policy_;
    bool active_{true};
};

class PublisherImpl final : public spi::PublisherBackend, public Channel {
   public:
    Authority authority;
    using Channel::Channel;
    void revoke(Principal principal) noexcept override {
        {
            Transaction<TopicState> tx(*region_);
            if (closed_)
                return;
            auto& state = tx.edit();
            if (authority.owner.identity.authenticated && authority.owner.identity.subject == principal.id)
                state.publisherRevoked = true;
            for (auto& reader : state.readers) {
                auto& grant = reader.grant;
                if (grant.identity.authenticated && grant.identity.subject == principal.id)
                    grant.revoked = true;
            }
        }
        notify();
    }
    ~PublisherImpl() override {
        close();
    }

    tl::expected<std::shared_ptr<spi::PublishLoanStorage>, Error> loan(size_t count) override {
        if (!region_->validCount(count))
            return detail::fail(ErrorReason::kPayloadTooLarge);
        for (unsigned attempt = 0; attempt < 2; ++attempt) {
            {
                Transaction<TopicState> tx(*region_);
                const auto& state = tx.read();
                if (closed_ || isClosed() || !state.publisherOpen)
                    return detail::fail(ErrorReason::kChannelClosed);
                if (!authority.owner.valid(state.authority) || state.publisherRevoked)
                    return detail::fail(ErrorReason::kAuthorizationRevoked);
                if (state.loans >= region_->spec().loans)
                    return detail::fail(ErrorReason::kLoanPoolExhausted);
                for (size_t slot = 0; slot < region_->slots(); ++slot) {
                    const auto& frame = state.frames[slot];
                    if (frame.writing || frame.references)
                        continue;
                    auto loan = region_->resources->allocate<PublishStorage>(runtime_, region_, slot, count,
                                                                             authority.owner, authority.policy);
                    if (!loan)
                        return detail::fail(ErrorReason::kCapacityExceeded, "lease bookkeeping pool");
                    tx.modify(frame) = Frame{static_cast<uint32_t>(count), 0, true};
                    ++tx.modify(state.loans);
                    return loan;
                }
            }
            if (attempt == 0)
                region_->maintain(MaintenanceMode::Forced);
        }
        return detail::fail(ErrorReason::kLoanPoolExhausted);
    }
    void close() noexcept override {
        {
            Transaction<TopicState> tx(*region_);
            if (std::exchange(closed_, true))
                return;
            auto& state = tx.edit();
            state.publisherOpen = false;
            if (!state.loans)
                state.publisher = 0;
        }
        notify();
    }

   private:
    bool closed_{false};
};
class TopicSample final : public SampleAccess {
   public:
    TopicSample(std::shared_ptr<Region> region, uint16_t reader, uint16_t lease, uint16_t slot, uint32_t count) noexcept
        : SampleAccess(std::move(region), slot, count), reader_(reader), lease_(lease) {
    }
    detail::Identity source;
    SampleInfo info() const noexcept override {
        return {{source.pid}, source.principal(), source.id};
    }
    ~TopicSample() override {
        Transaction<TopicState> tx(*region_);
        auto& reader = tx.modifyLease(tx.read().readers[reader_], lease_);
        reader.leases[lease_] = emptySlot;
        --reader.borrowed;
        dropFrame(tx, slot_);
        if (!reader.open && !reader.borrowed)
            reader.peer = 0;
    }

   private:
    uint16_t reader_;
    uint16_t lease_;
};
class SubscriberImpl final : public spi::SubscriberBackend, public Channel {
   public:
    SubscriberImpl(std::shared_ptr<Runtime> runtime, std::shared_ptr<Region> region, size_t id)
        : Channel(std::move(runtime), std::move(region)), id_(id) {
    }
    std::atomic<int64_t> expires_{INT64_MAX};
    tl::expected<void, Error> renew(const CredentialsProvider& credentials) override {
        uint64_t key;
        {
            Transaction<TopicState> tx(*region_);
            if (closed_ || isClosed())
                return detail::fail(ErrorReason::kChannelClosed);
            key = tx.read().authority;
        }
        auto fresh = admit(*runtime_, key, credentials);
        if (!fresh)
            return tl::make_unexpected(fresh.error());
        Transaction<TopicState> tx(*region_);
        if (closed_ || isClosed())
            return detail::fail(ErrorReason::kChannelClosed);
        auto& grant = tx.modify(tx.read().readers[id_].grant);
        auto result = grant.renewFrom(*fresh, tx.read().authority);
        if (result)
            expires_.store(grant.expires);
        return result;
    }
    ~SubscriberImpl() override {
        close();
    }
    const void* backendIdentity() const noexcept override {
        return identity();
    }
    void maintain() noexcept override {
        Channel::maintain();
    }
    bool isReady() override {
        if (closed_.load(std::memory_order_acquire) || isClosed())
            return true;
        Transaction<TopicState> tx(*region_, std::try_to_lock);
        if (!tx)
            return false;
        const auto& reader = tx.read().readers[id_];
        return closed_.load(std::memory_order_acquire) || isClosed() || !reader.grant.valid(tx.read().authority) ||
               reader.queue.count;
    }
    tl::expected<tl::optional<spi::Sample>, Error> tryTake() override {
        return read(false, tl::nullopt);
    }
    tl::expected<tl::optional<spi::Sample>, Error> latestRetained() override {
        return read(true, tl::nullopt);
    }
    tl::expected<tl::optional<spi::Sample>, Error> tryTakeLatest() override {
        return read(false, tl::nullopt, true);
    }
    tl::expected<spi::Sample, Error> takeLatest(Deadline deadline) override {
        return waitForSample(deadline, true);
    }
    Deadline readinessDeadline() const noexcept override {
        return Deadline::at(Clock::time_point(std::chrono::nanoseconds(expires_.load())));
    }
    tl::expected<SubscriberStats, Error> stats() override {
        Transaction<TopicState> tx(*region_);
        if (closed_.load() || isClosed())
            return detail::fail(ErrorReason::kChannelClosed);
        const auto& state = tx.read();
        const auto& r = state.readers[id_];
        return SubscriberStats{r.dropped, r.skipped, r.queue.count, state.publisherOpen};
    }
    tl::expected<spi::Sample, Error> take(Deadline deadline) override {
        return waitForSample(deadline, false);
    }
    tl::expected<spi::Sample, Error> waitForSample(Deadline deadline, bool newest) {
        for (;;) {
            auto limit = readinessDeadline();
            auto result = until(
                *this, [this, newest](Deadline until) { return read(false, until, newest); },
                std::min(deadline, limit));
            if (result || result.error().reason() != ErrorReason::kTimeout || limit > deadline)
                return result;
            if (readinessDeadline().isExpired())
                return detail::fail(ErrorReason::kAuthorizationRevoked);
            if (deadline.isExpired())
                return detail::fail(ErrorReason::kTimeout);
        }
    }
    void close() noexcept override {
        {
            Transaction<TopicState> tx(*region_);
            if (closed_.exchange(true, std::memory_order_acq_rel))
                return;
            auto& state = tx.edit();
            closeReader(state, state.readers[id_], region_->spec().queue);
        }
        notify();
    }

   private:
    tl::expected<tl::optional<spi::Sample>, Error> read(bool latest, tl::optional<Deadline> waitDeadline,
                                                        bool newest = false) {
        if (closed_.load(std::memory_order_acquire) || isClosed())
            return detail::fail(ErrorReason::kChannelClosed);
        Transaction<TopicState> tx =
            waitDeadline ? Transaction<TopicState>(*region_, *waitDeadline) : Transaction<TopicState>(*region_);
        if (!tx)
            return detail::fail(ErrorReason::kTimeout);
        const auto& state = tx.read();
        const auto& reader = state.readers[id_];
        if (closed_.load(std::memory_order_acquire) || isClosed())
            return detail::fail(ErrorReason::kChannelClosed);
        if (!reader.grant.valid(state.authority))
            return detail::fail(ErrorReason::kAuthorizationRevoked);
        if (latest && !reader.grant.history)
            return detail::fail(ErrorReason::kPermissionDenied);
        if (latest && !region_->spec().history)
            return detail::fail(ErrorReason::kHistoryDisabled);
        const auto& queue = latest ? state.history : reader.queue;
        if (!queue.count)
            return tl::nullopt;
        const auto& opts = region_->spec();
        if (reader.borrowed == opts.leases)
            return detail::fail(ErrorReason::kLeaseLimitReached);
        const auto slot = latest   ? queue.latest(opts.history)
                          : newest ? queue.latest(opts.queue)
                                   : queue.entries[queue.head];
        if (slot >= region_->slots() || !region_->validCount(state.frames[slot].count)) {
            auto& invalid = tx.modify(queue);
            if (latest || newest)
                --invalid.count;
            else
                invalid.pop(opts.queue);
            if (slot < region_->slots())
                dropFrame(tx, slot);
            return detail::fail(ErrorReason::kCorruptedPayload);
        }
        if (latest && reader.grant.sinceAdmission && region_->publication(slot)->sequence <= reader.admittedAfter)
            return tl::nullopt;
        const auto first = reader.leases.begin();
        const auto index = std::find(first, first + opts.leases, emptySlot) - first;
        auto lease = region_->resources->allocate<TopicSample>(region_, id_, index, slot, state.frames[slot].count);
        if (!lease)
            return detail::fail(ErrorReason::kCapacityExceeded, "lease bookkeeping pool");
        lease->source = region_->publication(slot)->source;
        auto& editedReader = tx.modifyLease(reader, index);
        ++editedReader.borrowed;
        editedReader.leases[index] = slot;
        if (latest)
            ++tx.modify(state.frames[slot]).references;
        else {
            while (newest && editedReader.queue.count > 1) {
                dropFrame(tx, editedReader.queue.pop(opts.queue));
                ++editedReader.skipped;
            }
            editedReader.queue.pop(opts.queue);
        }
        return tl::optional<spi::Sample>(std::move(lease));
    }
    size_t id_;
    std::atomic<bool> closed_{false};
};
} // namespace

tl::expected<std::shared_ptr<spi::PublisherBackend>, Error> makePublisher(std::shared_ptr<Runtime> runtime,
                                                                          std::shared_ptr<Region> region,
                                                                          const TopicOptions& options) {
    auto authority = provide(*runtime, *region, options.accessPolicy, options.credentialsProvider);
    if (!authority)
        return tl::make_unexpected(authority.error());
    Transaction<TopicState> tx(*region);
    if (tx.read().publisher)
        return detail::fail(ErrorReason::kCapacityExceeded, "topic already has a publisher");
    auto result = std::make_shared<PublisherImpl>(std::move(runtime), region);
    auto& state = tx.edit();
    result->authority = std::move(*authority);
    if (state.authority != result->authority.owner.authority) {
        while (state.history.count)
            dropFrame(tx, state.history.pop(region->spec().history));
    }
    state.authority = result->authority.owner.authority;
    state.publisherRevoked = false;
    state.publisher = region->peer();
    state.publisherOpen = true;
    return result;
}
tl::expected<std::shared_ptr<spi::SubscriberBackend>, Error> makeSubscriber(std::shared_ptr<Runtime> runtime,
                                                                            std::shared_ptr<Region> region,
                                                                            const SubscriberOptions& config) {
    auto replay = config.historyReplay;
    uint64_t key;
    {
        Transaction<TopicState> tx(*region);
        key = tx.read().authority;
    }
    auto grant = admit(*runtime, key, config.credentialsProvider);
    if (!grant)
        return tl::make_unexpected(grant.error());
    if (replay == HistoryReplay::kRetained && !grant->history)
        return detail::fail(ErrorReason::kPermissionDenied);
    Transaction<TopicState> tx(*region);
    const auto& state = tx.read();
    if (!grant->valid(state.authority))
        return detail::fail(ErrorReason::kAuthorizationRevoked);
    if (replay == HistoryReplay::kRetained && !region->spec().history)
        return detail::fail(ErrorReason::kHistoryDisabled);
    for (size_t i = 0; i < region->spec().readers; ++i) {
        if (state.readers[i].peer)
            continue;
        auto result = std::make_shared<SubscriberImpl>(std::move(runtime), region, i);
        auto& edited = tx.edit();
        auto& reader = edited.readers[i];
        reader = {};
        reader.grant = *grant;
        result->expires_.store(grant->expires);
        reader.admittedAfter = edited.sequence;
        reader.peer = region->peer();
        reader.open = true;
        reader.leases.fill(emptySlot);
        if (replay == HistoryReplay::kRetained && !grant->sinceAdmission && edited.history.count) {
            const auto& options = region->spec();
            const auto count = std::min<size_t>(options.queue, edited.history.count);
            const auto first = edited.history.count - count;
            for (size_t j = first; j < edited.history.count; ++j) {
                auto slot = edited.history.entries[(edited.history.head + j) % options.history];
                if (slot >= region->slots() || !region->validCount(edited.frames[slot].count))
                    continue;
                reader.queue.push(slot, options.queue);
                ++edited.frames[slot].references;
            }
        }
        return result;
    }
    return detail::fail(ErrorReason::kCapacityExceeded, "subscription slots exhausted");
}
} // namespace rosa::direct::backend
