#pragma once

#include <rosa/behavior/SkillFactory.h>
#include <rosa/behavior/detail/SkillFactoryRegistry.h>

#include <tuple>
#include <type_traits>
#include <utility>

namespace rosa::behavior::detail {

// Own a reusable snapshot of construction arguments. A const tuple prevents
// moving dependencies out of the factory on the first execution.
template <typename T, typename... Args>
SharedSkillFactoryRegistration makeSkillRegistration(Args&&... args) {
    static_assert(std::is_base_of_v<Skill, T>, "registered types must derive from Skill");
    static_assert((std::is_copy_constructible_v<std::decay_t<Args>> && ...),
                  "Skill factory arguments must be copyable; use shared_ptr for shared dependencies");
    return {SkillFactory<T>::key(), SkillFactory<T>::metadata(),
            [arguments = std::make_tuple(std::forward<Args>(args)...)](std::shared_ptr<const SkillMetadata> metadata) {
                return std::apply(
                    [&](const auto&... values) -> std::shared_ptr<Skill> {
                        return SkillFactory<T>::create(std::move(metadata), values...);
                    },
                    arguments);
            }};
}

} // namespace rosa::behavior::detail
