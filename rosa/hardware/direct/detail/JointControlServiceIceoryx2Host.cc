#include "rosa/hardware/direct/detail/JointControlServiceIceoryx2Host.h"

#include <array>
#include <atomic>
#include <condition_variable>
#include <cstring>
#include <deque>
#include <functional>
#include <iox2/iceoryx2.hpp>
#include <mutex>
#include <thread>
#include <utility>

#include "rosa/direct/detail/HandleFactory.h"
#include "rosa/direct/detail/Iceoryx2Reader.h"
#include "rosa/direct/detail/Iceoryx2Writer.h"
#include "rosa/hardware/detail/JointControlServiceGatewayProxy.h"
#include "rosa/hardware/direct/detail/Iceoryx2Protocol.h"
#include "rosa/hardware/direct/detail/Iceoryx2Requests.h"
#include "rosa/hardware/direct/detail/Iceoryx2Streams.h"
#include "rosa/hardware/direct/detail/ServantPort.h"

namespace rosa::hardware::direct::detail {
namespace {

using ::rosa::direct::Loan;
using ::rosa::direct::detail::HandleFactory;
using ::rosa::direct::detail::Iceoryx2Node;
constexpr auto kIpc = ::iox2::ServiceType::Ipc;
using TargetPayload = ::iox2::bb::Slice<JointTarget>;
using SetTargetsServer = RequestServer<TargetPayload, Reply>;
using GetJointIdsServer = RequestServer<NoArguments, JointIdsReply>;
using JointIdsServer = RequestServer<JointIds, Reply>;
using StatesWriter = ::rosa::direct::detail::Iceoryx2WriterCore<JointStateGroup, void, JointStateGroup>;
using StatusesStream = StateStream<JointStatusGroup>;

tl::unexpected<Failure<TransportError>> failure(TransportError error) {
    return tl::make_unexpected(Failure<TransportError>(error));
}

Timestamp now() noexcept {
    return std::chrono::time_point_cast<Timestamp::duration>(std::chrono::steady_clock::now());
}

// The state and status writers, attached to the servant while the host runs.
class Iceoryx2JointPort final : public JointServantPort {
   public:
    Iceoryx2JointPort(std::string deviceId, std::shared_ptr<StatesWriter> states,
                      std::shared_ptr<StatusesStream> statuses)
        : deviceId_(std::move(deviceId)), states_(std::move(states)), statuses_(std::move(statuses)) {
    }
    tl::expected<Loan<JointStateGroup>, FailureType> loanStates() override {
        return states_->loan();
    }
    tl::expected<void, FailureType> writeStates(Loan<JointStateGroup>&& states) override {
        if (!HandleFactory::ownedBy(states, states_->owner()))
            return failure(TransportError::kInvalidArgument);
        return HandleFactory::write(std::move(states));
    }
    tl::expected<::rosa::direct::Reader<JointStates>, FailureType> openStates(
        std::shared_ptr<const JointSelection> selection) override {
        return openIceoryx2JointStates(deviceId_, std::move(selection));
    }
    tl::expected<void, FailureType> writeStatuses(const JointStatusGroup& group) override {
        return statuses_->write(group);
    }
    void close() noexcept {
        states_->close();
        statuses_->close();
    }

   private:
    const std::string deviceId_;
    const std::shared_ptr<StatesWriter> states_;
    const std::shared_ptr<StatusesStream> statuses_;
};

// A FIFO of deferred apply work (setTargets/enable/disable), run by one
// dedicated thread so a slow hook never blocks the request-polling thread,
// getJointIds or the status welcome behind it. Each item still waits for the
// same applyMutex as every other caller (ServantAccess::apply/enable/disable,
// local or remote), so the three hooks never run concurrently with each
// other -- only the thread that waits for a slow one changes. stop() lets the
// item in progress, if any, finish (it cannot be interrupted mid-hook), then
// drops whatever is still queued without running it; the proxies behind those
// requests see the host disconnect, as they would on any other shutdown.
class ApplyQueue {
   public:
    void push(std::function<void()> work) {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            if (stopping_)
                return;
            queue_.push_back(std::move(work));
        }
        condition_.notify_one();
    }
    void run() {
        for (;;) {
            std::function<void()> work;
            {
                std::unique_lock<std::mutex> lock(mutex_);
                condition_.wait(lock, [this] { return stopping_ || !queue_.empty(); });
                if (stopping_) {
                    queue_.clear();
                    return;
                }
                work = std::move(queue_.front());
                queue_.pop_front();
            }
            work();
        }
    }
    void stop() {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            stopping_ = true;
        }
        condition_.notify_one();
    }
    // Ready for a later start(), once the previous run() has returned.
    void reset() {
        std::lock_guard<std::mutex> lock(mutex_);
        stopping_ = false;
        queue_.clear();
    }

   private:
    std::mutex mutex_;
    std::condition_variable condition_;
    std::deque<std::function<void()>> queue_;
    bool stopping_{false};
};

} // namespace

struct JointControlServiceIceoryx2Host::Impl {
    Impl(std::string device, std::shared_ptr<JointControlServant> hosted, JointControlHostOptions opts)
        : deviceId(std::move(device)), servant(std::move(hosted)), options(opts) {
    }

    StreamSizing sizing() const noexcept {
        return StreamSizing{options.maxReaders, options.queueDepth, options.maxLeases};
    }

    tl::expected<void, FailureType> open() {
        auto created = ::iox2::NodeBuilder().signal_handling_mode(::iox2::SignalHandlingMode::Disabled).create<kIpc>();
        if (!created.has_value())
            return failure(TransportError::kUnavailable);
        auto node = std::make_shared<Iceoryx2Node>(std::move(created.value()));
        // A crashed predecessor's publisher would otherwise occupy the single slot.
        ::rosa::direct::detail::cleanupDeadIceoryx2Nodes(*node);
        auto states = openStates(node);
        if (!states)
            return tl::make_unexpected(states.error());
        auto statuses = StatusesStream::open(node, jointStatusesName(deviceId), sizing());
        if (!statuses)
            return tl::make_unexpected(statuses.error());
        statusesStream = *statuses;
        auto ready = responder.open(node, jointRequestsReadyName(deviceId), options.maxProxies,
                                    ::rosa::hardware::kJointControlServiceServiceName);
        if (!ready)
            return ready;

        auto setTargets =
            responder.openServer<TargetPayload, Reply>(jointSetTargetsName(deviceId), kJointSetTargets.name);
        auto getJointIds =
            responder.openServer<NoArguments, JointIdsReply>(jointGetJointIdsName(deviceId), kJointGetJointIds.name);
        auto enable = responder.openServer<JointIds, Reply>(jointEnableName(deviceId), kJointEnable.name);
        auto disable = responder.openServer<JointIds, Reply>(jointDisableName(deviceId), kJointDisable.name);
        if (!setTargets || !getJointIds || !enable || !disable)
            return failure(TransportError::kUnavailable);
        setTargetsServer = std::move(*setTargets);
        getJointIdsServer = std::move(*getJointIds);
        enableServer = std::move(*enable);
        disableServer = std::move(*disable);
        port = std::make_shared<Iceoryx2JointPort>(deviceId, std::move(*states), std::move(*statuses));
        if (!ServantAccess::attach(*servant, port))
            return failure(TransportError::kFailedPrecondition);
        applyQueue.reset();
        try {
            applyThread = std::thread([this] { applyQueue.run(); });
        } catch (...) {
            return failure(TransportError::kResourceExhausted);
        }
        return {};
    }

    tl::expected<std::shared_ptr<StatesWriter>, FailureType> openStates(const std::shared_ptr<Iceoryx2Node>& node) {
        auto stream = openStatePublisher<JointStateGroup>(*node, jointStatesName(deviceId), sizing(), 2);
        if (!stream)
            return tl::make_unexpected(stream.error());
        std::vector<JointId> order(ids.begin(), ids.end());
        auto sequence = std::make_shared<std::atomic<uint64_t>>(0);
        return StatesWriter::assemble(
            node, std::move(stream->publisher), std::move(stream->notifier),
            [order](StatesWriter::SampleUninit&, JointStateGroup& group) {
                (void)group.states.resize(order.size());
                for (size_t i = 0; i < order.size(); ++i)
                    group.states[i].jointId = order[i];
            },
            [order, sequence](StatesWriter::SampleUninit&, JointStateGroup& group) {
                if (group.states.size() != order.size() || !group.valid())
                    return false;
                for (size_t i = 0; i < order.size(); ++i)
                    if (group.states[i].jointId != order[i])
                        return false;
                group.sequence = sequence->fetch_add(1, std::memory_order_relaxed) + 1;
                if (group.timestamp == Timestamp{})
                    group.timestamp = now();
                return true;
            });
    }

    // The apply thread is stopped and joined first: it cannot be interrupted
    // mid-hook, so this may wait for one to finish, same as IMU calibration.
    // Only then is the port detached, so new servant calls fail with
    // kUnavailable; one already holding the port fails on the closed writer.
    void close() noexcept {
        applyQueue.stop();
        if (applyThread.joinable())
            applyThread.join();
        if (port) {
            ServantAccess::detach(*servant, *port);
            port->close();
            port.reset();
        }
        nextReaderCheck = {};
        statusesStream.reset();
        setTargetsServer.reset();
        getJointIdsServer.reset();
        enableServer.reset();
        disableServer.reset();
        responder.close();
    }

    // setTargets, enable and disable are only copied and queued here, so a
    // slow applyEnable/applyDisable never holds up this thread: getJointIds,
    // the status welcome and draining the other two servers all keep
    // running. The queued work still serializes through applyMutex (see
    // ApplyQueue), so the three hooks never run concurrently with each other.
    void serve() {
        while (running.load(std::memory_order_acquire)) {
            bool handled =
                responder.drainDeferred(*setTargetsServer, [this](auto pending) { deferSetTargets(pending); });
            handled |= responder.drain(*getJointIdsServer, [this](auto&, JointIdsReply& reply) { describe(reply); });
            handled |= responder.drainDeferred(
                *enableServer, [this](auto pending) { deferEnableOrDisable(pending, &ServantAccess::enable); });
            handled |= responder.drainDeferred(
                *disableServer, [this](auto pending) { deferEnableOrDisable(pending, &ServantAccess::disable); });
            welcomeStatusReaders();
            if (!handled)
                responder.wait();
        }
    }

    // Statuses are written rarely, so a reader that connected since the last
    // write would wait for the next one; at most once per wait, hand readers
    // that joined the latest group.
    void welcomeStatusReaders() {
        const auto now = std::chrono::steady_clock::now();
        if (now < nextReaderCheck)
            return;
        nextReaderCheck = now + Iceoryx2Responder::kWait;
        statusesStream->welcome();
    }

    // The payload is copied out of request memory (still writable by the
    // client) right here, on the polling thread, before it is queued; only
    // the already-copied, shape-checked data and the pending reply cross into
    // the apply thread.
    void deferSetTargets(Iceoryx2Responder::Pending<TargetPayload, Reply>& pending) {
        const auto payload = pending.payload();
        const size_t count = payload.number_of_elements();
        auto local = std::make_shared<std::array<JointTarget, kMaxJoints>>();
        const size_t copied = count <= kMaxJoints ? count : 0;
        if (copied != 0)
            std::memcpy(local->data(), payload.data(), copied * sizeof(JointTarget));
        auto shared = std::make_shared<Iceoryx2Responder::Pending<TargetPayload, Reply>>(std::move(pending));
        applyQueue.push([this, local, copied, shared] {
            Reply reply{};
            // Queued behind an earlier slow call, it may have expired while
            // waiting; recheck rather than run a hook nobody still awaits.
            if (shared->expired()) {
                reply.transportError = static_cast<int32_t>(TransportError::kDeadlineExceeded);
                shared->answer(reply);
                return;
            }
            const gsl::span<const JointTarget> targets(local->data(), copied);
            tl::expected<void, SetJointTargetError> result = tl::make_unexpected(SetJointTargetError::kInvalidTarget);
            if (validTargets(targets))
                result = ServantAccess::apply(*servant, targets);
            reply.accepted = result ? 1 : 0;
            reply.hasDomainError = result ? 0 : 1;
            reply.domainError = result ? 0 : static_cast<int32_t>(result.error());
            shared->answer(reply);
        });
    }

    // Shared by enable and disable: hook is &ServantAccess::enable or
    // &ServantAccess::disable, whose results differ only in their domain
    // error type, which fail() dispatches on.
    template <class Hook>
    void deferEnableOrDisable(Iceoryx2Responder::Pending<JointIds, Reply>& pending, Hook hook) {
        const JointIds copy = pending.payload();
        auto shared = std::make_shared<Iceoryx2Responder::Pending<JointIds, Reply>>(std::move(pending));
        applyQueue.push([this, copy, shared, hook] {
            Reply reply{};
            // Queued behind an earlier slow call, it may have expired while
            // waiting; recheck rather than run a hook nobody still awaits.
            if (shared->expired()) {
                reply.transportError = static_cast<int32_t>(TransportError::kDeadlineExceeded);
            } else if (!copy.valid()) {
                reply.transportError = static_cast<int32_t>(TransportError::kInvalidArgument);
            } else if (auto result = hook(*servant, copy.view())) {
                reply.accepted = 1;
            } else {
                fail(reply, result.error());
            }
            shared->answer(reply);
        });
    }

    void describe(JointIdsReply& reply) {
        for (const auto& id : ids)
            (void)reply.jointIds.push_back(JointId(id));
    }

    const std::string deviceId;
    const std::shared_ptr<JointControlServant> servant;
    const JointControlHostOptions options;
    // The servant's joint list, read at start.
    std::vector<std::string> ids;
    std::shared_ptr<Iceoryx2JointPort> port;
    Iceoryx2Responder responder;
    std::unique_ptr<SetTargetsServer> setTargetsServer;
    std::unique_ptr<GetJointIdsServer> getJointIdsServer;
    std::unique_ptr<JointIdsServer> enableServer;
    std::unique_ptr<JointIdsServer> disableServer;
    std::shared_ptr<StatusesStream> statusesStream;
    std::chrono::steady_clock::time_point nextReaderCheck{};
    std::atomic<bool> running{false};
    std::thread thread;
    // Runs setTargets/enable/disable in arrival order, off the request thread.
    ApplyQueue applyQueue;
    std::thread applyThread;
};

JointControlServiceIceoryx2Host::JointControlServiceIceoryx2Host(std::string deviceId,
                                                                 std::shared_ptr<JointControlServant> servant,
                                                                 JointControlHostOptions options)
    : impl_(std::make_unique<Impl>(std::move(deviceId), std::move(servant), options)) {
}

JointControlServiceIceoryx2Host::~JointControlServiceIceoryx2Host() {
    stop();
}

tl::expected<void, JointControlServiceIceoryx2Host::FailureType> JointControlServiceIceoryx2Host::start() {
    if (running())
        return {};
    if (!impl_->servant || ServantAccess::attached(*impl_->servant))
        return failure(TransportError::kFailedPrecondition);
    impl_->ids = impl_->servant->getJointIds().value_or(std::vector<std::string>{});
    if (impl_->deviceId.empty() || !validDeviceJoints(impl_->ids))
        return failure(TransportError::kInvalidArgument);
    auto opened = impl_->open();
    if (!opened) {
        impl_->close();
        return opened;
    }
    impl_->running.store(true, std::memory_order_release);
    try {
        impl_->thread = std::thread([impl = impl_.get()] { impl->serve(); });
    } catch (...) {
        impl_->running.store(false, std::memory_order_release);
        impl_->close();
        return failure(TransportError::kResourceExhausted);
    }
    return {};
}

void JointControlServiceIceoryx2Host::stop() noexcept {
    impl_->running.store(false, std::memory_order_release);
    if (impl_->thread.joinable())
        impl_->thread.join();
    impl_->close();
}

bool JointControlServiceIceoryx2Host::running() const noexcept {
    return impl_->running.load(std::memory_order_acquire);
}

std::string JointControlServiceIceoryx2Host::servicePrefix() const {
    return std::string(kJointPrefix) + impl_->deviceId;
}

} // namespace rosa::hardware::direct::detail
