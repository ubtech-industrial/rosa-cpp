#include "rosa/direct/backend/Authority.h"

namespace rosa::direct::backend {
namespace {
Error deadlineError() noexcept {
    return Error(ErrorReason::kDeadlineExceeded);
}
Error canceled() noexcept {
    return Error(ErrorReason::kCanceled);
}
tl::unexpected<Error> receivedError(const Error& shared) noexcept {
    return tl::make_unexpected(detail::ErrorWireCodec::decode(shared));
}
bool inProgress(Phase phase) noexcept {
    return phase == Phase::queued || phase == Phase::active;
}

void releaseCall(Transaction<RpcState>& tx, Call& call) noexcept {
    if (call.clientRef || call.serverPeer || call.responseRef || call.responseWriting)
        return;
    const auto client = call.client;
    call = {};
    const auto& state = tx.read();
    if (state.clients[client].open)
        return;
    for (const auto& current : state.calls) {
        if (current.phase != Phase::free && current.client == client)
            return;
    }
    tx.modify(state.clients[client]) = {};
}

class ReplySample final : public SampleAccess {
   public:
    ReplySample(std::shared_ptr<Region> region, uint16_t slot, uint32_t count) noexcept
        : SampleAccess(std::move(region), slot, count, BufferRole::Response) {
    }
    ~ReplySample() override {
        Transaction<RpcState> tx(*region_);
        auto& call = tx.modify(tx.read().calls[slot_]);
        call.responseRef = false;
        releaseCall(tx, call);
    }
};

class PendingReply final : public spi::PendingCallBackend, public Channel {
   public:
    PendingReply(std::shared_ptr<Runtime> runtime, std::shared_ptr<Region> region, uint16_t slot, Deadline deadline)
        : Channel(std::move(runtime), std::move(region)), slot_(slot), deadline_(deadline) {
    }
    ~PendingReply() override {
        {
            Transaction<RpcState> tx(*region_);
            auto& call = tx.modify(tx.read().calls[slot_]);
            if (inProgress(call.phase))
                failCall(call, deadline_.isExpired() ? deadlineError() : canceled());
            call.clientRef = false;
            releaseCall(tx, call);
        }
        notify();
    }
    const void* backendIdentity() const noexcept override {
        return identity();
    }
    void maintain() noexcept override {
        Channel::maintain();
    }
    Deadline deadline() const noexcept override {
        return deadline_;
    }
    Deadline readinessDeadline() const noexcept override {
        return probeBusy_.load(std::memory_order_relaxed) ? Deadline::at(Clock::time_point::max()) : deadline_;
    }
    bool isReady() override {
        Transaction<RpcState> tx(*region_, std::try_to_lock);
        probeBusy_.store(!tx, std::memory_order_relaxed);
        if (!tx)
            return false;
        auto phase = tx.read().calls[slot_].phase;
        return !inProgress(phase) || deadline_.isExpired();
    }
    tl::expected<tl::optional<spi::Sample>, Error> tryTake() override {
        return read(tl::nullopt);
    }
    tl::expected<spi::Sample, Error> wait(Deadline waitDeadline) override {
        auto effective = Deadline::at(std::min(deadline_.timePoint(), waitDeadline.timePoint()));
        auto result = until(*this, [this](Deadline limit) { return read(limit); }, effective);
        if (!result && result.error().reason() == ErrorReason::kTimeout &&
            deadline_.timePoint() <= waitDeadline.timePoint()) {
            auto terminal = read(Deadline::at(Clock::now()));
            if (!terminal)
                return tl::make_unexpected(terminal.error());
            if (*terminal)
                return std::move(**terminal);
            if (deadline_.isExpired())
                return detail::fail(ErrorReason::kDeadlineExceeded);
        }
        return result;
    }
    void cancel() noexcept override {
        {
            Transaction<RpcState> tx(*region_);
            const auto phase = tx.read().calls[slot_].phase;
            if (!inProgress(phase))
                return;
            auto& call = tx.modify(tx.read().calls[slot_]);
            failCall(call, deadline_.isExpired() ? deadlineError() : canceled());
        }
        notify();
    }

   private:
    tl::expected<tl::optional<spi::Sample>, Error> read(tl::optional<Deadline> waitDeadline) {
        Transaction<RpcState> tx =
            waitDeadline ? Transaction<RpcState>(*region_, *waitDeadline) : Transaction<RpcState>(*region_);
        if (!tx) {
            if (deadline_.isExpired())
                return detail::fail(ErrorReason::kDeadlineExceeded);
            return detail::fail(ErrorReason::kTimeout);
        }
        const auto& call = tx.read().calls[slot_];
        if (inProgress(call.phase) && deadline_.isExpired()) {
            failCall(tx.modify(tx.read().calls[slot_]), deadlineError());
            return detail::fail(ErrorReason::kDeadlineExceeded);
        }
        if (call.phase == Phase::failed) {
            auto decoded = detail::ErrorWireCodec::decode(call.error);
            if (call.rejected && !detail::isRejection(decoded.reason()))
                return detail::fail(ErrorReason::kCorruptedPayload, "invalid rejection code");
            return tl::make_unexpected(decoded);
        }
        if (call.phase == Phase::taken)
            return detail::fail(ErrorReason::kResponseAlreadyTaken, "response was already taken");
        if (call.phase != Phase::replied)
            return tl::nullopt;
        if (!region_->validCount(call.responseCount, BufferRole::Response)) {
            failCall(tx.modify(tx.read().calls[slot_]), Error(ErrorReason::kCorruptedPayload));
            return detail::fail(ErrorReason::kCorruptedPayload);
        }
        auto sample = region_->resources->allocate<ReplySample>(region_, slot_, call.responseCount);
        if (!sample)
            return detail::fail(ErrorReason::kCapacityExceeded, "lease bookkeeping pool");
        auto& edited = tx.modify(tx.read().calls[slot_]);
        edited.phase = Phase::taken;
        edited.responseRef = true;
        return tl::optional<spi::Sample>(std::move(sample));
    }
    uint16_t slot_;
    Deadline deadline_;
    std::atomic<bool> probeBusy_{false};
};

class RequestStorage final : public LoanAccess<spi::RequestLoanStorage> {
   public:
    RequestStorage(std::shared_ptr<Runtime> runtime, std::shared_ptr<Region> region, uint16_t slot, size_t count)
        : LoanAccess(std::move(region), slot, count), runtime_(std::move(runtime)) {
    }
    ~RequestStorage() override {
        discard();
    }
    void discard() noexcept override {
        if (!std::exchange(active_, false))
            return;
        Transaction<RpcState> tx(*region_);
        auto& call = tx.modify(tx.read().calls[slot_]);
        releaseCall(tx, call);
    }
    tl::expected<std::shared_ptr<spi::PendingCallBackend>, Error> send(
        Deadline deadline, const CredentialsProvider& credentials) noexcept override {
        tl::optional<Grant> overrideGrant;
        if (credentials) {
            uint64_t key;
            {
                Transaction<RpcState> tx(*region_);
                key = tx.read().authority;
            }
            auto granted = admit(*runtime_, key, credentials);
            if (!granted) {
                discard();
                return tl::make_unexpected(granted.error());
            }
            overrideGrant = *granted;
        }
        Expects(std::exchange(active_, false));
        std::shared_ptr<PendingReply> result;
        {
            Transaction<RpcState> tx(*region_);
            auto& call = tx.modify(tx.read().calls[slot_]);
            auto reject = [&](ErrorReason reason) -> tl::expected<std::shared_ptr<spi::PendingCallBackend>, Error> {
                releaseCall(tx, call);
                return detail::fail(reason);
            };
            if (runtime_->closed.load() || !tx.read().clients[call.client].open)
                return reject(ErrorReason::kChannelClosed);
            if (deadline.isExpired())
                return reject(ErrorReason::kDeadlineExceeded);
            if (!tx.read().clients[call.client].grant.valid(tx.read().authority))
                return reject(ErrorReason::kAuthorizationRevoked);
            call.caller = overrideGrant ? *overrideGrant : tx.read().clients[call.client].grant;
            if (tx.read().authority && (!call.caller.valid(tx.read().authority) ||
                                        tx.read().serverExpires <= detail::steadyNanos(Deadline::at(Clock::now()))))
                return reject(ErrorReason::kAuthorizationRevoked);
            if (!tx.read().server)
                return reject(ErrorReason::kPeerUnavailable);
            result = region_->resources->allocate<PendingReply>(runtime_, region_, slot_, deadline);
            if (!result)
                return reject(ErrorReason::kCapacityExceeded);
            call.deadline = detail::steadyNanos(deadline);
            call.clientRef = true;
            call.sequence = ++tx.modify(tx.read().sequence);
            call.phase = Phase::queued;
        }
        region_->resources->wake->notify();
        return result;
    }

   private:
    std::shared_ptr<Runtime> runtime_;
    bool active_{true};
};

class ClientImpl final : public spi::ClientBackend, public Channel {
   public:
    ClientImpl(std::shared_ptr<Runtime> runtime, std::shared_ptr<Region> region, uint16_t index)
        : Channel(std::move(runtime), std::move(region)), index_(index) {
    }
    tl::expected<void, Error> renew(const CredentialsProvider& credentials) override {
        uint64_t key;
        {
            Transaction<RpcState> tx(*region_);
            if (closed_ || isClosed())
                return detail::fail(ErrorReason::kChannelClosed);
            key = tx.read().authority;
        }
        auto fresh = admit(*runtime_, key, credentials);
        if (!fresh)
            return tl::make_unexpected(fresh.error());
        Transaction<RpcState> tx(*region_);
        if (closed_ || isClosed())
            return detail::fail(ErrorReason::kChannelClosed);
        auto& grant = tx.modify(tx.read().clients[index_].grant);
        auto result = grant.renewFrom(*fresh, tx.read().authority);
        return result;
    }
    ~ClientImpl() override {
        close();
    }
    tl::expected<std::shared_ptr<spi::RequestLoanStorage>, Error> loanRequest(size_t count) override {
        if (!region_->validCount(count))
            return detail::fail(ErrorReason::kPayloadTooLarge);
        for (unsigned attempt = 0; attempt < 2; ++attempt) {
            {
                Transaction<RpcState> tx(*region_);
                const auto& state = tx.read();
                if (closed_ || isClosed())
                    return detail::fail(ErrorReason::kChannelClosed);
                if (!state.clients[index_].grant.valid(state.authority))
                    return detail::fail(ErrorReason::kAuthorizationRevoked);
                size_t borrowed = 0;
                uint16_t slot = emptySlot;
                for (size_t i = 0; i < region_->slots(); ++i) {
                    if (state.calls[i].phase == Phase::free) {
                        if (slot == emptySlot)
                            slot = i;
                    } else if (state.calls[i].client == index_) {
                        ++borrowed;
                    }
                }
                if (borrowed == region_->spec().inFlight)
                    return detail::fail(ErrorReason::kLoanPoolExhausted);
                if (slot != emptySlot) {
                    auto result = region_->resources->allocate<RequestStorage>(runtime_, region_, slot, count);
                    if (!result)
                        return detail::fail(ErrorReason::kCapacityExceeded, "loan bookkeeping pool");
                    auto& call = tx.modify(tx.read().calls[slot]);
                    call = {};
                    call.phase = Phase::writing;
                    call.requestCount = static_cast<uint32_t>(count);
                    call.client = index_;
                    return result;
                }
            }
            if (attempt == 0)
                region_->maintain(MaintenanceMode::Forced);
        }
        return detail::fail(ErrorReason::kLoanPoolExhausted);
    }
    void close() noexcept override {
        Transaction<RpcState> tx(*region_);
        if (std::exchange(closed_, true))
            return;
        auto& state = tx.edit();
        auto& client = state.clients[index_];
        client.open = false;
        const bool borrowed =
            std::any_of(state.calls.begin(), state.calls.begin() + region_->slots(),
                        [&](const auto& call) { return call.phase != Phase::free && call.client == index_; });
        if (!borrowed)
            client = {};
    }

   private:
    uint16_t index_;
    bool closed_{false};
};

class ResponseStorage final : public LoanAccess<spi::ResponseLoanStorage> {
   public:
    ResponseStorage(std::shared_ptr<Region> region, uint16_t slot, size_t count,
                    std::shared_ptr<spi::IncomingCallBackend> request)
        : LoanAccess(std::move(region), slot, count, BufferRole::Response), request_(std::move(request)) {
    }
    ~ResponseStorage() override {
        discard();
    }
    void discard() noexcept override {
        if (!std::exchange(active_, false))
            return;
        Transaction<RpcState> tx(*region_);
        tx.modify(tx.read().calls[slot_]).responseWriting = false;
    }
    tl::expected<void, Error> reply() noexcept override {
        Expects(std::exchange(active_, false));
        tl::expected<void, Error> result;
        {
            Transaction<RpcState> tx(*region_);
            auto& call = tx.modify(tx.read().calls[slot_]);
            call.responseWriting = false;
            if (call.phase == Phase::failed) {
                result = receivedError(call.error);
            } else if (call.phase != Phase::active) {
                return detail::fail(ErrorReason::kChannelClosed);
            } else if (!call.caller.valid(tx.read().authority) ||
                       (tx.read().authority &&
                        tx.read().serverExpires <= detail::steadyNanos(Deadline::at(Clock::now())))) {
                failCall(call, Error(ErrorReason::kAuthorizationRevoked));
                result = receivedError(call.error);
            } else if (callDeadline(call).isExpired()) {
                failCall(call, deadlineError());
                result = receivedError(call.error);
            } else {
                call.responseCount = count_;
                call.phase = Phase::replied;
            }
        }
        region_->resources->wake->notify();
        return result;
    }

   private:
    std::shared_ptr<spi::IncomingCallBackend> request_;
    bool active_{true};
};

class IncomingCallImpl final : public spi::IncomingCallBackend,
                               public SampleAccess,
                               public Channel,
                               public std::enable_shared_from_this<IncomingCallImpl> {
   public:
    IncomingCallImpl(std::shared_ptr<Runtime> runtime, const std::shared_ptr<Region>& region, uint16_t slot,
                     uint32_t count, Deadline deadline)
        : SampleAccess(region, slot, count), Channel(std::move(runtime), region), deadline_(deadline) {
    }
    ~IncomingCallImpl() override {
        auto& region = *Channel::region_;
        {
            Transaction<RpcState> tx(region);
            auto& call = tx.modify(tx.read().calls[slot_]);
            if (call.phase == Phase::active)
                failCall(call, deadline_.isExpired() ? deadlineError() : canceled());
            call.serverPeer = 0;
            releaseCall(tx, call);
        }
        notify();
    }
    detail::Identity source;
    uint16_t clientIndex{};
    detail::Identity identityInfo() const noexcept override {
        return source;
    }
    Association association() const override {
        return Association(source.id, [region = std::weak_ptr<Region>(Channel::region_), index = clientIndex,
                                       id = source.id, slot = slot_] {
            auto owner = region.lock();
            if (!owner)
                return false;
            owner->maintain();
            Transaction<RpcState> tx(*owner);
            const auto& client = tx.read().clients[index];
            if (!client.open || !client.grant.valid(tx.read().authority) || !tx.read().server)
                return false;
            if (client.grant.identity.id == id)
                return true;
            const auto& call = tx.read().calls[slot];
            return call.phase == Phase::active && call.caller.identity.id == id &&
                   call.caller.valid(tx.read().authority);
        });
    }
    tl::optional<ErrorReason> cancellationReason() const noexcept override {
        Transaction<RpcState> tx(*Channel::region_);
        const auto& call = tx.read().calls[slot_];
        if (call.phase == Phase::failed)
            return call.error.reason();
        if (call.phase != Phase::active)
            return tl::nullopt;
        if (isClosed())
            return ErrorReason::kChannelClosed;
        if (tx.read().authority && tx.read().serverExpires <= detail::steadyNanos(Deadline::at(Clock::now())))
            return ErrorReason::kAuthorizationRevoked;
        if (!call.caller.valid(tx.read().authority) || !tx.read().clients[call.client].grant.valid(tx.read().authority))
            return ErrorReason::kAuthorizationRevoked;
        if (deadline_.isExpired())
            return ErrorReason::kDeadlineExceeded;
        return tl::nullopt;
    }
    const spi::LeaseStorage& requestStorage() const noexcept override {
        return *this;
    }
    Deadline deadline() const noexcept override {
        return deadline_;
    }
    tl::expected<std::shared_ptr<spi::ResponseLoanStorage>, Error> loanResponse(size_t count) override {
        auto& region = *Channel::region_;
        if (!region.validCount(count, BufferRole::Response))
            return detail::fail(ErrorReason::kPayloadTooLarge);
        Transaction<RpcState> tx(region);
        const auto& call = tx.read().calls[slot_];
        if (call.phase == Phase::failed)
            return receivedError(call.error);
        if (call.phase != Phase::active)
            return detail::fail(ErrorReason::kChannelClosed);
        if (deadline_.isExpired())
            return detail::fail(ErrorReason::kDeadlineExceeded);
        if (call.responseWriting)
            return detail::fail(ErrorReason::kLoanPoolExhausted);
        auto response = region.resources->allocate<ResponseStorage>(Channel::region_, slot_, count, shared_from_this());
        if (!response)
            return detail::fail(ErrorReason::kCapacityExceeded, "reply bookkeeping pool");
        tx.modify(tx.read().calls[slot_]).responseWriting = true;
        return response;
    }
    tl::expected<void, Error> reject(const Error& error) noexcept override {
        tl::expected<void, Error> result;
        {
            Transaction<RpcState> tx(*Channel::region_);
            const auto& before = tx.read().calls[slot_];
            if (before.phase == Phase::failed)
                return receivedError(before.error);
            if (before.responseWriting)
                return detail::fail(ErrorReason::kLoanPoolExhausted);
            if (before.phase != Phase::active)
                return detail::fail(ErrorReason::kChannelClosed);
            auto& call = tx.modify(tx.read().calls[slot_]);
            if (deadline_.isExpired()) {
                failCall(call, deadlineError());
                result = receivedError(call.error);
            } else {
                auto decoded = detail::ErrorWireCodec::decode(error);
                if (!detail::isRejection(decoded.reason())) {
                    failCall(call, canceled());
                    result = detail::fail(ErrorReason::kInvalidConfiguration, "not a rejection code");
                } else {
                    call.rejected = true;
                    failCall(call, decoded);
                }
            }
        }
        notify();
        return result;
    }
    void abandon() noexcept override {
        {
            Transaction<RpcState> tx(*Channel::region_);
            const auto& call = tx.read().calls[slot_];
            if (call.phase != Phase::active || call.responseWriting)
                return;
            failCall(tx.modify(tx.read().calls[slot_]), deadline_.isExpired() ? deadlineError() : canceled());
        }
        notify();
    }

   private:
    Deadline deadline_;
};

class ServerImpl final : public spi::ServerBackend, public Channel {
   public:
    using Channel::Channel;
    Authority authority;
    void revoke(Principal principal) noexcept override {
        {
            Transaction<RpcState> tx(*region_);
            if (closed_)
                return;
            auto& state = tx.edit();
            for (auto& client : state.clients)
                if (client.grant.identity.authenticated && client.grant.identity.subject == principal.id)
                    client.grant.revoked = true;
            for (auto& call : state.calls)
                if (inProgress(call.phase) &&
                    (state.clients[call.client].grant.revoked ||
                     (call.caller.identity.authenticated && call.caller.identity.subject == principal.id)))
                    failCall(call, Error(ErrorReason::kAuthorizationRevoked));
        }
        notify();
    }
    ~ServerImpl() override {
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
        Transaction<RpcState> tx(*region_, std::try_to_lock);
        if (!tx)
            return false;
        if (closed_.load(std::memory_order_acquire) || isClosed())
            return true;
        const auto& state = tx.read();
        return std::any_of(state.calls.begin(), state.calls.begin() + region_->slots(),
                           [](const Call& call) { return call.phase == Phase::queued; });
    }
    tl::expected<tl::optional<std::shared_ptr<spi::IncomingCallBackend>>, Error> tryTake() override {
        return read(tl::nullopt);
    }
    tl::expected<std::shared_ptr<spi::IncomingCallBackend>, Error> take(Deadline deadline) override {
        return until(*this, [this](Deadline limit) { return read(limit); }, deadline);
    }
    void close() noexcept override {
        {
            Transaction<RpcState> tx(*region_);
            if (closed_.exchange(true, std::memory_order_acq_rel))
                return;
            auto& state = tx.edit();
            state.server = 0;
            for (auto& call : state.calls) {
                if (inProgress(call.phase))
                    failCall(call,
                             callDeadline(call).isExpired() ? deadlineError() : Error(ErrorReason::kPeerUnavailable));
            }
        }
        notify();
    }

   private:
    tl::expected<tl::optional<std::shared_ptr<spi::IncomingCallBackend>>, Error> read(
        tl::optional<Deadline> waitDeadline) {
        if (closed_.load(std::memory_order_acquire) || isClosed())
            return detail::fail(ErrorReason::kChannelClosed);
        std::shared_ptr<IncomingCallImpl> pending;
        bool changed = false;
        {
            Transaction<RpcState> tx =
                waitDeadline ? Transaction<RpcState>(*region_, *waitDeadline) : Transaction<RpcState>(*region_);
            if (!tx)
                return detail::fail(ErrorReason::kTimeout);
            if (closed_.load(std::memory_order_acquire) || isClosed())
                return detail::fail(ErrorReason::kChannelClosed);
            uint16_t selected = emptySlot;
            for (size_t i = 0; i < region_->slots(); ++i) {
                const auto& state = tx.read();
                const auto& call = state.calls[i];
                if (call.phase != Phase::queued)
                    continue;
                if (callDeadline(call).isExpired()) {
                    failCall(tx.modify(tx.read().calls[i]), deadlineError());
                    changed = true;
                    continue;
                }
                if (!region_->validCount(call.requestCount)) {
                    failCall(tx.modify(tx.read().calls[i]), Error(ErrorReason::kCorruptedPayload));
                    changed = true;
                    continue;
                }
                if (selected == emptySlot || call.sequence < state.calls[selected].sequence)
                    selected = i;
            }
            if (selected != emptySlot) {
                const auto& call = tx.read().calls[selected];
                pending = region_->resources->allocate<IncomingCallImpl>(runtime_, region_, selected, call.requestCount,
                                                                         callDeadline(call));
                if (!pending)
                    return detail::fail(ErrorReason::kCapacityExceeded, "pending request bookkeeping pool");
                auto& edited = tx.modify(tx.read().calls[selected]);
                pending->source = call.caller.identity;
                pending->clientIndex = call.client;
                edited.phase = Phase::active;
                edited.serverPeer = region_->peer();
            }
        }
        if (changed)
            notify();
        if (!pending)
            return tl::nullopt;
        if (authority.policy) {
            if (auto reason = pending->cancellationReason()) {
                (void)pending->reject(Error(*reason));
                return detail::fail(*reason);
            }
            auto& src = pending->source;
            if (!checkAccess(*authority.policy, {{src.pid}, src.principal(), region_->spec().name, Operation::kCall})) {
                (void)pending->reject(Error(ErrorReason::kPermissionDenied));
                return detail::fail(ErrorReason::kPermissionDenied);
            }
            if (auto reason = pending->cancellationReason()) {
                (void)pending->reject(Error(*reason));
                return detail::fail(*reason);
            }
        }
        return tl::optional<std::shared_ptr<spi::IncomingCallBackend>>(std::move(pending));
    }
    std::atomic<bool> closed_{false};
};
} // namespace
tl::expected<std::shared_ptr<spi::ClientBackend>, Error> makeClient(std::shared_ptr<Runtime> runtime,
                                                                    std::shared_ptr<Region> region,
                                                                    const ClientOptions& options) {
    uint64_t key;
    {
        Transaction<RpcState> tx(*region);
        key = tx.read().authority;
    }
    auto grant = admit(*runtime, key, options.credentialsProvider);
    if (!grant)
        return tl::make_unexpected(grant.error());
    Transaction<RpcState> tx(*region);
    if (!grant->valid(tx.read().authority))
        return detail::fail(ErrorReason::kAuthorizationRevoked);
    for (size_t i = 0; i < region->spec().clients; ++i) {
        if (tx.read().clients[i].peer)
            continue;
        auto client = std::make_shared<ClientImpl>(std::move(runtime), region, i);
        tx.edit().clients[i] = {*grant, region->peer(), true};
        return client;
    }
    return detail::fail(ErrorReason::kCapacityExceeded, "RPC client slots exhausted");
}
tl::expected<std::shared_ptr<spi::ServerBackend>, Error> makeServer(std::shared_ptr<Runtime> runtime,
                                                                    std::shared_ptr<Region> region,
                                                                    const RpcOptions& options) {
    auto authority = provide(*runtime, *region, options.accessPolicy, options.credentialsProvider);
    if (!authority)
        return tl::make_unexpected(authority.error());
    Transaction<RpcState> tx(*region);
    if (tx.read().server)
        return detail::fail(ErrorReason::kCapacityExceeded, "RPC channel already has a server");
    auto server = std::make_shared<ServerImpl>(std::move(runtime), region);
    server->authority = std::move(*authority);
    tx.edit().authority = server->authority.owner.authority;
    tx.edit().serverExpires = server->authority.owner.expires;
    tx.edit().server = region->peer();
    return server;
}
} // namespace rosa::direct::backend
