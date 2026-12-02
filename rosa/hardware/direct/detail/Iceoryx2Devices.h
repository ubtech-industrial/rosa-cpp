#pragma once

#include <stddef.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstring>
#include <functional>
#include <iox2/iceoryx2.hpp>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <string_view>
#include <tl/expected.hpp>
#include <tl/optional.hpp>
#include <utility>
#include <vector>

#include "rosa/StateView.h"
#include "rosa/detail/RemoteStateSource.h"
#include "rosa/direct/Lease.h"
#include "rosa/direct/Listener.h"
#include "rosa/direct/Reader.h"
#include "rosa/direct/detail/Iceoryx2Reader.h"
#include "rosa/hardware/direct/detail/Iceoryx2Requests.h"
#include "rosa/hardware/direct/detail/LatestSample.h"

// The client half shared by the iceoryx2 direct device proxies (cameras, 2D
// lidars, IMUs, the chassis): discovery through the hosts' info streams,
// descriptions cached until a host is found gone, one listening per state
// shared by its views, the latest sample of a history-1 stream, and request
// links whose clients open on a method's first call.
namespace rosa::hardware::direct::detail {

template <class Value>
using Expected = tl::expected<Value, Failure<TransportError>>;
using StateIssue = ::rosa::Issue<TransportError>;

// The devices of one family whose host is serving: iceoryx2 lists every
// service, and a device is there while its host writes its info stream.
template <class InfoWire>
class DeviceDirectory {
   public:
    DeviceDirectory(std::string_view prefix, std::string_view infoLeaf, size_t maxIdLength)
        : prefix_(prefix), suffix_("/" + std::string(infoLeaf)), maxIdLength_(maxIdLength) {
    }

    // Sorted, without duplicates.
    Expected<std::vector<std::string>> list() {
        std::lock_guard<std::mutex> lock(mutex_);
        if (!node_) {
            auto created =
                ::iox2::NodeBuilder().signal_handling_mode(::iox2::SignalHandlingMode::Disabled).create<kIceoryx2Ipc>();
            if (!created.has_value())
                return transportFailure(TransportError::kUnavailable);
            node_ = std::make_unique<::rosa::direct::detail::Iceoryx2Node>(std::move(created.value()));
        }
        // A crashed host's writer would otherwise keep counting.
        (void)::rosa::direct::detail::cleanupDeadIceoryx2NodesThrottled(*node_, std::chrono::seconds(1));
        std::vector<std::string> names;
        auto* found = &names;
        auto listed = ::iox2::Service<kIceoryx2Ipc>::list(node_->config(), [found](auto details) {
            if (details.static_details.messaging_pattern() == ::iox2::MessagingPattern::PublishSubscribe)
                found->emplace_back(details.static_details.name());
            return ::iox2::CallbackProgression::Continue;
        });
        if (!listed.has_value())
            return transportFailure(TransportError::kUnavailable);
        std::vector<std::string> ids;
        for (const auto& name : names) {
            if (name.size() <= prefix_.size() + suffix_.size() || name.compare(0, prefix_.size(), prefix_) != 0 ||
                name.compare(name.size() - suffix_.size(), suffix_.size(), suffix_) != 0)
                continue;
            auto id = name.substr(prefix_.size(), name.size() - prefix_.size() - suffix_.size());
            if (id.size() <= maxIdLength_ && written(name))
                ids.push_back(std::move(id));
        }
        std::sort(ids.begin(), ids.end());
        ids.erase(std::unique(ids.begin(), ids.end()), ids.end());
        return ids;
    }

   private:
    bool written(const std::string& name) {
        auto serviceName = ::iox2::ServiceName::create(name.c_str());
        if (!serviceName.has_value())
            return false;
        auto service = node_->service_builder(serviceName.value()).template publish_subscribe<InfoWire>().open();
        return service.has_value() && service.value().dynamic_config().number_of_publishers() > 0;
    }

    const std::string prefix_;
    const std::string suffix_;
    const size_t maxIdLength_;
    std::mutex mutex_;
    std::unique_ptr<::rosa::direct::detail::Iceoryx2Node> node_;
};

// The descriptions the devices' hosts publish, each read once into private
// memory and converted before it is trusted, and cached per device until its
// host is found gone, so that ids can be checked without a round trip.
template <class InfoWire, class Info>
class DeviceInfos {
   public:
    using Open = std::function<Expected<::rosa::direct::Reader<InfoWire>>(std::string_view device)>;
    // nullopt for a description that is malformed or of another device.
    using Convert = std::function<tl::optional<Info>(const InfoWire& wire, std::string_view device)>;

    DeviceInfos(Open open, Convert convert, std::chrono::nanoseconds timeout)
        : open_(std::move(open)), convert_(std::move(convert)), timeout_(timeout) {
    }

    // A fresh read; nullopt when the device is not there.
    Expected<tl::optional<Info>> read(std::string_view device) {
        auto reader = open_(device);
        if (!reader) {
            if (transportReason(reader.error()) != TransportError::kUnavailable)
                return tl::make_unexpected(reader.error());
            forget(device);
            return tl::optional<Info>{};
        }
        return receive(device, *reader, std::chrono::steady_clock::now() + timeout_);
    }

    // Fresh reads of several devices: every reader first, so the hosts hand
    // over their descriptions in parallel. Devices gone since are left out.
    Expected<std::vector<Info>> list(const std::vector<std::string>& devices) {
        std::vector<std::pair<std::string, ::rosa::direct::Reader<InfoWire>>> readers;
        for (const auto& device : devices) {
            auto reader = open_(device);
            if (reader)
                readers.emplace_back(device, std::move(*reader));
            else if (transportReason(reader.error()) != TransportError::kUnavailable)
                return tl::make_unexpected(reader.error());
        }
        const auto deadline = std::chrono::steady_clock::now() + timeout_;
        std::vector<Info> infos;
        for (auto& [device, reader] : readers) {
            auto info = receive(device, reader, deadline);
            if (!info)
                return tl::make_unexpected(info.error());
            if (*info)
                infos.push_back(std::move(**info));
        }
        return infos;
    }

    // The description of a device that must be there: kUnavailable otherwise.
    Expected<Info> present(std::string_view device) {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            auto found = infos_.find(device);
            if (found != infos_.end())
                return found->second;
        }
        auto info = read(device);
        if (!info)
            return tl::make_unexpected(info.error());
        if (!*info)
            return transportFailure(TransportError::kUnavailable);
        return std::move(**info);
    }

    void forget(std::string_view device) {
        std::lock_guard<std::mutex> lock(mutex_);
        auto found = infos_.find(device);
        if (found != infos_.end())
            infos_.erase(found);
    }

   private:
    Expected<tl::optional<Info>> receive(std::string_view device, ::rosa::direct::Reader<InfoWire>& reader,
                                         std::chrono::steady_clock::time_point deadline) {
        auto shared = reader.read(remainingUntil(deadline));
        if (!shared) {
            if (transportReason(shared.error()) != TransportError::kUnavailable)
                return tl::make_unexpected(shared.error());
            forget(device);
            return tl::optional<Info>{};
        }
        auto local = std::make_unique<InfoWire>();
        std::memcpy(static_cast<void*>(local.get()), shared->get(), sizeof(InfoWire));
        auto info = convert_(*local, device);
        if (!info)
            return transportFailure(TransportError::kInvalidArgument);
        {
            std::lock_guard<std::mutex> lock(mutex_);
            infos_[std::string(device)] = *info;
        }
        return info;
    }

    const Open open_;
    const Convert convert_;
    const std::chrono::nanoseconds timeout_;
    std::mutex mutex_;
    std::map<std::string, Info, std::less<>> infos_;
};

// One listening feeds every view of one state it handed out; views keep it
// alive, so it stops with the last of them. Members are destroyed in reverse
// order: the listener is cancelled before what it writes to.
template <class Wire, class Value>
struct StateFeed {
    ::rosa::detail::RemoteStateSource<Value, StateIssue> source;
    // Keep the remote session active while the feed listens, including before
    // the first caller observes it and between synchronous snapshot reads.
    ::rosa::Subscription keepAlive;
    // What the owner's mark function took from the latest valid value; -1 until the first.
    std::atomic<int> mark{-1};
    ::rosa::direct::Reader<Wire> reader;
    ::rosa::direct::Listener listener;
};

// Shared memory is read once into a private copy, which is what is converted
// and published: a peer rewriting it afterwards cannot slip invalid bytes, such
// as a flag that is not 0 or 1, past the check. convert returns nullopt for a
// value that is not valid; mark, when given, runs on each valid one first.
template <class Wire, class Value, class Convert>
Expected<std::shared_ptr<StateFeed<Wire, Value>>> openFeed(Expected<::rosa::direct::Reader<Wire>> reader,
                                                           Convert convert,
                                                           std::function<int(const Wire&)> mark = nullptr) {
    if (!reader)
        return tl::make_unexpected(reader.error());
    auto feed = std::make_shared<StateFeed<Wire, Value>>();
    feed->keepAlive = feed->source.view().observe([](const auto&) {}, [] {});
    feed->reader = std::move(*reader);
    auto* raw = feed.get();
    auto listener = feed->reader.listen(
        [raw, convert, mark](::rosa::direct::Lease<Wire> shared) {
            auto local = std::make_unique<Wire>();
            std::memcpy(static_cast<void*>(local.get()), shared.get(), sizeof(Wire));
            auto value = convert(*local);
            if (!value) {
                raw->source.issue(StateIssue(TransportError::kInvalidArgument), raw->source.session());
                return;
            }
            if (mark)
                raw->mark.store(mark(*local), std::memory_order_release);
            raw->source.publish(::rosa::StateSnapshot<Value, StateIssue>::current(std::move(*value)),
                                raw->source.session());
        },
        // Keeps the last value, marked stale with the reason, until the device writes again.
        [raw](const Failure<TransportError>& failure) {
            raw->source.issue(StateIssue(transportReason(failure)), raw->source.session());
        });
    if (!listener)
        return tl::make_unexpected(listener.error());
    feed->listener = std::move(*listener);
    return feed;
}

// A feed per key, shared while any view of it lives. Opened outside the lock;
// when two callers race, the first one stored wins.
template <class Feed>
class SharedFeeds {
   public:
    template <class Open>
    Expected<std::shared_ptr<Feed>> get(const std::string& key, Open open) {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            auto found = feeds_.find(key);
            if (found != feeds_.end())
                if (auto current = found->second.lock())
                    return current;
        }
        auto opened = open();
        if (!opened)
            return tl::make_unexpected(opened.error());
        std::lock_guard<std::mutex> lock(mutex_);
        auto& slot = feeds_[key];
        if (auto current = slot.lock())
            return current;
        for (auto it = feeds_.begin(); it != feeds_.end();)
            it = it->first != key && it->second.expired() ? feeds_.erase(it) : std::next(it);
        slot = *opened;
        return *opened;
    }

    // As get, and kept for the owner's lifetime as well.
    template <class Open>
    Expected<std::shared_ptr<Feed>> keep(const std::string& key, Open open) {
        std::lock_guard<std::mutex> lock(keptMutex_);
        auto found = kept_.find(key);
        if (found != kept_.end())
            return found->second;
        auto feed = get(key, std::move(open));
        if (!feed)
            return feed;
        kept_.emplace(key, *feed);
        return feed;
    }

   private:
    std::mutex mutex_;
    std::map<std::string, std::weak_ptr<Feed>> feeds_;
    std::mutex keptMutex_;
    std::map<std::string, std::shared_ptr<Feed>> kept_;
};

// The current value of a view, waiting at most timeout for the first one to
// arrive; the issue's reason while it is stale or unavailable,
// kDeadlineExceeded when nothing arrived in time.
template <class Value>
Expected<Value> currentValue(const ::rosa::StateView<Value, StateIssue>& view, std::chrono::nanoseconds timeout) {
    // Shared with the callback, so a late one is harmless.
    struct First {
        std::mutex mutex;
        std::condition_variable arrived;
        bool seen{false};
    };
    if (!view.snapshot()) {
        auto first = std::make_shared<First>();
        auto observation = view.observe(
            [first](const auto&) {
                {
                    std::lock_guard<std::mutex> lock(first->mutex);
                    first->seen = true;
                }
                first->arrived.notify_all();
            },
            [] {});
        std::unique_lock<std::mutex> lock(first->mutex);
        first->arrived.wait_until(lock, std::chrono::steady_clock::now() + timeout, [&] { return first->seen; });
    }
    auto snapshot = view.snapshot();
    if (!snapshot)
        return transportFailure(TransportError::kDeadlineExceeded);
    if (snapshot->isCurrent())
        return snapshot->current();
    const auto& issue = snapshot->isStale() ? snapshot->staleValue().issue : snapshot->unavailableValue().issue;
    auto reason = issue.template getIf<TransportError>();
    return transportFailure(reason ? reason->get() : TransportError::kUnavailable);
}

// The latest sample of a device whose status feed marks whether it wrote
// any: an empty Lease without waiting when it did not, otherwise the sample
// from the stream open() opens. The feed's first value is waited for at most
// timeout, and so is the sample.
template <class View, class Feed, class Open>
Expected<::rosa::direct::Lease<View>> latestSample(Feed& feed, std::chrono::nanoseconds timeout, Open open) {
    auto status = currentValue(feed.source.view(), timeout);
    if (!status)
        return tl::make_unexpected(status.error());
    if (feed.mark.load(std::memory_order_acquire) != 1)
        return ::rosa::direct::Lease<View>{};
    return readLatest<View>(open(), timeout);
}

// What a proxy needs to call one device: callMutex guards the rest and
// serializes the calls, which share one reply listener. A device link
// derives from it and adds one client per method.
struct RequestLink {
    std::mutex callMutex;
    RequestSession session;
};

// The request links of a proxy, one per device, each built up as its
// methods are first called: a proxy takes a place only in the services of
// the methods it calls. A link whose host is found gone is dropped and
// rebuilt on next use; onLost hears of it.
template <class Link>
class RequestLinks {
   public:
    // The service name of one of a device's methods, or its readiness event.
    using Name = std::function<std::string(std::string_view device, std::string_view leaf)>;
    using OnLost = std::function<void(std::string_view device)>;

    RequestLinks(Name name, std::string_view readyLeaf, OnLost onLost, std::string_view serviceName = {})
        : name_(std::move(name)), readyLeaf_(readyLeaf), onLost_(std::move(onLost)), serviceName_(serviceName) {
    }

    // Sends a request whose payload is copied in and hands a private copy of
    // the reply to onReply; timeout is also the request's deadline.
    // kUnavailable when the host is not there, kResourceExhausted when its
    // places are taken.
    template <class Payload, class Response, class OnReply>
    auto request(std::string_view device, std::unique_ptr<RequestClient<Payload, Response>> Link::* client,
                 RpcMethodDescriptor method, const Payload& payload, std::chrono::nanoseconds timeout, OnReply onReply)
        -> Expected<decltype(onReply(std::declval<const Response&>()))> {
        auto current = link(device);
        std::lock_guard<std::mutex> lock(current->callMutex);
        auto prepared = prepare(*current, device, (*current).*client, method);
        if (!prepared) {
            if (transportReason(prepared.error()) == TransportError::kUnavailable)
                lost(device, current);
            return tl::make_unexpected(prepared.error());
        }
        return current->session.request(
            *((*current).*client), payload, timeout,
            [&onReply](const Response& shared) {
                auto local = std::make_unique<Response>(shared);
                return onReply(*local);
            },
            [this, device, &current] { lost(device, current); });
    }

   private:
    std::shared_ptr<Link> link(std::string_view device) {
        std::lock_guard<std::mutex> lock(mutex_);
        auto found = links_.find(device);
        if (found != links_.end())
            return found->second;
        return links_.emplace(std::string(device), std::make_shared<Link>()).first->second;
    }

    void lost(std::string_view device, const std::shared_ptr<Link>& stale) {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            auto found = links_.find(device);
            if (found != links_.end() && found->second == stale)
                links_.erase(found);
        }
        if (onLost_)
            onLost_(device);
    }

    // Opens what a call of one method needs, once: the session, the method's
    // client and the request notifier.
    template <class Payload, class Response>
    Expected<void> prepare(Link& link, std::string_view device,
                           std::unique_ptr<RequestClient<Payload, Response>>& client, RpcMethodDescriptor method) {
        if (!link.session.replyListener) {
            auto opened = link.session.open(serviceName_);
            if (!opened)
                return opened;
        }
        if (!client) {
            auto opened = link.session.template openClient<Payload, Response>(name_(device, method), 1, method.name);
            if (!opened)
                return tl::make_unexpected(opened.error());
            client = std::move(*opened);
        }
        if (!link.session.requestNotifier)
            return link.session.openRequestReady(name_(device, readyLeaf_));
        return {};
    }

    const Name name_;
    const std::string readyLeaf_;
    const OnLost onLost_;
    const std::string serviceName_;
    std::mutex mutex_;
    std::map<std::string, std::shared_ptr<Link>, std::less<>> links_;
};

} // namespace rosa::hardware::direct::detail
