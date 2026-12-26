#pragma once

#include "rosa/direct/Dispatcher.h"
#include "rosa/direct/Transport.h"
#include "rosa/direct/spi/TransportBackend.h"

namespace rosa::direct {
class Domain {
   public:
    Domain(Domain&&) noexcept = default;
    Domain& operator=(Domain&& other) noexcept {
        if (this != &other) {
            close();
            backend_ = std::move(other.backend_);
        }
        return *this;
    }
    ~Domain() {
        close();
    }
    [[nodiscard]] static tl::expected<Domain, Error> open(Transport&& transport, const DomainOptions& options = {}) {
        auto backend = detail::TransportAccess::release(std::move(transport));
        Expects(backend);
        auto claimed = backend->claim(options);
        if (!claimed)
            return tl::make_unexpected(claimed.error());
        return Domain(std::move(backend));
    }
    template <class P>
    [[nodiscard]] tl::expected<Publisher<P>, Error> openPublisher(const ChannelName& name,
                                                                  const TopicOptions& options = {},
                                                                  PayloadValidator<P> validator = {}) {
        Expects(backend_);
        if (!options.queueDepth)
            return detail::fail(ErrorReason::kInvalidConfiguration, "queueDepth must be positive");
        if (!options.maxSubscribers)
            return detail::fail(ErrorReason::kInvalidConfiguration, "maxSubscribers must be positive");
        if (!options.maxLeasesPerSubscriber)
            return detail::fail(ErrorReason::kInvalidConfiguration, "maxLeasesPerSubscriber must be positive");
        if (!options.maxLoans || (options.overflowPolicy != OverflowPolicy::kDropOldest &&
                                  options.overflowPolicy != OverflowPolicy::kRejectPublish))
            return detail::fail(ErrorReason::kInvalidConfiguration, "topic capacities or overflowPolicy");
        if (detail::PayloadTraits<P>::dynamic != (options.maxElements > 0))
            return detail::fail(ErrorReason::kInvalidConfiguration, "maxElements incompatible with payload");
        auto endpoint = backend_->openPublisher(name, layout<P>(options.maxElements), options);
        if (!endpoint)
            return tl::make_unexpected(endpoint.error());
        return Publisher<P>(std::move(*endpoint), std::move(validator));
    }
    template <class P>
    [[nodiscard]] tl::expected<Subscriber<P>, Error> openSubscriber(const ChannelName& name,
                                                                    const SubscriberOptions& options = {},
                                                                    PayloadValidator<P> validator = {}) {
        Expects(backend_);
        if (options.historyReplay != HistoryReplay::kNone && options.historyReplay != HistoryReplay::kRetained)
            return detail::fail(ErrorReason::kInvalidConfiguration, "historyReplay");
        auto endpoint = backend_->openSubscriber(name, layout<P>(0), options);
        if (!endpoint)
            return tl::make_unexpected(endpoint.error());
        return Subscriber<P>(std::move(*endpoint), std::move(validator));
    }
    template <class Req, class Rep>
    [[nodiscard]] tl::expected<Client<Req, Rep>, Error> openClient(const ChannelName& name,
                                                                   const ClientOptions& options = {}) {
        Expects(backend_);
        auto endpoint = backend_->openClient(name, layout<Req>(0), layout<Rep>(0), options);
        if (!endpoint)
            return tl::make_unexpected(endpoint.error());
        return Client<Req, Rep>(std::move(*endpoint));
    }
    template <class Req, class Rep>
    [[nodiscard]] tl::expected<Server<Req, Rep>, Error> openServer(const ChannelName& name,
                                                                   const RpcOptions& options = {}) {
        Expects(backend_);
        if (!options.maxClients || !options.maxInFlightPerClient ||
            detail::PayloadTraits<Req>::dynamic != (options.maxRequestElements > 0) ||
            detail::PayloadTraits<Rep>::dynamic != (options.maxResponseElements > 0))
            return detail::fail(ErrorReason::kInvalidConfiguration, "RPC capacities incompatible with payload");
        auto endpoint = backend_->openServer(name, layout<Req>(options.maxRequestElements),
                                             layout<Rep>(options.maxResponseElements), options);
        if (!endpoint)
            return tl::make_unexpected(endpoint.error());
        return Server<Req, Rep>(std::move(*endpoint));
    }
    [[nodiscard]] tl::expected<WaitSet, Error> createWaitSet(const WaitSetOptions& options = {}) {
        Expects(backend_);
        if (!options.maxRegistrations)
            return detail::fail(ErrorReason::kInvalidConfiguration, "maxRegistrations");
        auto wait = backend_->createWaitSet(options);
        if (!wait)
            return tl::make_unexpected(wait.error());
        return WaitSet(std::move(*wait));
    }
    [[nodiscard]] tl::expected<Dispatcher, Error> createDispatcher(const DispatcherOptions& options = {}) {
        Expects(backend_);
        if (!options.workerCount)
            return detail::fail(ErrorReason::kInvalidConfiguration, "workerCount");
        if (!options.waitSet.maxRegistrations)
            return detail::fail(ErrorReason::kInvalidConfiguration, "waitSet.maxRegistrations");
        auto wait = backend_->createWaitSet(options.waitSet);
        if (!wait)
            return tl::make_unexpected(wait.error());
        return Dispatcher(std::move(*wait), options);
    }
    void close() noexcept {
        if (backend_)
            backend_->close();
    }

   private:
    explicit Domain(std::shared_ptr<spi::TransportBackend> backend) : backend_(std::move(backend)) {
    }
    template <class P>
    static spi::LayoutSpec layout(uint64_t bound) {
        return detail::PayloadTraits<P>::layout(bound);
    }
    std::shared_ptr<spi::TransportBackend> backend_;
};
} // namespace rosa::direct
