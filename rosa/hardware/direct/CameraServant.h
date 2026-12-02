#pragma once

#include <stdint.h>

#include <memory>
#include <string>
#include <string_view>
#include <tl/expected.hpp>
#include <tl/optional.hpp>
#include <vector>

#include "rosa/direct/Loan.h"
#include "rosa/hardware/direct/Camera.h"

namespace rosa::hardware::direct {

namespace detail {
class CameraServantPort;
class ServantAccess;
} // namespace detail

// The device half of CameraService for one camera, independent of the
// transport. The base keeps the camera's state, checks every call against it
// and publishes status, settings and calibration; a driver derives from it,
// acts on the device in the apply hooks and writes each frame in place
// through loanFrame/writeFrame. Users in the driver's process call it as a
// CameraService; a host (for example detail::CameraServiceIceoryx2Host)
// serves the same frames and states to other processes. Frames are never
// copied; the low-rate values are.
//
//          open ok             start ok
//   Closed ─────────► Open ─────────────► Streaming
//     ▲                ▲  ◄──────────────    │
//     │ close          │   last stream stops │
//     └──── Faulted ◄── writeFault() ────────┘ (from any opened state)
//
// Everything but the frames works without a host: streamFrames,
// captureFrame(s), loanFrame and writeFrame fail with kUnavailable until a
// host is started on it.
class CameraServant : public CameraService {
   public:
    struct Stream {
        StreamDescriptor descriptor;
        // Largest frame payload of the stream.
        uint64_t maxFrameBytes{};
        // The profiles the stream supports; the stream id may be left empty.
        std::vector<StreamProfile> profiles;
        // The profile in use at start, one of profiles.
        ::tl::optional<StreamProfile> profile;
        // Parameters without a value are ones the stream does not support.
        StreamSettings settings;
        ::tl::optional<CameraCalibration> calibration;
    };
    struct Description {
        std::string cameraId;
        CameraType type{};
        ::tl::optional<std::string> vendor;
        ::tl::optional<std::string> model;
        std::vector<Stream> streams;
    };

    ~CameraServant() override;

    const std::string& cameraId() const noexcept;
    // The description given at construction, stream ids filled in.
    const Description& description() const noexcept;

    using CameraService::captureFrames;
    using CameraService::startStreams;
    using CameraService::stopStreams;
    // This camera only.
    ::tl::expected<std::vector<CameraDeviceInfo>, FailureType> listCameras() final;
    ::tl::expected<std::vector<std::string>, FailureType> listCameraIds() final;
    ::tl::expected<::tl::optional<CameraDeviceInfo>, FailureType> getDeviceInfo(std::string_view cameraId) final;
    CameraControlResult open(std::string_view cameraId) final;
    ::tl::expected<void, FailureType> close(std::string_view cameraId) final;
    ::tl::expected<CameraStatusView, FailureType> observeStatus(std::string_view cameraId) final;
    StreamControlResult startStreams(std::string_view cameraId, gsl::span<const std::string_view> streamIds) final;
    ::tl::expected<void, FailureType> stopStreams(std::string_view cameraId,
                                                  gsl::span<const std::string_view> streamIds) final;
    ::tl::expected<void, FailureType> stopAllStreams(std::string_view cameraId) final;
    CaptureResult captureFrame(std::string_view cameraId, std::string_view streamId,
                               std::chrono::nanoseconds timeout = kDefaultCaptureTimeout) final;
    CapturesResult captureFrames(std::string_view cameraId, gsl::span<const std::string_view> streamIds,
                                 std::chrono::nanoseconds timeout = kDefaultCaptureTimeout) final;
    ::tl::expected<::rosa::direct::Reader<CameraFrame>, FailureType> streamFrames(std::string_view cameraId,
                                                                                  std::string_view streamId) final;
    ::tl::expected<std::vector<StreamProfile>, FailureType> listSupportedStreamProfiles(
        std::string_view cameraId) final;
    ::tl::expected<::tl::optional<StreamProfile>, FailureType> getStreamProfile(std::string_view cameraId,
                                                                                std::string_view streamId) final;
    StreamProfileResult setStreamProfile(std::string_view cameraId, const StreamProfile& profile) final;
    ::tl::expected<StreamSettingsView, FailureType> observeStreamSettings(std::string_view cameraId,
                                                                          std::string_view streamId) final;
    StreamSettingsResult setStreamSettings(std::string_view cameraId, const StreamSettings& settings) final;
    ::tl::expected<std::vector<CameraCalibration>, FailureType> listCalibrations(std::string_view cameraId) final;
    ::tl::expected<CameraCalibrationView, FailureType> observeCalibration(std::string_view cameraId,
                                                                          std::string_view streamId) final;
    CalibrationResult setCalibration(std::string_view cameraId, const CameraCalibration& calibration) final;

   protected:
    explicit CameraServant(Description description);

    // A frame of exactly bytes in transport memory, its stream id set.
    // kNotFound for an unknown stream, kOutOfRange when bytes is zero or above
    // its maxFrameBytes, kFailedPrecondition while the stream is not running.
    ::tl::expected<::rosa::direct::Loan<CameraFrame>, FailureType> loanFrame(std::string_view streamId, uint64_t bytes);
    // Restores the stream id and stamps the timestamp when unset.
    // kInvalidArgument unless the frame is valid(), that is height * step
    // covers the whole loan; kFailedPrecondition when the stream stopped.
    ::tl::expected<void, FailureType> writeFrame(::rosa::direct::Loan<CameraFrame>&& frame);
    // The camera failed: the state becomes Faulted and no stream runs until it
    // is closed and opened again. kFailedPrecondition while closed.
    ::tl::expected<void, FailureType> writeFault();
    // The stream's whole current settings, for values the device changed by
    // itself. kNotFound for an unknown stream, kInvalidArgument for a gain
    // that is not finite.
    ::tl::expected<void, FailureType> writeStreamSettings(const StreamSettings& settings);
    // The stream's calibration, for values that came from the device (factory
    // data, EEPROM) rather than from a caller: it is stored and published like
    // a setCalibration that succeeded, without the applyCalibration hook. The
    // stream id in calibration names the stream. kNotFound for an unknown
    // stream, kInvalidArgument for data validCalibrationData rejects.
    ::tl::expected<void, FailureType> writeCalibration(const CameraCalibration& calibration);

    // The apply hooks act on input the base has checked against the state: in
    // the caller's thread for a local call, in the host's request thread for a
    // remote one, never two at once. They may call writeFault and
    // writeStreamSettings, but not this servant's CameraService methods. State
    // changes are published after the call releases its locks, in the order
    // they happened, so observe callbacks of local views may call the servant.
    virtual ::tl::expected<void, CameraControlError> applyOpen() = 0;
    // Stops any running streams too.
    virtual void applyClose() = 0;
    // Known streams that are not running, in request order. Their frames are
    // accepted once the hook succeeded; loanFrame fails until then.
    virtual ::tl::expected<void, StreamControlError> applyStartStreams(gsl::span<const StreamId> streamIds) = 0;
    // Running streams, in request order (stream order for stopAllStreams).
    virtual void applyStopStreams(gsl::span<const StreamId> streamIds) = 0;
    // One of the stream's supported profiles; the stream is not running.
    virtual ::tl::expected<void, StreamProfileError> applyStreamProfile(const StreamProfile& profile) = 0;
    // The stream's current settings with the requested parameters applied.
    virtual ::tl::expected<void, StreamSettingsError> applyStreamSettings(const StreamSettings& settings) = 0;
    // Valid calibration data, timestamped; persist it.
    virtual ::tl::expected<void, CalibrationError> applyCalibration(const CameraCalibration& calibration) = 0;

   private:
    friend class detail::ServantAccess;
    struct State;
    std::unique_ptr<State> state_;
};

} // namespace rosa::hardware::direct
