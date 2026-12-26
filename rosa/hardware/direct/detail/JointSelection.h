#pragma once

#include <stdint.h>

#include <array>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "rosa/hardware/direct/Joint.h"

// Transport-independent joint selection and validation, shared by the proxy
// (which learns the device order from the info stream) and the servant.
namespace rosa::hardware::direct::detail {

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

inline bool validDeviceJoints(const std::vector<std::string>& ids) {
    std::vector<std::string_view> views(ids.begin(), ids.end());
    return !ids.empty() && validJointIds(views);
}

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

struct JointSelection {
    bool all{true};
    std::vector<uint8_t> indices;
    std::vector<JointId> expected;
    std::array<uint8_t, kMaxJoints> identity{};
};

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
        JointId expectedId;
        (void)expectedId.tryAssign(id);
        selection->expected.push_back(expectedId);
    }
    return selection;
}

inline const JointStates* mapStates(const JointSelection& selection, const JointStateGroup& group, JointStates& view) {
    if (!group.valid())
        return nullptr;
    gsl::span<const uint8_t> indices;
    if (selection.all) {
        indices = gsl::span<const uint8_t>(selection.identity.data(), group.joints.size());
    } else {
        for (size_t i = 0; i < selection.indices.size(); ++i) {
            const auto index = selection.indices[i];
            if (index >= group.joints.size() || group.joints[index].jointId != selection.expected[i])
                return nullptr;
        }
        indices = gsl::span<const uint8_t>(selection.indices.data(), selection.indices.size());
    }
    JointStatesBinder::bind(view, group, indices);
    return &view;
}

} // namespace rosa::hardware::direct::detail
