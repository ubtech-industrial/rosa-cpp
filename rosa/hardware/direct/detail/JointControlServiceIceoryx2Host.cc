#include "rosa/hardware/direct/detail/JointControlServiceIceoryx2Host.h"

#include <array>
#include <atomic>
#include <cmath>
#include <condition_variable>
#include <cstring>
#include <deque>
#include <functional>
#include <mutex>
#include <thread>
#include <unordered_map>
#include <utility>

#include "rosa/direct/Domain.h"
#include "rosa/direct/Payload.h"
#include "rosa/direct/Topic.h"
#include "rosa/hardware/detail/JointControlServiceGatewayProxy.h"
#include "rosa/hardware/direct/Common.h"
#include "rosa/hardware/direct/DirectChannel.h"
#include "rosa/hardware/direct/detail/DirectRuntime.h"
#include "rosa/hardware/direct/detail/Iceoryx2Protocol.h"
#include "rosa/hardware/direct/detail/Iceoryx2Requests.h"
#include "rosa/hardware/direct/detail/Iceoryx2Streams.h"
#include "rosa/hardware/direct/detail/ServantPort.h"
#include "rosa/hardware/direct/detail/WireValues.h"

namespace rosa::hardware::direct::detail {
namespace {

using ::rosa::hardware::direct::Loan;
using ::rosa::remote::TransportError;
using TransportFailure = ::rosa::ErrorInfo<TransportError>;
using TargetPayload = ::rosa::direct::Framed<JointTargetsHeader, JointTarget>;
using InfoStream = StateStream<JointServiceInfoWire>;
using StatesStream = SampleStream<::rosa::direct::Fixed<JointStateGroup>>;

constexpr uint8_t kModePosition = 1u << 0;
constexpr uint8_t kModeVelocity = 1u << 1;
constexpr uint8_t kModeEffort = 1u << 2;

tl::unexpected<TransportFailure> failure(TransportError error) {
    return tl::make_unexpected(TransportFailure(error));
}

bool toServiceInfoWire(const JointControlServant::Description& desc, JointServiceInfoWire& wire) {
    wire = JointServiceInfoWire{};
    if (desc.joints.empty() || desc.joints.size() > kMaxJoints || desc.groups.size() > kMaxJointGroups)
        return false;
    std::unordered_map<std::string, uint8_t> indexById;
    for (size_t i = 0; i < desc.joints.size(); ++i) {
        const auto& j = desc.joints[i];
        if (j.jointId.empty() || j.jointId.size() > kMaxJointIdLength || !knownEnumerator(j.jointType))
            return false;
        if (!indexById.emplace(j.jointId, static_cast<uint8_t>(i)).second)
            return false;
        if (!std::isfinite(j.maxVelocity) || j.maxVelocity < 0.0 || !std::isfinite(j.maxEffort) || j.maxEffort < 0.0)
            return false;
        if (j.jointType == JointType::kContinuous) {
            if (j.positionLimits.has_value())
                return false;
        } else {
            if (!j.positionLimits || !std::isfinite(j.positionLimits->minPosition) ||
                !std::isfinite(j.positionLimits->maxPosition) ||
                j.positionLimits->minPosition > j.positionLimits->maxPosition)
                return false;
        }
        JointDescriptorWire jw;
        if (!jw.jointId.tryAssign(j.jointId))
            return false;
        jw.jointType = j.jointType;
        uint8_t mask = 0;
        for (JointControlMode mode : j.supportedControlModes) {
            switch (mode) {
            case JointControlMode::kPosition:
                mask |= kModePosition;
                break;
            case JointControlMode::kVelocity:
                mask |= kModeVelocity;
                break;
            case JointControlMode::kEffort:
                mask |= kModeEffort;
                break;
            default:
                return false;
            }
        }
        jw.supportedModesMask = mask;
        jw.positionLimits = j.positionLimits;
        jw.maxVelocity = j.maxVelocity;
        jw.maxEffort = j.maxEffort;
        if (!wire.joints.tryPushBack(jw))
            return false;
    }
    for (size_t i = 0; i < desc.groups.size(); ++i) {
        const auto& g = desc.groups[i];
        if (g.groupId.empty() || g.groupId.size() > kMaxJointGroupIdLength ||
            g.defaultWatchdogTimeout <= std::chrono::nanoseconds::zero())
            return false;
        for (size_t k = 0; k < i; ++k)
            if (desc.groups[k].groupId == g.groupId)
                return false;
        JointGroupDescriptorWire gw;
        if (!gw.groupId.tryAssign(g.groupId))
            return false;
        gw.defaultWatchdogTimeoutNs = g.defaultWatchdogTimeout.count();
        for (const auto& memberId : g.jointIds) {
            auto it = indexById.find(memberId);
            if (it == indexById.end() || !gw.memberIndices.tryPushBack(it->second))
                return false;
        }
        if (!wire.groups.tryPushBack(gw))
            return false;
    }
    return true;
}

class Iceoryx2JointPort final : public JointServantPort {
   public:
    Iceoryx2JointPort(std::string deviceId, std::vector<JointId> order, std::shared_ptr<InfoStream> info,
                      std::shared_ptr<StatesStream> states)
        : deviceId_(std::move(deviceId)),
          order_(std::move(order)),
          info_(std::move(info)),
          states_(std::move(states)),
          sequence_(std::make_shared<std::atomic<uint64_t>>(0)) {
    }

    tl::expected<Loan<JointStateGroup>, FailureType> loanStates() override {
        auto loaned = states_->publisher().loan();
        if (!loaned)
            return tl::make_unexpected(mapDirectError(loaned.error()));
        (void)(*loaned)->joints.tryResize(order_.size());
        for (size_t i = 0; i < order_.size(); ++i)
            (*loaned)->joints[i].jointId = order_[i];
        return makeFixedLoan<JointStateGroup>(
            std::move(*loaned), states_.get(), [order = order_, sequence = sequence_](JointStateGroup& group) {
                if (group.joints.size() != order.size() || !group.valid())
                    return false;
                for (size_t i = 0; i < order.size(); ++i)
                    if (group.joints[i].jointId != order[i])
                        return false;
                if (group.sequence == 0)
                    group.sequence = sequence->fetch_add(1, std::memory_order_relaxed) + 1;
                if (group.sampledAt == Uptime{})
                    group.sampledAt = uptimeNow();
                return true;
            });
    }
    tl::expected<void, FailureType> writeStates(Loan<JointStateGroup>&& states) override {
        if (!DirectChannelAccess::ownedBy(states, states_.get()))
            return failure(TransportError::kProtocol);
        return DirectChannelAccess::writeLoan(std::move(states));
    }
    tl::expected<::rosa::hardware::direct::Reader<JointStates>, FailureType> openStates(
        std::shared_ptr<const JointSelection> selection) override {
        return openIceoryx2JointStates(deviceId_, std::move(selection));
    }
    void close() noexcept {
        states_->close();
        info_->close();
    }

   private:
    const std::string deviceId_;
    const std::vector<JointId> order_;
    const std::shared_ptr<InfoStream> info_;
    const std::shared_ptr<StatesStream> states_;
    const std::shared_ptr<std::atomic<uint64_t>> sequence_;
};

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

    tl::expected<void, FailureType> open() {
        const StreamSizing infoSizing{options.maxReaders, 2, options.maxLeases};
        auto info = InfoStream::open(jointInfoName(deviceId), infoSizing);
        if (!info)
            return tl::make_unexpected(info.error());
        JointServiceInfoWire infoWire;
        if (!toServiceInfoWire(servant->description(), infoWire))
            return failure(TransportError::kProtocol);
        if (auto written = (*info)->write(infoWire); !written)
            return written;

        ::rosa::direct::TopicOptions stateOpts;
        stateOpts.queueDepth = options.queueDepth;
        stateOpts.historyDepth = 1;
        stateOpts.maxSubscribers = options.maxReaders;
        stateOpts.maxLeasesPerSubscriber = options.maxLeases;
        stateOpts.maxLoans = 2;
        stateOpts.overflowPolicy = ::rosa::direct::OverflowPolicy::kDropOldest;
        auto states = StatesStream::open(jointStatesName(deviceId), stateOpts);
        if (!states)
            return tl::make_unexpected(states.error());

        std::vector<JointId> order;
        order.reserve(servant->jointIds().size());
        for (const auto& id : servant->jointIds())
            order.push_back(makeInlineString<kMaxJointIdLength>(id));
        port = std::make_shared<Iceoryx2JointPort>(deviceId, std::move(order), std::move(*info), std::move(*states));

        if (auto ready = responder.open(options.maxProxies, ::rosa::hardware::kJointControlServiceServiceName); !ready)
            return ready;
        const bool attached =
            static_cast<bool>(responder.attachDeferred<TargetPayload, Reply>(
                jointSetTargetsName(deviceId), kJointSetTargets.name,
                [this](Iceoryx2Responder::Pending<TargetPayload, Reply> pending) { deferSetTargets(pending); },
                kMaxJoints)) &&
            static_cast<bool>(
                responder.attachDeferred<JointIds, Reply>(jointEnableName(deviceId), kJointEnable.name,
                                                          [this](Iceoryx2Responder::Pending<JointIds, Reply> pending) {
                                                              deferJointIdsCall(pending, &ServantAccess::enable);
                                                          })) &&
            static_cast<bool>(
                responder.attachDeferred<JointIds, Reply>(jointDisableName(deviceId), kJointDisable.name,
                                                          [this](Iceoryx2Responder::Pending<JointIds, Reply> pending) {
                                                              deferJointIdsCall(pending, &ServantAccess::disable);
                                                          })) &&
            static_cast<bool>(responder.attachDeferred<JointIds, Reply>(
                jointStopControlledName(deviceId), kJointStopControlled.name,
                [this](Iceoryx2Responder::Pending<JointIds, Reply> pending) {
                    deferJointIdsCall(pending, &ServantAccess::stopControlled);
                }));
        if (!attached)
            return failure(TransportError::kDisconnected);
        if (!ServantAccess::attach(*servant, port))
            return failure(TransportError::kProtocol);
        applyQueue.reset();
        try {
            applyThread = std::thread([this] { applyQueue.run(); });
        } catch (...) {
            return failure(TransportError::kOverloaded);
        }
        return responder.start();
    }

    void close() noexcept {
        responder.close();
        applyQueue.stop();
        if (applyThread.joinable())
            applyThread.join();
        if (port) {
            ServantAccess::detach(*servant, *port);
            port->close();
            port.reset();
        }
    }

    void deferSetTargets(Iceoryx2Responder::Pending<TargetPayload, Reply>& pending) {
        auto shared = std::make_shared<Iceoryx2Responder::Pending<TargetPayload, Reply>>(std::move(pending));
        applyQueue.push([this, shared] {
            Reply reply{};
            if (shared->expired()) {
                reply.transportError = static_cast<int32_t>(TransportError::kTimeout);
                shared->answer(reply);
                return;
            }
            const auto payload = shared->payload();
            const JointTargetsHeader header = payload.header();
            const auto elements = payload.elements();
            const size_t count = elements.size();
            if (!header.watchdogTimeoutNs.isValid()) {
                reply.transportError = static_cast<int32_t>(TransportError::kProtocol);
                shared->answer(reply);
                return;
            }
            if (count > kMaxJoints) {
                reply.hasDomainError = 1;
                reply.domainError = static_cast<int32_t>(JointControlError::kInvalidTarget);
                shared->answer(reply);
                return;
            }
            if (count == 0) {
                reply.accepted = 1;
                shared->answer(reply);
                return;
            }
            tl::optional<std::chrono::nanoseconds> wd;
            if (header.watchdogTimeoutNs.hasValue())
                wd = std::chrono::nanoseconds(header.watchdogTimeoutNs.value());
            auto result = ServantAccess::applyTargets(*servant, elements, wd);
            reply.accepted = result ? 1 : 0;
            reply.hasDomainError = result ? 0 : 1;
            reply.domainError = result ? 0 : static_cast<int32_t>(result.error());
            shared->answer(reply);
        });
    }

    template <class Hook>
    void deferJointIdsCall(Iceoryx2Responder::Pending<JointIds, Reply>& pending, Hook hook) {
        const JointIds copy = pending.payload();
        auto shared = std::make_shared<Iceoryx2Responder::Pending<JointIds, Reply>>(std::move(pending));
        applyQueue.push([this, copy, shared, hook] {
            Reply reply{};
            if (shared->expired()) {
                reply.transportError = static_cast<int32_t>(TransportError::kTimeout);
            } else if (!copy.isValid()) {
                reply.transportError = static_cast<int32_t>(TransportError::kProtocol);
            } else if (auto result = hook(*servant, copy.view())) {
                reply.accepted = 1;
            } else {
                fail(reply, result.error());
            }
            shared->answer(reply);
        });
    }

    const std::string deviceId;
    const std::shared_ptr<JointControlServant> servant;
    const JointControlHostOptions options;
    std::shared_ptr<Iceoryx2JointPort> port;
    Iceoryx2Responder responder;
    std::atomic<bool> running{false};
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
        return failure(TransportError::kProtocol);
    if (impl_->deviceId.empty() || !validDeviceJoints(impl_->servant->jointIds()))
        return failure(TransportError::kProtocol);
    auto opened = impl_->open();
    if (!opened) {
        impl_->close();
        return opened;
    }
    impl_->running.store(true, std::memory_order_release);
    return {};
}

void JointControlServiceIceoryx2Host::stop() noexcept {
    impl_->running.store(false, std::memory_order_release);
    impl_->close();
}

bool JointControlServiceIceoryx2Host::running() const noexcept {
    return impl_->running.load(std::memory_order_acquire);
}

std::string JointControlServiceIceoryx2Host::servicePrefix() const {
    return std::string(kJointPrefix) + impl_->deviceId;
}

} // namespace rosa::hardware::direct::detail
