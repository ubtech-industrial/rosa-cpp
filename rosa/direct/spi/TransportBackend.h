#pragma once

#include <gsl/assert>

#include "rosa/direct/Options.h"
#include "rosa/direct/Transport.h"
#include "rosa/direct/spi/ChannelBackend.h"
#include "rosa/direct/spi/LayoutSpec.h"

namespace rosa::direct::spi {
class TransportBackend {
   public:
    virtual ~TransportBackend() = default;
    virtual std::string_view name() const noexcept = 0;
    virtual tl::expected<void, Error> claim(const DomainOptions& options = {}) noexcept = 0;
    virtual tl::expected<std::shared_ptr<PublisherBackend>, Error> openPublisher(const ChannelName&, const LayoutSpec&,
                                                                                 const TopicOptions&) = 0;
    virtual tl::expected<std::shared_ptr<SubscriberBackend>, Error> openSubscriber(const ChannelName&,
                                                                                   const LayoutSpec&,
                                                                                   const SubscriberOptions&) = 0;
    virtual tl::expected<std::shared_ptr<ClientBackend>, Error> openClient(const ChannelName&, const LayoutSpec&,
                                                                           const LayoutSpec&, const ClientOptions&) = 0;
    virtual tl::expected<std::shared_ptr<ServerBackend>, Error> openServer(const ChannelName&, const LayoutSpec&,
                                                                           const LayoutSpec&, const RpcOptions&) = 0;
    virtual tl::expected<std::shared_ptr<WaitSetBackend>, Error> createWaitSet(const WaitSetOptions& options = {}) = 0;
    virtual void close() noexcept = 0;
};
} // namespace rosa::direct::spi

namespace rosa::direct::detail {
struct TransportAccess {
    static Transport wrap(std::shared_ptr<spi::TransportBackend> backend) noexcept {
        return Transport(std::move(backend));
    }
    static std::shared_ptr<spi::TransportBackend> release(Transport&& transport) noexcept {
        return std::move(transport.backend_);
    }
};
} // namespace rosa::direct::detail

namespace rosa::direct::spi {
[[nodiscard]] inline Transport makeTransport(std::shared_ptr<TransportBackend> backend) noexcept {
    Expects(backend);
    return detail::TransportAccess::wrap(std::move(backend));
}
} // namespace rosa::direct::spi
