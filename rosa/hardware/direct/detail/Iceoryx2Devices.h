#pragma once

#include <stddef.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstring>
#include <functional>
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
#include "rosa/direct/Lease.h"
#include "rosa/hardware/detail/StatePublisher.h"
#include "rosa/hardware/direct/DirectChannel.h"
#include "rosa/hardware/direct/detail/DirectDirectory.h"
#include "rosa/hardware/direct/detail/DirectRuntime.h"
#include "rosa/hardware/direct/detail/Iceoryx2Requests.h"
#include "rosa/hardware/direct/detail/LatestSample.h"

// The client half shared by the direct device proxies (cameras, 2D lidars,
// IMUs, the chassis): discovery through DirectDirectory, descriptions
// cached until a host is found gone, one listening per state shared by its
// views, the latest sample of a history-1 stream, and request links whose
// clients open on a method's first call.
namespace rosa::hardware::direct::detail {

template <class Value>
using Expected = tl::expected<Value, ::rosa::ErrorInfo<::rosa::remote::TransportError>>;
using StateError = ::rosa::remote::TransportError;
using StateFault = ::rosa::ErrorInfo<StateError>;

// The devices of one family whose host is actively serving: DirectDirectory
// enumerates active channels with the family prefix and info suffix.
template <class InfoWire>
class DeviceDirectory {
   public:
    DeviceDirectory(std::string_view prefix, std::string_view infoLeaf, size_t maxIdLength)
        : prefix_(prefix), suffix_("/" + std::string(infoLeaf)), maxIdLength_(maxIdLength) {
    }

    // Sorted, without duplicates.
    Expected<std::vector<std::string>> list() {
        auto domain = sharedDirectDomain();
        if (!domain)
            return tl::make_unexpected(domain.error());
        auto listed = DirectDirectory::list(**domain, prefix_);
        std::vector<std::string> ids;
        for (const auto& name : listed) {
            if (name.size() <= prefix_.size() + suffix_.size() || name.compare(0, prefix_.size(), prefix_) != 0 ||
                name.compare(name.size() - suffix_.size(), suffix_.size(), suffix_) != 0)
                continue;
            auto id = name.substr(prefix_.size(), name.size() - prefix_.size() - suffix_.size());
            if (id.find('/') == std::string::npos && id.size() <= maxIdLength_)
                ids.push_back(std::move(id));
        }
        std::sort(ids.begin(), ids.end());
        ids.erase(std::unique(ids.begin(), ids.end()), ids.end());
        return ids;
    }

   private:
    const std::string prefix_;
    const std::string suffix_;
    const size_t maxIdLength_;
};

// The descriptions the devices' hosts publish, each read once into private
// memory and converted before it is trusted, and cached per device until its
// host is found gone, so that ids can be checked without a round trip.
template <class InfoWire, class Info>
class DeviceInfos {
   public:
    using Open = std::function<Expected<::rosa::hardware::direct::Reader<InfoWire>>(std::string_view device)>;
    // nullopt for a description that is malformed or of another device.
    using Convert = std::function<tl::optional<Info>(const InfoWire& wire, std::string_view device)>;

    DeviceInfos(Open open, Convert convert, std::chrono::nanoseconds timeout)
        : open_(std::move(open)), convert_(std::move(convert)), timeout_(timeout) {
    }

    // A fresh read; nullopt when the device is not there.
    Expected<tl::optional<Info>> read(std::string_view device) {
        auto reader = open_(device);
        if (!reader) {
            if (transportReason(reader.error()) != StateError::kDisconnected)
                return tl::make_unexpected(reader.error());
            forget(device);
            return tl::optional<Info>{};
        }
        return receive(device, *reader, std::chrono::steady_clock::now() + timeout_);
    }

    // Fresh reads of several devices; devices gone since are left out.
    Expected<std::vector<Info>> list(const std::vector<std::string>& devices) {
        std::vector<std::pair<std::string, ::rosa::hardware::direct::Reader<InfoWire>>> readers;
        for (const auto& device : devices) {
            auto reader = open_(device);
            if (reader)
                readers.emplace_back(device, std::move(*reader));
            else if (transportReason(reader.error()) != StateError::kDisconnected)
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

    // The description of a device that must be there: kDisconnected otherwise.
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
            return transportFailure(StateError::kDisconnected);
        return std::move(**info);
    }

    void forget(std::string_view device) {
        std::lock_guard<std::mutex> lock(mutex_);
        auto found = infos_.find(device);
        if (found != infos_.end())
            infos_.erase(found);
    }

   private:
    Expected<tl::optional<Info>> receive(std::string_view device, ::rosa::hardware::direct::Reader<InfoWire>& reader,
                                         std::chrono::steady_clock::time_point deadline) {
        tl::optional<::rosa::direct::Lease<InfoWire>> lease;
        auto retained = reader.latestRetained();
        if (retained && *retained) {
            lease.emplace(std::move(**retained));
        } else {
            auto shared = reader.read(remainingUntil(deadline));
            if (!shared) {
                if (transportReason(shared.error()) != StateError::kDisconnected)
                    return tl::make_unexpected(shared.error());
                forget(device);
                return tl::optional<Info>{};
            }
            lease.emplace(std::move(*shared));
        }
        auto local = std::make_unique<InfoWire>();
        std::memcpy(static_cast<void*>(local.get()), lease->get(), sizeof(InfoWire));
        auto info = convert_(*local, device);
        if (!info)
            return transportFailure(StateError::kProtocol);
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
    ::rosa::hardware::detail::StatePublisher<Value, StateError> source;
    // What the owner's mark function took from the latest valid value; -1 until the first.
    std::atomic<int> mark{-1};
    ::rosa::hardware::direct::Reader<Wire> reader;
    ::rosa::hardware::direct::Listener listener;
};

template <class Wire, class Value, class Convert>
Expected<std::shared_ptr<StateFeed<Wire, Value>>> openFeed(Expected<::rosa::hardware::direct::Reader<Wire>> reader,
                                                           Convert convert,
                                                           std::function<int(const Wire&)> mark = nullptr) {
    if (!reader)
        return tl::make_unexpected(reader.error());
    auto feed = std::make_shared<StateFeed<Wire, Value>>();
    feed->reader = std::move(*reader);
    auto* raw = feed.get();
    auto listener = feed->reader.listen(
        [raw, convert, mark](::rosa::direct::Lease<Wire> shared) {
            auto local = std::make_unique<Wire>();
            std::memcpy(static_cast<void*>(local.get()), shared.get(), sizeof(Wire));
            auto value = convert(*local);
            if (!value) {
                raw->source.reportFault(StateFault(StateError::kProtocol));
                return;
            }
            if (mark)
                raw->mark.store(mark(*local), std::memory_order_release);
            raw->source.publish(::rosa::StateSnapshot<Value, StateError>::current(std::move(*value)));
        },
        // Keeps the last value, marked stale with the reason, until the device writes again.
        [raw](const StateFault& failure) { raw->source.reportFault(StateFault(transportReason(failure))); });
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
// kTimeout when nothing arrived in time.
template <class Value>
Expected<Value> currentValue(const ::rosa::StateView<Value, StateError>& view, std::chrono::nanoseconds timeout) {
    struct First {
        std::mutex mutex;
        std::condition_variable arrived;
        bool seen{false};
    };
    if (!view.snapshot()) {
        auto first = std::make_shared<First>();
        auto observation = view.subscribe(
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
        return transportFailure(StateError::kTimeout);
    if (snapshot->isCurrent())
        return snapshot->current();
    const auto& fault = snapshot->isStale() ? snapshot->stale().fault() : snapshot->faulted().fault();
    auto reason = fault.template getIf<StateError>();
    return transportFailure(reason ? *reason : StateError::kDisconnected);
}

// The latest sample of a device whose status feed marks whether it wrote
// any: an empty Lease without waiting when it did not, otherwise the retained
// sample from the stream open() opens.
template <class View, class Feed, class Open>
Expected<::rosa::direct::Lease<View>> latestSample(Feed& feed, std::chrono::nanoseconds timeout, Open open) {
    auto status = currentValue(feed.source.view(), timeout);
    if (!status)
        return tl::make_unexpected(status.error());
    if (feed.mark.load(std::memory_order_acquire) != 1)
        return DirectChannelAccess::emptyLease<View>();
    return readLatest<View>(open(), timeout);
}

// What a proxy needs to call one device: callMutex guards the rest.
struct RequestLink {
    std::mutex callMutex;
    RequestSession session;
};

// The request links of a proxy, one per device, each built up as its methods
// are first called.
template <class Link>
class RequestLinks {
   public:
    using Name = std::function<std::string(std::string_view device, std::string_view leaf)>;
    using OnLost = std::function<void(std::string_view device)>;

    RequestLinks(Name name, OnLost onLost, std::string_view serviceName = {})
        : name_(std::move(name)), onLost_(std::move(onLost)), serviceName_(serviceName) {
    }

    template <class Payload, class Response, class OnReply>
    auto request(std::string_view device, std::unique_ptr<RequestClient<Payload, Response>> Link::* client,
                 RpcMethodDescriptor method, const Payload& payload, std::chrono::nanoseconds timeout, OnReply onReply)
        -> Expected<decltype(onReply(std::declval<const Response&>()))> {
        auto current = link(device);
        std::lock_guard<std::mutex> lock(current->callMutex);
        auto prepared = prepare(*current, device, (*current).*client, method);
        if (!prepared) {
            if (transportReason(prepared.error()) == StateError::kDisconnected)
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

    template <class Payload, class Response>
    Expected<void> prepare(Link& link, std::string_view device,
                           std::unique_ptr<RequestClient<Payload, Response>>& client, RpcMethodDescriptor method) {
        if (!link.session.isOpen()) {
            auto opened = link.session.open(serviceName_);
            if (!opened)
                return opened;
        }
        if (!client) {
            auto opened = link.session.template openClient<Payload, Response>(name_(device, method), method.name);
            if (!opened)
                return tl::make_unexpected(opened.error());
            client = std::move(*opened);
        }
        return {};
    }

    const Name name_;
    const OnLost onLost_;
    const std::string serviceName_;
    std::mutex mutex_;
    std::map<std::string, std::shared_ptr<Link>, std::less<>> links_;
};

} // namespace rosa::hardware::direct::detail
