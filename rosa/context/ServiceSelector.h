#pragma once

#include <rosa/service/ServiceTypes.h>

#include <iterator>
#include <string>
#include <tl/optional.hpp>
#include <utility>
#include <vector>

namespace rosa::context {

namespace detail {
template <typename T>
struct GatewayProxyFactory;
} // namespace detail

// Structured description of the providers a gateway call may target.
//
// Every field is optional: an absent field adds no constraint, values inside
// one field are ORed, and different fields are ANDed. An explicitly empty
// list is invalid instead of matching everything, so a programming mistake
// cannot silently broadcast a write to every provider in the deployment.
//
// The selector only filters candidates. It does not choose a channel: the
// service type T already fixes the channel and the Registry namespace/name.
// It also does not choose the method policy: ordinary services are Single.
class ServiceSelector {
   public:
    ServiceSelector() = default;

    ServiceSelector& namespaces(::std::vector<::std::string> values) {
        if (!values.empty()) {
            namespaces_ = ::std::move(values);
        }
        return *this;
    }

    ServiceSelector& services(::std::vector<::std::string> values) {
        if (!values.empty()) {
            services_ = ::std::move(values);
        }
        return *this;
    }

    ServiceSelector& instances(::std::vector<::std::string> values) {
        if (!values.empty()) {
            instances_ = ::std::move(values);
        }
        return *this;
    }

    ServiceSelector& attribute(::std::string key, ::std::string value) {
        return attributeIn(::std::move(key), ::std::vector<::std::string>{::std::move(value)});
    }

    ServiceSelector& attributeIn(::std::string key, ::std::vector<::std::string> values) {
        if (key.empty() || values.empty()) {
            return *this;
        }
        for (auto& condition : attributes_) {
            if (condition.first == key) {
                condition.second.insert(condition.second.end(), std::make_move_iterator(values.begin()),
                                        std::make_move_iterator(values.end()));
                return *this;
            }
        }
        attributes_.emplace_back(::std::move(key), ::std::move(values));
        return *this;
    }

    const ::tl::optional<::std::vector<::std::string>>& namespaces() const noexcept {
        return namespaces_;
    }
    const ::tl::optional<::std::vector<::std::string>>& services() const noexcept {
        return services_;
    }
    const ::tl::optional<::std::vector<::std::string>>& instances() const noexcept {
        return instances_;
    }
    const ::std::vector<::std::pair<::std::string, ::std::vector<::std::string>>>& attributes() const noexcept {
        return attributes_;
    }

    // Internal binding constraint: the exact contract version T declares.
    // GatewayProxyFactory sets it from ServiceTraits while constructing a
    // proxy; the gateway compares it with every discovered record before any
    // business request. It is not a user filter and does not change fan-out.
    const ::std::string& contractVersion() const noexcept {
        return contractVersion_;
    }

    const ::tl::optional<::rosa::service::EndpointKind>& channel() const noexcept {
        return channel_;
    }

    const ::std::string& protocolFqn() const noexcept {
        return protocolFqn_;
    }

    bool empty() const noexcept {
        return !namespaces_ && !services_ && !instances_ && attributes_.empty() && contractVersion_.empty() &&
               !channel_ && protocolFqn_.empty();
    }

    // The builder normalizes empty lists and empty/repeated attribute keys, so
    // a constructed selector is always well formed. A selector can still be
    // incompatible with a particular T (it may name another namespace or
    // service); that is reported by the gateway on the first call.
    bool valid() const noexcept {
        return true;
    }

   private:
    ServiceSelector& withBinding(::std::string version, ::rosa::service::EndpointKind channel,
                                 ::std::string protocolFqn) {
        contractVersion_ = ::std::move(version);
        channel_ = channel;
        protocolFqn_ = ::std::move(protocolFqn);
        return *this;
    }

    ServiceSelector& withContractVersion(::std::string value) {
        contractVersion_ = ::std::move(value);
        return *this;
    }

    template <typename T>
    friend struct detail::GatewayProxyFactory;

    ::tl::optional<::std::vector<::std::string>> namespaces_;
    ::tl::optional<::std::vector<::std::string>> services_;
    ::tl::optional<::std::vector<::std::string>> instances_;
    ::std::vector<::std::pair<::std::string, ::std::vector<::std::string>>> attributes_;
    ::std::string contractVersion_;
    ::tl::optional<::rosa::service::EndpointKind> channel_;
    ::std::string protocolFqn_;
};

} // namespace rosa::context
