#include "rosa/direct/backend/Authority.h"

#include <fcntl.h>
#include <sys/random.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

#include <cstdio>
#include <thread>

namespace rosa::direct::backend {
tl::expected<void, Error> checkAccess(const AccessPolicy& policy, const AccessContext& access) noexcept {
    bool allowed = false;
    try {
        allowed = policy.authorize && policy.authorize(access);
    } catch (...) {
        allowed = false;
    }
    if (policy.observe) {
        try {
            policy.observe({access, allowed ? tl::optional<ErrorReason>{} : ErrorReason::kPermissionDenied});
        } catch (...) {
        }
    }
    if (!allowed)
        return detail::fail(ErrorReason::kPermissionDenied);
    return {};
}

namespace {
// A fresh abstract Unix address belongs to exactly one provider lifetime.
// Credentials travel only on the control socket. Both processes follow the
// trusted-participant protocol; this is not isolation from a writable mapper.
uint64_t nonce() noexcept {
    uint64_t n{};
    return getrandom(&n, sizeof(n), 0) == sizeof(n) ? n : 0;
}
sockaddr_un address(uint64_t id) {
    sockaddr_un addr{};
    addr.sun_family = AF_UNIX;
    std::snprintf(addr.sun_path + 1, sizeof(addr.sun_path) - 1, "rd.%u.%llu", geteuid(),
                  static_cast<unsigned long long>(id));
    return addr;
}
struct Envelope {
    uint32_t size{};
    uint8_t supplied{};
    char bytes[4096]{};
};
struct Decision {
    Grant grant;
    uint32_t failure{};
};
tl::expected<Envelope, Error> credentials(const Runtime& runtime, const CredentialsProvider& provider) {
    Envelope packet;
    const auto& resolve = provider ? provider : runtime.defaults.credentialsProvider;
    if (!resolve)
        return packet;
    try {
        auto value = resolve();
        if (!value || value->bytes.empty())
            return detail::fail(ErrorReason::kUnauthenticated);
        if (value->bytes.size() > sizeof(packet.bytes))
            return detail::fail(ErrorReason::kPayloadTooLarge);
        packet.supplied = true;
        packet.size = value->bytes.size();
        std::memcpy(packet.bytes, value->bytes.data(), packet.size);
        return packet;
    } catch (...) {
        return detail::fail(ErrorReason::kUnauthenticated);
    }
}
tl::expected<Grant, Error> decide(const AccessPolicy& policy, const Envelope& packet, PeerInfo peer,
                                  std::string_view name, Operation op, uint64_t authority) noexcept {
    AccessContext access{peer, tl::nullopt, name, op};
    if (packet.supplied) {
        try {
            if (!policy.authenticate)
                return detail::fail(ErrorReason::kUnauthenticated);
            auto principal = policy.authenticate(peer, Credentials{std::string(packet.bytes, packet.size)});
            if (principal)
                access.principal = *principal;
        } catch (...) {
        }
    }
    if (!access.principal && (packet.supplied || !policy.allowAnonymous)) {
        if (policy.observe) {
            try {
                policy.observe({access, ErrorReason::kUnauthenticated});
            } catch (...) {
            }
        }
        return detail::fail(ErrorReason::kUnauthenticated);
    }
    if (!checkAccess(policy, access))
        return detail::fail(ErrorReason::kPermissionDenied);
    Grant grant;
    grant.authority = authority;
    grant.identity = {nonce(), access.principal ? access.principal->id : 0, peer.processId, bool(access.principal)};
    if (!grant.identity.id)
        return detail::fail(ErrorReason::kBackendFailure);
    grant.expires = detail::steadyNanos(Deadline::after(policy.lifetime));
    if (op == Operation::kSubscribe) {
        access.operation = Operation::kReadHistory;
        grant.history = bool(checkAccess(policy, access));
        grant.sinceAdmission = policy.history == HistoryAccess::kSinceAdmission;
    }
    return grant;
}
bool timeouts(int fd) {
    timeval timeout{2, 0};
    return !setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) &&
           !setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout));
}
struct Listener {
    Fd socket;
    std::thread thread;
    ~Listener() {
        if (!thread.joinable())
            return;
        shutdown(socket.get(), SHUT_RDWR);
        if (thread.get_id() == std::this_thread::get_id())
            thread.detach();
        else
            thread.join();
    }
};
} // namespace
tl::expected<Grant, Error> authenticatePublisher(const Runtime& runtime, const Region& region,
                                                 const AccessPolicy& policy, uint64_t id,
                                                 const CredentialsProvider& provider) {
    auto packet = credentials(runtime, provider);
    if (!packet)
        return tl::make_unexpected(packet.error());
    return decide(policy, *packet, {getpid()}, region.spec().name, Operation::kPublish, id);
}

tl::expected<Authority, Error> provide(const Runtime& runtime, const Region& region,
                                       std::shared_ptr<const AccessPolicy> policy,
                                       const CredentialsProvider& provider) {
    if (runtime.defaults.accessPolicy) {
        if (policy && policy != runtime.defaults.accessPolicy)
            return detail::fail(ErrorReason::kInvalidConfiguration, "cannot replace domain access policy");
        policy = runtime.defaults.accessPolicy;
    }
    Authority result;
    result.owner.identity.pid = getpid();
    if (!policy) {
        if (provider || runtime.defaults.credentialsProvider)
            return detail::fail(ErrorReason::kInvalidConfiguration, "missing provider policy");
        return result;
    }
    // Snapshot function objects once. Policies that need dynamic rules can
    // capture a synchronized application-owned store.
    try {
        policy = std::make_shared<const AccessPolicy>(*policy);
    } catch (...) {
        return detail::fail(ErrorReason::kCallbackFailed);
    }
    if (!policy->authorize || policy->lifetime <= Duration::zero() ||
        (!policy->authenticate && !policy->allowAnonymous))
        return detail::fail(ErrorReason::kInvalidConfiguration, "incomplete access policy");
    if (policy->history != HistoryAccess::kAllRetained && policy->history != HistoryAccess::kSinceAdmission)
        return detail::fail(ErrorReason::kInvalidConfiguration, "history access");
    auto packet = credentials(runtime, provider);
    if (!packet)
        return tl::make_unexpected(packet.error());
    auto id = nonce();
    if (!id)
        return detail::fail(ErrorReason::kBackendFailure);
    auto name = std::string(region.spec().name);
    bool rpc = region.spec().rpc;
    auto owner =
        decide(*policy, *packet, {getpid()}, name, rpc ? Operation::kProvideRpc : Operation::kProvideTopic, id);
    if (!owner)
        return tl::make_unexpected(owner.error());
    auto listener = std::make_shared<Listener>();
    listener->socket = Fd(socket(AF_UNIX, SOCK_SEQPACKET | SOCK_CLOEXEC, 0));
    auto fd = listener->socket.get();
    auto addr = address(id);
    if (fd < 0 || bind(fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) || listen(fd, 16))
        return detail::fail(ErrorReason::kBackendFailure, errno, "access listener");
    // Worker owns a duplicated descriptor so a callback may release its endpoint.
    Fd worker(fcntl(fd, F_DUPFD_CLOEXEC, 0));
    if (!worker)
        return detail::fail(ErrorReason::kBackendFailure);
    try {
        listener->thread = std::thread([worker = std::move(worker), policy, id, name, rpc] {
            for (;;) {
                Fd client(accept4(worker.get(), nullptr, nullptr, SOCK_CLOEXEC));
                if (!client) {
                    if (errno == EINTR)
                        continue;
                    break;
                }
                ucred peer{};
                socklen_t len = sizeof(peer);
                Envelope request;
                if (!timeouts(client.get()) || getsockopt(client.get(), SOL_SOCKET, SO_PEERCRED, &peer, &len) ||
                    peer.uid != geteuid() ||
                    recv(client.get(), &request, sizeof(request), MSG_TRUNC) != sizeof(request) ||
                    request.size > sizeof(request.bytes))
                    continue;
                auto grant = decide(*policy, request, {peer.pid}, name,
                                    rpc ? Operation::kOpenClient : Operation::kSubscribe, id);
                Decision reply;
                if (grant)
                    reply.grant = *grant;
                else
                    reply.failure = static_cast<uint32_t>(grant.error().reason());
                send(client.get(), &reply, sizeof(reply), MSG_NOSIGNAL);
            }
        });
    } catch (...) {
        return detail::fail(ErrorReason::kCapacityExceeded, "access control thread");
    }
    result.owner = *owner;
    result.listener = listener;
    result.policy = policy;
    return result;
}

tl::expected<Grant, Error> admit(const Runtime& runtime, uint64_t id, const CredentialsProvider& provider) {
    if (!id) {
        if (provider || runtime.defaults.credentialsProvider || runtime.defaults.accessPolicy)
            return detail::fail(ErrorReason::kUnauthenticated, "unprotected provider");
        Grant grant;
        grant.identity.id = nonce();
        if (!grant.identity.id)
            return detail::fail(ErrorReason::kBackendFailure);
        grant.identity.pid = getpid();
        grant.history = true;
        return grant;
    }
    auto packet = credentials(runtime, provider);
    if (!packet)
        return tl::make_unexpected(packet.error());
    Fd fd(socket(AF_UNIX, SOCK_SEQPACKET | SOCK_CLOEXEC, 0));
    auto addr = address(id);
    if (!fd || !timeouts(fd.get()) || connect(fd.get(), reinterpret_cast<sockaddr*>(&addr), sizeof(addr)))
        return detail::fail(ErrorReason::kPeerUnavailable);
    Decision reply;
    if (send(fd.get(), &*packet, sizeof(*packet), MSG_NOSIGNAL) != sizeof(*packet) ||
        recv(fd.get(), &reply, sizeof(reply), MSG_TRUNC) != sizeof(reply))
        return detail::fail(ErrorReason::kPeerUnavailable);
    if (reply.failure)
        return detail::fail(static_cast<ErrorReason>(reply.failure));
    if (!reply.grant.valid(id) || reply.grant.identity.pid != getpid())
        return detail::fail(ErrorReason::kUnauthenticated);
    return reply.grant;
}
} // namespace rosa::direct::backend
