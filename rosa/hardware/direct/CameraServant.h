#pragma once

#include <stdint.h>

#include <chrono>
#include <gsl/span>
#include <memory>
#include <string>
#include <string_view>
#include <tl/expected.hpp>
#include <tl/optional.hpp>
#include <vector>

#include "rosa/hardware/direct/Camera.h"
#include "rosa/hardware/direct/DirectChannel.h"

namespace rosa::hardware::direct {

namespace detail {
class CameraServantPort;
class ServantAccess;
} // namespace detail

// The device half of CameraService for one camera, independent of the
// transport. Manages demand-driven stream activation (in-process RAII tickets +
// cross-process expiring set-leases), active profiles, and read-only camera
// calibration.
//
//              demand > 0 (applyActiveStreams ok)
//   Standby ──────────────────────────────────────► Active
//     ▲  ◄──────────────────────────────────────────  │
//     │      demand == 0 (applyActiveStreams ok)      │
//     └─────── writeRecovered() ◄── Faulted ◄── writeFault()
class CameraServant : public CameraService {
   public:
    struct Stream {
        StreamDescriptor descriptor{};
        // Largest frame payload of this stream in bytes.
        uint64_t maxFrameBytes{};
        // Active output profile at startup (must match one entry in descriptor.supportedProfiles).
        StreamProfile initialProfile{};
        // Optional coupling group name: streams sharing a non-empty couplingGroup
        // cannot have their profiles changed while any stream in the group is active.
        std::string couplingGroup{};
    };

    struct Description {
        std::string cameraId{};
        std::string mountingFrameId{};
        ::tl::optional<std::string> vendor{};
        ::tl::optional<std::string> model{};
        bool supportsHardwareSync{false};
        std::vector<Stream> streams{};
        ::tl::optional<CameraCalibration> initialCalibration{};
    };

    ~CameraServant() override;

    const std::string& cameraId() const noexcept;
    const Description& description() const noexcept;

    using CameraService::captureFrames;
    using CameraService::observeFrames;

    ::tl::expected<std::vector<CameraDescriptor>, FailureType> listDescriptors() const final;
    ::tl::expected<::tl::optional<CameraDescriptor>, FailureType> queryDescriptor(
        std::string_view cameraId) const final;
    ::tl::expected<CameraStatusView, OpFailureType> observeStatus(std::string_view cameraId) const final;
    ::tl::expected<CameraCalibrationView, OpFailureType> observeCalibration(std::string_view cameraId) const final;
    ::tl::expected<CameraFrameStream, OpFailureType> observeFrames(
        std::string_view cameraId, gsl::span<const std::string_view> streamIds) const final;
    ::tl::expected<CameraFrameSet, OpFailureType> captureFrames(
        std::string_view cameraId, gsl::span<const std::string_view> streamIds,
        ::tl::optional<std::chrono::nanoseconds> timeout = ::tl::nullopt) const final;
    ::tl::expected<StreamProfile, OpFailureType> queryStreamProfile(std::string_view cameraId,
                                                                    std::string_view streamId) const final;
    CameraResult setStreamProfile(std::string_view cameraId, std::string_view streamId,
                                  const StreamProfile& profile) final;

   protected:
    explicit CameraServant(Description description);

    // Zero-copy frame publication. Fails while stream is not active or no host attached.
    ::tl::expected<::rosa::hardware::direct::Loan<CameraFrame>, FailureType> loanFrame(std::string_view streamId,
                                                                                       uint64_t bytes);
    // Restores cameraId/streamId, fills frameId from descriptor when empty,
    // assigns per-stream monotonic sequence if 0, stamps sampledAt if 0, and
    // attaches optional hardwareSyncGroup (> 0 when hardware-synced across streams).
    ::tl::expected<void, FailureType> writeFrame(::rosa::hardware::direct::Loan<CameraFrame>&& frame,
                                                 uint64_t hardwareSyncGroup = 0);

    // Operational health and read-only calibration publication.
    ::tl::expected<void, FailureType> writeFault();
    ::tl::expected<void, FailureType> writeRecovered();
    ::tl::expected<void, FailureType> writeCalibration(::tl::optional<CameraCalibration> calibration);

    // Driver apply hooks, serialized under applyMutex.
    // Reconciles the running stream set from currentActive to targetActive.
    // Drivers with coupled pipelines (e.g. Orbbec/Smartsens) see the complete
    // before/after sets and can start/stop the pipeline atomically.
    virtual ::tl::expected<void, CameraError> applyActiveStreams(gsl::span<const StreamId> currentActive,
                                                                 gsl::span<const StreamId> targetActive) = 0;
    // Applies a validated profile from descriptor.supportedProfiles while the
    // stream (and any configured couplingGroup peers) is inactive.
    virtual ::tl::expected<void, CameraError> applyStreamProfile(StreamId streamId, const StreamProfile& profile) = 0;

   private:
    friend class detail::ServantAccess;
    struct State;
    std::shared_ptr<State> state_;
};

} // namespace rosa::hardware::direct
