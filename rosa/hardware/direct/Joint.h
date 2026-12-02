#pragma once

#include <stddef.h>
#include <stdint.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <gsl/span>
#include <initializer_list>
#include <memory>
#include <string>
#include <string_view>
#include <tl/expected.hpp>
#include <tl/optional.hpp>
#include <vector>

#include "rosa/ErrorHandling.h"
#include "rosa/StateView.h"
#include "rosa/direct/Loan.h"
#include "rosa/direct/Reader.h"
#include "rosa/direct/Values.h"

// On-board joint control with data kept in transport-owned memory end to end.
// Same vocabulary as rosa/hardware/Joint.h (the cross-board RPC contract),
// without depending on it: every call is synchronous, high-rate reads arrive
// as leases, writes go out as loans, and the low-rate statuses are a StateView.
namespace rosa::hardware::direct {

namespace detail {
class JointStatesBinder;
class JointStatusesBinder;
class JointTargetsBinder;
} // namespace detail

// Same names and values as in rosa/hardware/Joint.h; checked by the contract tests.
enum class SetJointTargetError {
    kInvalidTarget = 0,
    kJointNotFound = 1,
    kTargetOutOfLimit = 2,
    kDisabled = 3,
    kFaulted = 4,
    kEStopped = 5,
};
// Empty for a value that is not an enumerator.
inline constexpr std::string_view toString(SetJointTargetError value) noexcept {
    switch (value) {
    case SetJointTargetError::kInvalidTarget:
        return "InvalidTarget";
    case SetJointTargetError::kJointNotFound:
        return "JointNotFound";
    case SetJointTargetError::kTargetOutOfLimit:
        return "TargetOutOfLimit";
    case SetJointTargetError::kDisabled:
        return "Disabled";
    case SetJointTargetError::kFaulted:
        return "Faulted";
    case SetJointTargetError::kEStopped:
        return "EStopped";
    }
    return {};
}

enum class EnableJointError {
    kJointNotFound = 0,
    kEStopped = 1,
    kFaulted = 2,
};
inline constexpr std::string_view toString(EnableJointError value) noexcept {
    switch (value) {
    case EnableJointError::kJointNotFound:
        return "JointNotFound";
    case EnableJointError::kEStopped:
        return "EStopped";
    case EnableJointError::kFaulted:
        return "Faulted";
    }
    return {};
}
using Timestamp = ::std::chrono::time_point<::std::chrono::steady_clock, ::std::chrono::duration<int64_t, ::std::nano>>;

inline constexpr size_t kMaxJointIdLength = 48;
inline constexpr size_t kMaxJoints = 32;
using JointId = ::rosa::direct::InplaceString<kMaxJointIdLength>;

struct JointState {
    JointId jointId{};
    /** rad or m */
    double position{};
    /** rad/s or m/s */
    ::rosa::direct::InplaceOptional<double> velocity{};
    /** Nm or N */
    ::rosa::direct::InplaceOptional<double> effort{};
    bool valid() const noexcept;
};

// Every joint of one device, in the device's fixed order.
struct JointStateGroup {
    uint64_t sequence{};
    ::rosa::direct::InplaceVector<JointState, kMaxJoints> states{};
    Timestamp timestamp{};
    bool valid() const noexcept;
    const JointState* find(std::string_view jointId) const noexcept;
};

// Enable, motion and safety flags of one joint.
struct JointStatus {
    JointId jointId{};
    bool enabled{};
    bool moving{};
    bool estop{};
    bool fault{};
    // Also checks that every flag holds 0 or 1: received bytes are untrusted.
    bool valid() const noexcept;
};

// Every joint of one device, in the device's fixed order.
struct JointStatusGroup {
    uint64_t sequence{};
    ::rosa::direct::InplaceVector<JointStatus, kMaxJoints> statuses{};
    Timestamp timestamp{};
    bool valid() const noexcept;
    const JointStatus* find(std::string_view jointId) const noexcept;
};

// The selected joints of one shared JointStatusGroup, in selection order. It
// references the shared group; it is valid while the group snapshot lives.
class JointStatuses {
   public:
    class Selection {
       public:
        size_t size() const noexcept {
            return count_;
        }
        bool empty() const noexcept {
            return count_ == 0;
        }
        const JointStatus& operator[](size_t index) const noexcept {
            return group_->statuses[indices_[index]];
        }
        class Iterator {
           public:
            Iterator(const JointStatuses::Selection* owner, size_t index) noexcept : owner_(owner), index_(index) {
            }
            const JointStatus& operator*() const noexcept {
                return (*owner_)[index_];
            }
            const JointStatus* operator->() const noexcept {
                return &(*owner_)[index_];
            }
            Iterator& operator++() noexcept {
                ++index_;
                return *this;
            }
            bool operator!=(const Iterator& other) const noexcept {
                return index_ != other.index_;
            }
            bool operator==(const Iterator& other) const noexcept {
                return index_ == other.index_;
            }

           private:
            const JointStatuses::Selection* owner_;
            size_t index_;
        };
        Iterator begin() const noexcept {
            return {this, 0};
        }
        Iterator end() const noexcept {
            return {this, size()};
        }

       private:
        friend class JointStatuses;
        friend class detail::JointStatusesBinder;
        std::shared_ptr<const JointStatusGroup> group_{};
        std::array<uint8_t, kMaxJoints> indices_{};
        size_t count_{};
    };

    uint64_t sequence{};
    Timestamp timestamp{};
    Selection statuses{};
    const JointStatusGroup& group() const noexcept {
        return *statuses.group_;
    }

   private:
    friend class detail::JointStatusesBinder;
    void bind(std::shared_ptr<const JointStatusGroup> group, gsl::span<const uint8_t> indices) noexcept {
        if (!group)
            return;
        sequence = group->sequence;
        timestamp = group->timestamp;
        statuses.group_ = std::move(group);
        statuses.count_ = std::min(indices.size(), statuses.indices_.size());
        for (size_t i = 0; i < statuses.count_; ++i)
            statuses.indices_[i] = indices[i];
    }
};

struct JointTarget {
    JointId jointId{};
    /** rad or m */
    ::rosa::direct::InplaceOptional<double> position{};
    /** rad/s or m/s */
    ::rosa::direct::InplaceOptional<double> velocity{};
    /** Nm or N */
    ::rosa::direct::InplaceOptional<double> effort{};
    bool valid() const noexcept;
};

// The selected joints of one shared JointStateGroup, in selection order. It
// references the shared group; it is valid while its Lease lives.
class JointStates {
   public:
    class Selection {
       public:
        size_t size() const noexcept {
            return indices_.size();
        }
        bool empty() const noexcept {
            return indices_.empty();
        }
        const JointState& operator[](size_t index) const noexcept {
            return group_->states[indices_[index]];
        }
        class Iterator {
           public:
            Iterator(const JointStates::Selection* owner, size_t index) noexcept : owner_(owner), index_(index) {
            }
            const JointState& operator*() const noexcept {
                return (*owner_)[index_];
            }
            const JointState* operator->() const noexcept {
                return &(*owner_)[index_];
            }
            Iterator& operator++() noexcept {
                ++index_;
                return *this;
            }
            bool operator!=(const Iterator& other) const noexcept {
                return index_ != other.index_;
            }
            bool operator==(const Iterator& other) const noexcept {
                return index_ == other.index_;
            }

           private:
            const JointStates::Selection* owner_;
            size_t index_;
        };
        Iterator begin() const noexcept {
            return {this, 0};
        }
        Iterator end() const noexcept {
            return {this, size()};
        }

       private:
        friend class JointStates;
        const JointStateGroup* group_{nullptr};
        gsl::span<const uint8_t> indices_{};
    };

    uint64_t sequence{};
    Timestamp timestamp{};
    Selection states{};
    const JointStateGroup& group() const noexcept {
        return *states.group_;
    }

   private:
    friend class detail::JointStatesBinder;
    void bind(const JointStateGroup& group, gsl::span<const uint8_t> indices) noexcept {
        sequence = group.sequence;
        timestamp = group.timestamp;
        states.group_ = &group;
        states.indices_ = indices;
    }
};

// Targets in the request's transport-owned memory, filled in place.
class JointTargets {
   public:
    size_t size() const noexcept {
        return targets_.size();
    }
    JointTarget& operator[](size_t index) const noexcept {
        return targets_[index];
    }
    JointTarget* begin() const noexcept {
        return targets_.data();
    }
    JointTarget* end() const noexcept {
        return targets_.data() + targets_.size();
    }
    gsl::span<JointTarget> view() const noexcept {
        return targets_;
    }

   private:
    friend class detail::JointTargetsBinder;
    gsl::span<JointTarget> targets_{};
};

using SetTargetsResult = ::tl::expected<void, Failure<SetJointTargetError, TransportError>>;
using EnableResult = ::tl::expected<void, Failure<EnableJointError, TransportError>>;
// Statuses change rarely and are copied: snapshot() is the latest group (stale
// with the reason while the device is unreachable), observe() follows changes.
using JointStatusView = ::rosa::StateView<JointStatusGroup, ::rosa::Issue<TransportError>>;
// Group-scoped status view: the selected statuses reference the same immutable
// device-wide JointStatusGroup snapshot without copying the status array.
using JointStatusesView = ::rosa::StateView<JointStatuses, ::rosa::Issue<TransportError>>;

// Device-level on-board joint control. Thread-safe; setTargets, enable and
// disable are serialized. Readers and loans stay valid after the service is
// destroyed.
class JointControlService {
   protected:
    JointControlService() = default;

   public:
    using FailureType = Failure<TransportError>;
    JointControlService(const JointControlService&) = delete;
    JointControlService& operator=(const JointControlService&) = delete;
    JointControlService(JointControlService&&) = delete;
    JointControlService& operator=(JointControlService&&) = delete;
    virtual ~JointControlService() = default;

    // Every joint of the device in its fixed order.
    virtual ::tl::expected<std::vector<std::string>, FailureType> getJointIds() = 0;
    // Empty jointIds means every joint. kJointNotFound for an unknown or duplicate id.
    // timeout does not make the device take that long; the driver decides how
    // long enabling actually takes. It only tells a Proxy how much longer than
    // its usual reply timeout it may wait for THIS call's answer, so a driver
    // that legitimately takes a while does not time out before it finishes,
    // without raising the timeout the Proxy uses for setTargets too. A local
    // call (a servant, or a JointGroupController over one) ignores it: it has
    // no round trip to budget and always blocks until the hook returns.
    virtual EnableResult enable(gsl::span<const std::string_view> jointIds = {},
                                ::tl::optional<std::chrono::nanoseconds> timeout = ::tl::nullopt) = 0;
    EnableResult enable(std::initializer_list<std::string_view> jointIds) {
        return enable(gsl::span<const std::string_view>(jointIds.begin(), jointIds.size()));
    }
    EnableResult enable(std::initializer_list<std::string_view> jointIds,
                        ::tl::optional<std::chrono::nanoseconds> timeout) {
        return enable(gsl::span<const std::string_view>(jointIds.begin(), jointIds.size()), timeout);
    }
    // Empty jointIds means every joint. kInvalidArgument for an unknown or duplicate id.
    // timeout: see enable.
    virtual ::tl::expected<void, FailureType> disable(
        gsl::span<const std::string_view> jointIds = {},
        ::tl::optional<std::chrono::nanoseconds> timeout = ::tl::nullopt) = 0;
    ::tl::expected<void, FailureType> disable(std::initializer_list<std::string_view> jointIds) {
        return disable(gsl::span<const std::string_view>(jointIds.begin(), jointIds.size()));
    }
    ::tl::expected<void, FailureType> disable(std::initializer_list<std::string_view> jointIds,
                                              ::tl::optional<std::chrono::nanoseconds> timeout) {
        return disable(gsl::span<const std::string_view>(jointIds.begin(), jointIds.size()), timeout);
    }
    // The statuses of every joint of the device, whichever ids are given; the
    // ids are only checked (kInvalidArgument when unknown or duplicate). Pick
    // joints with JointStatusGroup::find. The snapshot has no value until the
    // device's first write arrives.
    virtual ::tl::expected<JointStatusView, FailureType> observeStatuses(
        gsl::span<const std::string_view> jointIds = {}) = 0;
    ::tl::expected<JointStatusView, FailureType> observeStatuses(std::initializer_list<std::string_view> jointIds) {
        return observeStatuses(gsl::span<const std::string_view>(jointIds.begin(), jointIds.size()));
    }
    // Empty jointIds selects every joint. Unknown or duplicate ids fail with kInvalidArgument.
    virtual ::tl::expected<::rosa::direct::Reader<JointStates>, FailureType> observeStates(
        gsl::span<const std::string_view> jointIds = {}) = 0;
    ::tl::expected<::rosa::direct::Reader<JointStates>, FailureType> observeStates(
        std::initializer_list<std::string_view> jointIds) {
        return observeStates(gsl::span<const std::string_view>(jointIds.begin(), jointIds.size()));
    }
    // Borrows count default targets (1..kMaxJoints) in request memory.
    virtual ::tl::expected<::rosa::direct::Loan<JointTargets>, FailureType> loanTargets(size_t count) = 0;
    // Sends a loan from this service and waits for the device's answer. The
    // loan is consumed on every outcome. kDeadlineExceeded leaves the outcome
    // unknown: the device skips requests it sees past their deadline, but one
    // already being handled may still take effect. Resend absolute targets or
    // check the states.
    virtual SetTargetsResult setTargets(::rosa::direct::Loan<JointTargets>&& targets) = 0;
    // Convenience: copies once into a loan.
    SetTargetsResult setTargets(gsl::span<const JointTarget> targets);
    SetTargetsResult setTargets(std::initializer_list<JointTarget> targets) {
        return setTargets(gsl::span<const JointTarget>(targets.begin(), targets.size()));
    }
};

// A named, fixed group of joints of one device; the on-board counterpart of
// ::rosa::hardware::JointGroupController. It holds a JointControlService (a
// proxy, or a servant in the driver's process) and narrows it to the group: no
// transport of its own. Ids are checked against the device when states are
// observed; targets outside the group fail with kJointNotFound before anything
// is sent. Thread-safe as far as the service is.
class JointGroupController final {
   public:
    using FailureType = Failure<TransportError>;
    // service must not be null.
    JointGroupController(std::shared_ptr<JointControlService> service, std::string name,
                         std::vector<std::string> jointIds);
    JointGroupController(const JointGroupController&) = delete;
    JointGroupController& operator=(const JointGroupController&) = delete;
    JointGroupController(JointGroupController&&) = delete;
    JointGroupController& operator=(JointGroupController&&) = delete;
    ~JointGroupController();

    const std::string& name() const noexcept;
    const std::vector<std::string>& jointIds() const noexcept;
    // The group's joints only. An empty group fails with kFailedPrecondition
    // instead of meaning every joint of the device. timeout: see
    // JointControlService::enable.
    EnableResult enable(::tl::optional<std::chrono::nanoseconds> timeout = ::tl::nullopt);
    ::tl::expected<void, FailureType> disable(::tl::optional<std::chrono::nanoseconds> timeout = ::tl::nullopt);
    // The group's joints only, in jointIds() order. The statuses view selects
    // entries from the device-wide snapshot without copying the status array.
    ::tl::expected<JointStatusesView, FailureType> observeStatuses();
    // The group's joints in group order. kFailedPrecondition for an empty
    // group; kInvalidArgument when an id is not in the device.
    ::tl::expected<::rosa::direct::Reader<JointStates>, FailureType> observeStates();
    ::tl::expected<::rosa::direct::Loan<JointTargets>, FailureType> loanTargets(size_t count);
    SetTargetsResult setTargets(::rosa::direct::Loan<JointTargets>&& targets);
    SetTargetsResult setTargets(gsl::span<const JointTarget> targets);
    SetTargetsResult setTargets(std::initializer_list<JointTarget> targets) {
        return setTargets(gsl::span<const JointTarget>(targets.begin(), targets.size()));
    }

   private:
    const std::shared_ptr<JointControlService> service_;
    const std::string name_;
    const std::vector<std::string> jointIds_;
    // Views into jointIds_, which never moves.
    std::vector<std::string_view> selection_;
};

// Single-joint view over a direct JointControlService. Status views contain
// this joint only. setTarget requires target.jointId to match jointId().
class Joint final {
   public:
    Joint(::std::shared_ptr<JointControlService> service, ::std::string id);
    const ::std::string& jointId() const noexcept;
    EnableResult enable(::tl::optional<::std::chrono::nanoseconds> timeout = ::tl::nullopt);
    ::tl::expected<void, Failure<TransportError>> disable(
        ::tl::optional<::std::chrono::nanoseconds> timeout = ::tl::nullopt);
    ::tl::expected<JointStatusesView, Failure<TransportError>> observeStatuses();
    ::tl::expected<::rosa::direct::Reader<JointStates>, Failure<TransportError>> observeStates();
    SetTargetsResult setTarget(const JointTarget& target);

   private:
    ::std::string id_;
    JointGroupController group_;
};

} // namespace rosa::hardware::direct

namespace rosa::hardware::direct::detail {
class JointStatusesBinder {
   public:
    static void bind(JointStatuses& value, std::shared_ptr<const JointStatusGroup> group,
                     gsl::span<const uint8_t> indices) noexcept {
        value.bind(std::move(group), indices);
    }
};
} // namespace rosa::hardware::direct::detail
