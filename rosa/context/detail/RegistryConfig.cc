#include "rosa/context/detail/RegistryConfig.h"

#include <cstdlib>
#include <toml++/toml.hpp>
#include <utility>

namespace rosa::context::detail {
namespace {

::tl::expected<::std::string, ::rosa::InitFailure> invalidArgument(::std::string message) {
    return ::tl::make_unexpected(::rosa::InitFailure(::rosa::InitError::kInvalidArgument, 0, ::std::move(message)));
}

::tl::expected<::std::string, ::rosa::InitFailure> internalError(::std::string message) {
    return ::tl::make_unexpected(::rosa::InitFailure(::rosa::InitError::kInternal, 0, ::std::move(message)));
}

} // namespace

::tl::expected<::std::string, ::rosa::InitFailure> readRegistryAddress(::std::string path) {
    if (path == kRegistryConfigPath) {
        if (const auto* configuredPath = ::std::getenv("ROSA_REGISTRY_CONFIG")) {
            if (*configuredPath != '\0') {
                path = configuredPath;
            }
        }
    }
    if (path.empty()) {
        return invalidArgument("the registry config path cannot be empty");
    }

    ::toml::table table;
    try {
        table = ::toml::parse_file(path);
    } catch (const ::toml::parse_error& error) {
        return internalError(::std::string("the registry config ") + path + " cannot be parsed: " + error.what());
    } catch (const ::std::exception& error) {
        return internalError(::std::string("the registry config ") + path + " cannot be read: " + error.what());
    }

    const auto* registry = table.get_as<::toml::table>("registry");
    if (registry == nullptr) {
        return invalidArgument("the registry config " + path + " has no [registry] table");
    }
    const auto* address = registry->get_as<::std::string>("address");
    if (address == nullptr || address->get().empty()) {
        return invalidArgument("the registry config " + path + " has no [registry] address");
    }
    return ::std::string{**address};
}

} // namespace rosa::context::detail
