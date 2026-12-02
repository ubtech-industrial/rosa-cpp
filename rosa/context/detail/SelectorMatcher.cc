#include "rosa/context/detail/SelectorMatcher.h"

#include <algorithm>
#include <optional>
#include <string_view>

namespace rosa::context::detail {
namespace {

bool contains(const ::std::vector<::std::string>& values, const ::std::string& value) {
    return ::std::find(values.begin(), values.end(), value) != values.end();
}

} // namespace

bool selectorCompatible(const ServiceSelector& selector, const ::rosa::service::ServiceKey& bindingKey,
                        ::std::string* reason) {
    if (!selector.valid()) {
        if (reason)
            *reason = "selector contains an empty or repeated condition";
        return false;
    }
    if (selector.namespaces() && !contains(*selector.namespaces(), bindingKey.ns)) {
        if (reason)
            *reason = "selector namespace cannot widen the service binding";
        return false;
    }
    if (selector.services() && !contains(*selector.services(), bindingKey.name)) {
        if (reason)
            *reason = "selector service cannot widen the service binding";
        return false;
    }
    return true;
}

bool selectorMatches(const ServiceSelector& selector, const ResolvedService& service) {
    if (selector.namespaces() && !contains(*selector.namespaces(), service.key.ns)) {
        return false;
    }
    if (selector.services() && !contains(*selector.services(), service.key.name)) {
        return false;
    }
    if (selector.instances()) {
        if (service.key.instance.empty() || !contains(*selector.instances(), service.key.instance)) {
            return false;
        }
    }
    for (const auto& condition : selector.attributes()) {
        const auto found = service.descriptor.attributes.find(condition.first);
        if (found == service.descriptor.attributes.end() || !contains(condition.second, found->second)) {
            return false;
        }
    }
    return true;
}

} // namespace rosa::context::detail
