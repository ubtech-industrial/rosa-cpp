#pragma once

#include <stdint.h>

#include <array>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "rosa/hardware/direct/Joint.h"

// Transport-independent joint selection and validation, shared by the proxy
// (which learns the device order by asking) and the servant (which owns it).
namespace rosa::hardware::direct::detail {

// Gives adapters write access to the views' private bindings.
class JointStatesBinder {
   public:
    static void bind(JointStates& view, const JointStateGroup& group, gsl::span<const uint8_t> indices) noexcept {
        view.bind(group, indices);
    }
};
class JointTargetsBinder {
   public:
    static void bind(JointTargets& view, gsl::span<JointTarget> targets) noexcept {
        view.targets_ = targets;
    }
};

// Unique, non-empty ids that fit a JointId.
inline bool validJointIds(gsl::span<const std::string_view> ids) {
    if (ids.size() > kMaxJoints)
        return false;
    for (size_t i = 0; i < ids.size(); ++i) {
        if (ids[i].empty() || ids[i].size() > kMaxJointIdLength)
            return false;
        for (size_t j = 0; j < i; ++j)
            if (ids[i] == ids[j])
                return false;
    }
    return true;
}

// A non-empty device joint list: valid ids, at most kMaxJoints.
inline bool validDeviceJoints(const std::vector<std::string>& ids) {
    std::vector<std::string_view> views(ids.begin(), ids.end());
    return !ids.empty() && validJointIds(views);
}

// 1..kMaxJoints valid targets with unique joint ids.
inline bool validTargets(gsl::span<const JointTarget> targets) {
    if (targets.empty() || targets.size() > kMaxJoints)
        return false;
    for (size_t i = 0; i < targets.size(); ++i) {
        if (!targets[i].valid())
            return false;
        for (size_t j = 0; j < i; ++j)
            if (targets[i].jointId == targets[j].jointId)
                return false;
    }
    return true;
}

// Selected indices into the device order, checked against every group so a
// device that restarted with another layout is detected instead of misread.
struct JointSelection {
    bool all{true};
    std::vector<uint8_t> indices;
    std::vector<JointId> expected;
    std::array<uint8_t, kMaxJoints> identity{};
};

// nullptr when a requested id is invalid, duplicated or not in the device.
inline std::shared_ptr<const JointSelection> selectJoints(const std::vector<std::string>& device,
                                                          gsl::span<const std::string_view> requested) {
    if (!validJointIds(requested))
        return nullptr;
    auto selection = std::make_shared<JointSelection>();
    for (size_t i = 0; i < selection->identity.size(); ++i)
        selection->identity[i] = static_cast<uint8_t>(i);
    selection->all = requested.empty();
    for (const auto& id : requested) {
        size_t index = 0;
        while (index < device.size() && device[index] != id)
            ++index;
        if (index == device.size())
            return nullptr;
        selection->indices.push_back(static_cast<uint8_t>(index));
        selection->expected.emplace_back(id);
    }
    return selection;
}

// Binds view to the selected joints of group, or returns nullptr to drop it.
inline const JointStates* mapStates(const JointSelection& selection, const JointStateGroup& group, JointStates& view) {
    if (!group.valid())
        return nullptr;
    gsl::span<const uint8_t> indices;
    if (selection.all) {
        indices = gsl::span<const uint8_t>(selection.identity.data(), group.states.size());
    } else {
        for (size_t i = 0; i < selection.indices.size(); ++i) {
            const auto index = selection.indices[i];
            if (index >= group.states.size() || group.states[index].jointId != selection.expected[i])
                return nullptr;
        }
        indices = gsl::span<const uint8_t>(selection.indices.data(), selection.indices.size());
    }
    JointStatesBinder::bind(view, group, indices);
    return &view;
}

} // namespace rosa::hardware::direct::detail
