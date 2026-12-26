#pragma once

#include <stddef.h>
#include <stdint.h>

#include <array>
#include <chrono>
#include <gsl/span>
#include <initializer_list>
#include <iterator>
#include <memory>
#include <string>
#include <string_view>
#include <tl/expected.hpp>
#include <tl/optional.hpp>
#include <type_traits>
#include <unordered_set>
#include <vector>

#include "rosa/ErrorHandling.h"
#include "rosa/direct/Layout.h"
#include "rosa/direct/Payload.h"
#include "rosa/hardware/direct/Common.h"
#include "rosa/hardware/direct/DirectChannel.h"
#include "rosa/remote/TransportError.h"

// On-board joint control with zero-copy states and targets in transport-owned
// shared memory. Same vocabulary as rosa/hardware/Joint.h (the cross-board RPC
// contract), without depending on it.
namespace rosa::hardware::direct {

namespace detail {
class JointStatesBinder;
class JointTargetsBinder;
} // namespace detail

inline constexpr size_t kMaxJointIdLength = 48;
inline constexpr size_t kMaxJointGroupIdLength = 48;
inline constexpr size_t kMaxJoints = 32;
inline constexpr size_t kMaxJointGroups = 16;

using JointId = ::rosa::direct::InlineString<kMaxJointIdLength>;
using JointGroupId = ::rosa::direct::InlineString<kMaxJointGroupIdLength>;

// Same names and values as in rosa/hardware/Joint.h; checked by the contract tests.
enum class JointDriveState {
    kDisabled = 0,
    kEnabled = 1,
    kSafetyStopActive = 2,
    kFaulted = 3,
};
inline constexpr std::string_view toString(JointDriveState value) noexcept {
    switch (value) {
    case JointDriveState::kDisabled:
        return "Disabled";
    case JointDriveState::kEnabled:
        return "Enabled";
    case JointDriveState::kSafetyStopActive:
        return "SafetyStopActive";
    case JointDriveState::kFaulted:
        return "Faulted";
    }
    return {};
}

enum class JointControlMode {
    kPosition = 0,
    kVelocity = 1,
    kEffort = 2,
};
inline constexpr std::string_view toString(JointControlMode value) noexcept {
    switch (value) {
    case JointControlMode::kPosition:
        return "Position";
    case JointControlMode::kVelocity:
        return "Velocity";
    case JointControlMode::kEffort:
        return "Effort";
    }
    return {};
}

enum class JointHomingState {
    kNotRequired = 0,
    kUnhomed = 1,
    kHoming = 2,
    kHomed = 3,
};
inline constexpr std::string_view toString(JointHomingState value) noexcept {
    switch (value) {
    case JointHomingState::kNotRequired:
        return "NotRequired";
    case JointHomingState::kUnhomed:
        return "Unhomed";
    case JointHomingState::kHoming:
        return "Homing";
    case JointHomingState::kHomed:
        return "Homed";
    }
    return {};
}

enum class JointType {
    kRevolute = 0,
    kPrismatic = 1,
    kContinuous = 2,
};
inline constexpr std::string_view toString(JointType value) noexcept {
    switch (value) {
    case JointType::kRevolute:
        return "Revolute";
    case JointType::kPrismatic:
        return "Prismatic";
    case JointType::kContinuous:
        return "Continuous";
    }
    return {};
}

enum class JointControlError {
    kJointNotFound = 0,
    kGroupNotFound = 1,
    kInvalidTarget = 2,
    kInvalidWatchdogTimeout = 3,
    kUnsupportedControlMode = 4,
    kParameterOutOfRange = 5,
    kNotHomed = 6,
    kHomingInProgress = 7,
    kDisabled = 8,
    kHardwareFault = 9,
    kSafetyStopActive = 10,
    kControlConflict = 11,
    kUnknown = 12,
};
inline constexpr std::string_view toString(JointControlError value) noexcept {
    switch (value) {
    case JointControlError::kJointNotFound:
        return "JointNotFound";
    case JointControlError::kGroupNotFound:
        return "GroupNotFound";
    case JointControlError::kInvalidTarget:
        return "InvalidTarget";
    case JointControlError::kInvalidWatchdogTimeout:
        return "InvalidWatchdogTimeout";
    case JointControlError::kUnsupportedControlMode:
        return "UnsupportedControlMode";
    case JointControlError::kParameterOutOfRange:
        return "ParameterOutOfRange";
    case JointControlError::kNotHomed:
        return "NotHomed";
    case JointControlError::kHomingInProgress:
        return "HomingInProgress";
    case JointControlError::kDisabled:
        return "Disabled";
    case JointControlError::kHardwareFault:
        return "HardwareFault";
    case JointControlError::kSafetyStopActive:
        return "SafetyStopActive";
    case JointControlError::kControlConflict:
        return "ControlConflict";
    case JointControlError::kUnknown:
        return "Unknown";
    }
    return {};
}

struct JointPositionLimits {
    double minPosition{};
    double maxPosition{};
};

struct JointDescriptor {
    std::string jointId{};
    JointType jointType{};
    std::unordered_set<JointControlMode> supportedControlModes{};
    ::tl::optional<JointPositionLimits> positionLimits{};
    double maxVelocity{};
    double maxEffort{};
};

struct JointGroupDescriptor {
    std::string groupId{};
    std::chrono::nanoseconds defaultWatchdogTimeout{};
    std::vector<JointDescriptor> joints{};
};

// Combined drive status, homing readiness, and measured motion state of one joint.
struct JointState {
    JointId jointId{};
    JointDriveState driveState{};
    bool moving{};
    ::rosa::direct::InlineOptional<JointControlMode> activeControlMode{};
    JointHomingState homingState{};
    double position{};
    ::rosa::direct::InlineOptional<double> velocity{};
    ::rosa::direct::InlineOptional<double> effort{};

    bool valid() const noexcept;
};

// One sampled snapshot of all joints of one device in transport memory.
struct JointStateGroup {
    JointStateGroup() noexcept {
    }
    uint64_t sequence{};
    Uptime sampledAt{};
    ::rosa::direct::InlineVector<JointState, kMaxJoints> joints{};

    const JointState* find(std::string_view jointId) const noexcept;
    bool valid() const noexcept;
};

// Random-access zero-copy view over selected joints of a JointStateGroup.
class JointStatesView {
   public:
    class Iterator {
       public:
        using iterator_category = std::random_access_iterator_tag;
        using value_type = JointState;
        using difference_type = ptrdiff_t;
        using pointer = const JointState*;
        using reference = const JointState&;

        Iterator() = default;
        reference operator*() const noexcept {
            return states_[*index_];
        }
        pointer operator->() const noexcept {
            return &states_[*index_];
        }
        reference operator[](difference_type n) const noexcept {
            return states_[index_[n]];
        }
        Iterator& operator++() noexcept {
            ++index_;
            return *this;
        }
        Iterator operator++(int) noexcept {
            Iterator copy(*this);
            ++index_;
            return copy;
        }
        Iterator& operator--() noexcept {
            --index_;
            return *this;
        }
        Iterator operator--(int) noexcept {
            Iterator copy(*this);
            --index_;
            return copy;
        }
        Iterator& operator+=(difference_type n) noexcept {
            index_ += n;
            return *this;
        }
        Iterator& operator-=(difference_type n) noexcept {
            index_ -= n;
            return *this;
        }
        friend Iterator operator+(Iterator it, difference_type n) noexcept {
            return it += n;
        }
        friend Iterator operator+(difference_type n, Iterator it) noexcept {
            return it += n;
        }
        friend Iterator operator-(Iterator it, difference_type n) noexcept {
            return it -= n;
        }
        friend difference_type operator-(Iterator a, Iterator b) noexcept {
            return a.index_ - b.index_;
        }
        friend bool operator==(Iterator a, Iterator b) noexcept {
            return a.index_ == b.index_;
        }
        friend bool operator!=(Iterator a, Iterator b) noexcept {
            return a.index_ != b.index_;
        }
        friend bool operator<(Iterator a, Iterator b) noexcept {
            return a.index_ < b.index_;
        }
        friend bool operator<=(Iterator a, Iterator b) noexcept {
            return a.index_ <= b.index_;
        }
        friend bool operator>(Iterator a, Iterator b) noexcept {
            return a.index_ > b.index_;
        }
        friend bool operator>=(Iterator a, Iterator b) noexcept {
            return a.index_ >= b.index_;
        }

       private:
        friend class JointStatesView;
        Iterator(const JointState* states, const uint8_t* index) noexcept : states_(states), index_(index) {
        }
        const JointState* states_{nullptr};
        const uint8_t* index_{nullptr};
    };

    JointStatesView() = default;
    size_t size() const noexcept {
        return count_;
    }
    bool empty() const noexcept {
        return count_ == 0;
    }
    const JointState& operator[](size_t i) const noexcept {
        return states_[indices_[i]];
    }
    Iterator begin() const noexcept {
        return Iterator(states_, indices_.data());
    }
    Iterator end() const noexcept {
        return Iterator(states_, indices_.data() + count_);
    }
    const JointState* find(std::string_view jointId) const noexcept {
        for (const auto& state : *this)
            if (state.jointId.view() == jointId)
                return &state;
        return nullptr;
    }

   private:
    friend struct JointStates;
    JointStatesView(const JointState* states, gsl::span<const uint8_t> indices) noexcept
        : states_(states), count_(indices.size() <= kMaxJoints ? indices.size() : kMaxJoints) {
        for (size_t i = 0; i < count_; ++i)
            indices_[i] = indices[i];
    }
    const JointState* states_{nullptr};
    std::array<uint8_t, kMaxJoints> indices_{};
    size_t count_{0};
};

// One zero-copy snapshot of selected joints (counterpart to JointStatesSnapshot).
struct JointStates {
    uint64_t sequence{};
    Uptime sampledAt{};
    JointStatesView joints{};

    const JointState* find(std::string_view jointId) const noexcept {
        return joints.find(jointId);
    }

   private:
    friend class detail::JointStatesBinder;
    void bind(const JointStateGroup& group, gsl::span<const uint8_t> indices) noexcept {
        sequence = group.sequence;
        sampledAt = group.sampledAt;
        joints = JointStatesView(group.joints.view().data(), indices);
    }
};

// One control target in transport memory (units follow JointDescriptor::jointType).
struct JointTarget {
    JointId jointId{};
    JointControlMode mode{JointControlMode::kPosition};
    ::rosa::direct::InlineOptional<double> position{};
    ::rosa::direct::InlineOptional<double> velocity{};
    ::rosa::direct::InlineOptional<double> effort{};

    // Checks non-empty valid jointId, known mode, required/forbidden fields per
    // mode, and finite values.
    bool valid() const noexcept;
};

// Zero-copy batch of targets loaned from the transport, paired atomically with
// an optional watchdog timeout carried in the framed RPC header.
struct JointTargets {
    ::tl::optional<std::chrono::nanoseconds> watchdogTimeout{};

    gsl::span<JointTarget> targets() noexcept {
        return targets_;
    }
    gsl::span<const JointTarget> targets() const noexcept {
        return targets_;
    }

   private:
    friend class detail::JointTargetsBinder;
    gsl::span<JointTarget> targets_{};
};

using JointFailure = ::rosa::ErrorInfo<::rosa::remote::TransportError>;
using JointControlFailure = ::rosa::ErrorInfo<::rosa::ErrorSet<JointControlError, ::rosa::remote::TransportError>>;
using JointControlResult = ::tl::expected<void, JointControlFailure>;

// Multi-joint discovery and control service over shared memory. Thread-safe.
// Empty jointIds / empty targets are no-ops returning ok.
class JointControlService {
   protected:
    JointControlService() = default;

   public:
    using FailureType = JointFailure;
    using OpFailureType = JointControlFailure;
    JointControlService(const JointControlService&) = delete;
    JointControlService& operator=(const JointControlService&) = delete;
    JointControlService(JointControlService&&) = delete;
    JointControlService& operator=(JointControlService&&) = delete;
    virtual ~JointControlService() = default;

    virtual ::tl::expected<std::vector<JointDescriptor>, FailureType> listJointDescriptors() const = 0;
    virtual ::tl::expected<::tl::optional<JointDescriptor>, FailureType> queryJointDescriptor(
        std::string_view jointId) const = 0;
    virtual ::tl::expected<std::vector<JointGroupDescriptor>, FailureType> listGroupDescriptors() const = 0;
    virtual ::tl::expected<::tl::optional<JointGroupDescriptor>, FailureType> queryGroupDescriptor(
        std::string_view groupId) const = 0;

    virtual JointControlResult enable(gsl::span<const std::string_view> jointIds,
                                      ::tl::optional<std::chrono::nanoseconds> replyTimeout = ::tl::nullopt) = 0;
    JointControlResult enable(std::initializer_list<std::string_view> jointIds,
                              ::tl::optional<std::chrono::nanoseconds> replyTimeout = ::tl::nullopt) {
        return enable(gsl::span<const std::string_view>(jointIds.begin(), jointIds.size()), replyTimeout);
    }

    virtual JointControlResult disable(gsl::span<const std::string_view> jointIds,
                                       ::tl::optional<std::chrono::nanoseconds> replyTimeout = ::tl::nullopt) = 0;
    JointControlResult disable(std::initializer_list<std::string_view> jointIds,
                               ::tl::optional<std::chrono::nanoseconds> replyTimeout = ::tl::nullopt) {
        return disable(gsl::span<const std::string_view>(jointIds.begin(), jointIds.size()), replyTimeout);
    }

    virtual JointControlResult stopControlled(
        gsl::span<const std::string_view> jointIds,
        ::tl::optional<std::chrono::nanoseconds> replyTimeout = ::tl::nullopt) = 0;
    JointControlResult stopControlled(std::initializer_list<std::string_view> jointIds,
                                      ::tl::optional<std::chrono::nanoseconds> replyTimeout = ::tl::nullopt) {
        return stopControlled(gsl::span<const std::string_view>(jointIds.begin(), jointIds.size()), replyTimeout);
    }

    // Retained history-1 stream of combined joint states in requested order
    // (or device order if jointIds is empty).
    virtual ::tl::expected<::rosa::hardware::direct::Reader<JointStates>, OpFailureType> observeJointStates(
        gsl::span<const std::string_view> jointIds) const = 0;
    ::tl::expected<::rosa::hardware::direct::Reader<JointStates>, OpFailureType> observeJointStates(
        std::initializer_list<std::string_view> jointIds) const {
        return observeJointStates(gsl::span<const std::string_view>(jointIds.begin(), jointIds.size()));
    }

    // Zero-copy write path: loan targets, fill targets() and optional
    // watchdogTimeout, then pass the Loan to setTargets().
    virtual ::tl::expected<::rosa::hardware::direct::Loan<JointTargets>, FailureType> loanTargets(size_t count) = 0;
    virtual JointControlResult setTargets(::rosa::hardware::direct::Loan<JointTargets>&& targets) = 0;

    // Convenience copy path: empty targets is a no-op returning ok.
    JointControlResult setTargets(gsl::span<const JointTarget> targets,
                                  ::tl::optional<std::chrono::nanoseconds> watchdogTimeout = ::tl::nullopt);
    JointControlResult setTargets(std::initializer_list<JointTarget> targets,
                                  ::tl::optional<std::chrono::nanoseconds> watchdogTimeout = ::tl::nullopt) {
        return setTargets(gsl::span<const JointTarget>(targets.begin(), targets.size()), watchdogTimeout);
    }
};

// Bound controller for one named group of joints over shared memory.
class JointGroupController final {
   public:
    using FailureType = JointFailure;
    using OpFailureType = JointControlFailure;

    JointGroupController(std::shared_ptr<JointControlService> service, std::string groupId,
                         std::vector<std::string> jointIds);
    JointGroupController(const JointGroupController&) = delete;
    JointGroupController& operator=(const JointGroupController&) = delete;
    JointGroupController(JointGroupController&&) = delete;
    JointGroupController& operator=(JointGroupController&&) = delete;
    ~JointGroupController();

    const std::string& groupId() const noexcept;
    const std::vector<std::string>& jointIds() const noexcept;

    ::tl::expected<JointGroupDescriptor, OpFailureType> queryDescriptor() const;
    JointControlResult enable(::tl::optional<std::chrono::nanoseconds> replyTimeout = ::tl::nullopt);
    JointControlResult disable(::tl::optional<std::chrono::nanoseconds> replyTimeout = ::tl::nullopt);
    JointControlResult stopControlled(::tl::optional<std::chrono::nanoseconds> replyTimeout = ::tl::nullopt);
    ::tl::expected<::rosa::hardware::direct::Reader<JointStates>, OpFailureType> states() const;

    ::tl::expected<::rosa::hardware::direct::Loan<JointTargets>, FailureType> loanTargets(size_t count);
    JointControlResult setTargets(::rosa::hardware::direct::Loan<JointTargets>&& targets);
    JointControlResult setTargets(gsl::span<const JointTarget> targets,
                                  ::tl::optional<std::chrono::nanoseconds> watchdogTimeout = ::tl::nullopt);
    JointControlResult setTargets(std::initializer_list<JointTarget> targets,
                                  ::tl::optional<std::chrono::nanoseconds> watchdogTimeout = ::tl::nullopt) {
        return setTargets(gsl::span<const JointTarget>(targets.begin(), targets.size()), watchdogTimeout);
    }

   private:
    const std::shared_ptr<JointControlService> service_;
    const std::string groupId_;
    const std::vector<std::string> jointIds_;
    std::vector<std::string_view> jointViews_;
    std::unordered_set<std::string_view> memberSet_;
};

// Bound single-joint convenience handle over shared memory.
class Joint final {
   public:
    using FailureType = JointFailure;
    using OpFailureType = JointControlFailure;

    Joint(std::shared_ptr<JointControlService> service, std::string jointId);
    Joint(const Joint&) = delete;
    Joint& operator=(const Joint&) = delete;
    Joint(Joint&&) = delete;
    Joint& operator=(Joint&&) = delete;
    ~Joint();

    const std::string& jointId() const noexcept;
    ::tl::expected<JointDescriptor, OpFailureType> queryDescriptor() const;
    JointControlResult enable(::tl::optional<std::chrono::nanoseconds> replyTimeout = ::tl::nullopt);
    JointControlResult disable(::tl::optional<std::chrono::nanoseconds> replyTimeout = ::tl::nullopt);
    JointControlResult stopControlled(::tl::optional<std::chrono::nanoseconds> replyTimeout = ::tl::nullopt);
    ::tl::expected<::rosa::hardware::direct::Reader<JointStates>, OpFailureType> states() const;
    JointControlResult setTarget(const JointTarget& target,
                                 ::tl::optional<std::chrono::nanoseconds> watchdogTimeout = ::tl::nullopt);

   private:
    const std::shared_ptr<JointControlService> service_;
    const std::string jointId_;
    JointGroupController group_;
};

} // namespace rosa::hardware::direct

namespace rosa::direct {
template <>
struct IsReadView<::rosa::hardware::direct::JointStates> : std::true_type {};
template <>
struct LayoutTraits<::rosa::hardware::direct::JointState> {
    static constexpr uint64_t id = 0x524f534100120001ULL;
};
template <>
struct LayoutTraits<::rosa::hardware::direct::JointStateGroup> {
    static constexpr uint64_t id = 0x524f534100120002ULL;
};
template <>
struct LayoutTraits<::rosa::hardware::direct::JointTarget> {
    static constexpr uint64_t id = 0x524f534100120003ULL;
};
} // namespace rosa::direct
static_assert(std::is_trivially_copyable_v<::rosa::hardware::direct::JointState>);
static_assert(std::is_trivially_copyable_v<::rosa::hardware::direct::JointStateGroup>);
static_assert(std::is_trivially_copyable_v<::rosa::hardware::direct::JointTarget>);
static_assert(std::is_trivially_copyable_v<::rosa::hardware::direct::JointStates>);
