#include "rosa/hardware/direct/CameraServant.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <mutex>
#include <utility>

#include "rosa/detail/RemoteStateSource.h"
#include "rosa/hardware/direct/detail/CameraCapture.h"
#include "rosa/hardware/direct/detail/CameraWire.h"
#include "rosa/hardware/direct/detail/OrderedPublisher.h"
#include "rosa/hardware/direct/detail/ServantPort.h"

namespace rosa::hardware::direct {
namespace {
using ::rosa::direct::Loan;
using ::rosa::direct::Reader;
using TransportFailure = Failure<TransportError>;
using Issue = ::rosa::Issue<TransportError>;
template <class Value>
using Source = ::rosa::detail::RemoteStateSource<Value, Issue>;
template <class Value>
using Snapshot = ::rosa::StateSnapshot<Value, Issue>;

tl::unexpected<TransportFailure> failure(TransportError error) {
    return tl::make_unexpected(TransportFailure(error));
}
// The failure of a result type, for either of its reasons.
template <class Result, class Reason>
tl::unexpected<typename Result::error_type> reject(Reason reason) {
    return tl::make_unexpected(typename Result::error_type(reason));
}

// kInvalidArgument for an id no camera can have, kNotFound for another camera.
tl::optional<TransportError> cameraProblem(std::string_view requested, const std::string& own) noexcept {
    if (requested.empty() || requested.size() > kMaxCameraIdLength)
        return TransportError::kInvalidArgument;
    if (requested != own)
        return TransportError::kNotFound;
    return tl::nullopt;
}

TransportError reasonOf(const TransportFailure& failure) noexcept {
    auto reason = failure.getIf<TransportError>();
    return reason ? reason->get() : TransportError::kUnknown;
}

uint32_t bit(size_t stream) noexcept {
    return 1u << stream;
}

bool finiteGain(const StreamSettings& settings) noexcept {
    return !settings.gain || std::isfinite(*settings.gain);
}
// Applies the given parameters onto current; false when one is not supported.
template <class T>
bool merge(tl::optional<T>& current, const tl::optional<T>& requested) {
    if (!requested)
        return true;
    if (!current)
        return false;
    current = requested;
    return true;
}

// Runs an apply hook; the publications it causes wait for the end of the call.
template <class Call>
auto hook(detail::OrderedPublisher& publisher, Call call) {
    detail::OrderedPublisher::Hold hold(publisher);
    return call();
}

CameraTimestamp wallClock() noexcept {
    return std::chrono::time_point_cast<CameraTimestamp::duration>(std::chrono::system_clock::now());
}

// Fills in the stream ids the description may leave empty.
CameraServant::Description complete(CameraServant::Description description) {
    for (auto& stream : description.streams) {
        const auto& id = stream.descriptor.streamId;
        for (auto& profile : stream.profiles)
            if (profile.streamId.empty())
                profile.streamId = id;
        if (stream.profile && stream.profile->streamId.empty())
            stream.profile->streamId = id;
        stream.settings.streamId = id;
        if (stream.calibration)
            stream.calibration->streamId = id;
    }
    return description;
}
} // namespace

struct CameraServant::State {
    explicit State(Description described) : description(complete(std::move(described))) {
        info.cameraId = description.cameraId;
        info.type = description.type;
        info.vendor = description.vendor;
        info.model = description.model;
        // Only the first kMaxStreams streams are served; a host refuses more.
        const size_t count = std::min(description.streams.size(), kMaxStreams);
        for (size_t i = 0; i < count; ++i) {
            const auto& stream = description.streams[i];
            info.supportedStreams.push_back(stream.descriptor);
            profiles.push_back(stream.profile);
            settings.push_back(stream.settings);
            calibrations.push_back(stream.calibration);
            settingsViews.push_back(std::make_unique<Source<StreamSettings>>());
            // RemoteStateSource drops publishes while no observer is attached, so a late
            // subscriber would never see the value; keep one idle observer on each source.
            keepAlives.push_back(settingsViews.back()->view().observe([](const auto&) {}, [] {}));
            settingsViews.back()->publish(Snapshot<StreamSettings>::current(stream.settings),
                                          settingsViews.back()->session());
            calibrationViews.push_back(std::make_unique<Source<CameraCalibration>>());
            keepAlives.push_back(calibrationViews.back()->view().observe([](const auto&) {}, [] {}));
            if (stream.calibration)
                calibrationViews.back()->publish(Snapshot<CameraCalibration>::current(*stream.calibration),
                                                 calibrationViews.back()->session());
        }
        keepAlives.push_back(statusView.view().observe([](const auto&) {}, [] {}));
        statusView.publish(Snapshot<CameraStatus>::current(status()), statusView.session());
    }

    size_t streamCount() const noexcept {
        return settings.size();
    }
    const std::string& streamId(size_t stream) const noexcept {
        return description.streams[stream].descriptor.streamId;
    }
    // The stream's index, or streamCount() when unknown.
    size_t indexOf(std::string_view id) const noexcept {
        size_t index = 0;
        while (index < streamCount() && streamId(index) != id)
            ++index;
        return index;
    }
    // Indices of known, unique ids in request order; nullopt otherwise.
    tl::optional<std::vector<size_t>> resolve(gsl::span<const std::string_view> ids) const {
        std::vector<size_t> indices;
        uint32_t seen = 0;
        for (const auto& id : ids) {
            const size_t index = indexOf(id);
            if (index == streamCount() || (seen & bit(index)) != 0)
                return tl::nullopt;
            seen |= bit(index);
            indices.push_back(index);
        }
        return indices;
    }
    std::vector<StreamId> idsOf(const std::vector<size_t>& indices) const {
        std::vector<StreamId> ids;
        for (size_t index : indices)
            ids.emplace_back(streamId(index));
        return ids;
    }
    std::vector<size_t> activeIndices() const {
        std::vector<size_t> indices;
        for (size_t i = 0; i < streamCount(); ++i)
            if ((active & bit(i)) != 0)
                indices.push_back(i);
        return indices;
    }
    bool opened() const noexcept {
        return state == CameraState::kOpen || state == CameraState::kStreaming;
    }

    // The callers below hold stateMutex.
    CameraStatus status() const {
        CameraStatus value;
        value.cameraId = description.cameraId;
        value.timestamp = wallClock();
        value.state = state;
        for (size_t index : activeIndices())
            value.activeStreams.push_back(streamId(index));
        return value;
    }
    void setActive(uint32_t streams) {
        active = streams;
        framesAccepted.store(streams, std::memory_order_release);
        if (state == CameraState::kOpen && active != 0)
            state = CameraState::kStreaming;
        else if (state == CameraState::kStreaming && active == 0)
            state = CameraState::kOpen;
    }
    // Queue the current value for local views, then remote readers when a
    // host is attached; flushed once the caller holds no lock.
    void publishStatus() {
        publisher.enqueue([this, value = status()] {
            statusView.publish(Snapshot<CameraStatus>::current(value), statusView.session());
            if (auto attached = std::atomic_load(&port))
                (void)attached->writeStatus(value);
        });
    }
    void publishSettings(size_t stream) {
        publisher.enqueue([this, stream, value = settings[stream]] {
            settingsViews[stream]->publish(Snapshot<StreamSettings>::current(value), settingsViews[stream]->session());
            if (auto attached = std::atomic_load(&port))
                (void)attached->writeStreamSettings(stream, value);
        });
    }
    void publishCalibration(size_t stream) {
        publisher.enqueue([this, stream, value = *calibrations[stream]] {
            calibrationViews[stream]->publish(Snapshot<CameraCalibration>::current(value),
                                              calibrationViews[stream]->session());
            if (auto attached = std::atomic_load(&port))
                (void)attached->writeCalibration(stream, value);
        });
    }

    const Description description;
    CameraDeviceInfo info;
    // Serializes the calls that reach the apply hooks.
    std::mutex applyMutex;
    // Guards the state below and orders its publication; never held across a
    // hook or while publishing.
    std::mutex stateMutex;
    // Publishes in state order outside both locks, so observe callbacks of
    // local views may call the servant.
    detail::OrderedPublisher publisher;
    CameraState state{CameraState::kClosed};
    // Running streams, one bit per stream index.
    uint32_t active{0};
    // The streams frames may be written to, read without the lock. Set once a
    // start hook succeeded, cleared before a stop or close hook runs.
    std::atomic<uint32_t> framesAccepted{0};
    std::vector<tl::optional<StreamProfile>> profiles;
    std::vector<StreamSettings> settings;
    std::vector<tl::optional<CameraCalibration>> calibrations;
    Source<CameraStatus> statusView;
    std::vector<std::unique_ptr<Source<StreamSettings>>> settingsViews;
    std::vector<std::unique_ptr<Source<CameraCalibration>>> calibrationViews;
    std::vector<::rosa::Subscription> keepAlives;
    std::shared_ptr<detail::CameraServantPort> port;
};

CameraServant::CameraServant(Description description) : state_(std::make_unique<State>(std::move(description))) {
}

CameraServant::~CameraServant() = default;

const std::string& CameraServant::cameraId() const noexcept {
    return state_->description.cameraId;
}

const CameraServant::Description& CameraServant::description() const noexcept {
    return state_->description;
}

tl::expected<std::vector<CameraDeviceInfo>, CameraService::FailureType> CameraServant::listCameras() {
    return std::vector<CameraDeviceInfo>{state_->info};
}

tl::expected<std::vector<std::string>, CameraService::FailureType> CameraServant::listCameraIds() {
    return std::vector<std::string>{cameraId()};
}

tl::expected<tl::optional<CameraDeviceInfo>, CameraService::FailureType> CameraServant::getDeviceInfo(
    std::string_view cameraId) {
    if (auto problem = cameraProblem(cameraId, this->cameraId())) {
        if (*problem == TransportError::kNotFound)
            return tl::optional<CameraDeviceInfo>{};
        return failure(*problem);
    }
    return tl::optional<CameraDeviceInfo>(state_->info);
}

CameraControlResult CameraServant::open(std::string_view cameraId) {
    if (auto problem = cameraProblem(cameraId, this->cameraId())) {
        if (*problem == TransportError::kNotFound)
            return reject<CameraControlResult>(CameraControlError::kDeviceNotFound);
        return reject<CameraControlResult>(*problem);
    }
    auto& state = *state_;
    detail::OrderedPublisher::FlushOnExit flush(state.publisher);
    std::lock_guard<std::mutex> apply(state.applyMutex);
    {
        std::lock_guard<std::mutex> lock(state.stateMutex);
        if (state.state == CameraState::kFaulted)
            return reject<CameraControlResult>(CameraControlError::kHardwareFault);
        if (state.opened())
            return {};
    }
    auto result = hook(state.publisher, [&] { return applyOpen(); });
    if (!result)
        return reject<CameraControlResult>(result.error());
    std::lock_guard<std::mutex> lock(state.stateMutex);
    state.state = CameraState::kOpen;
    state.publishStatus();
    return {};
}

tl::expected<void, CameraService::FailureType> CameraServant::close(std::string_view cameraId) {
    if (auto problem = cameraProblem(cameraId, this->cameraId()))
        return failure(*problem);
    auto& state = *state_;
    detail::OrderedPublisher::FlushOnExit flush(state.publisher);
    std::lock_guard<std::mutex> apply(state.applyMutex);
    {
        std::lock_guard<std::mutex> lock(state.stateMutex);
        if (state.state == CameraState::kClosed)
            return {};
        state.framesAccepted.store(0, std::memory_order_release);
    }
    hook(state.publisher, [&] { applyClose(); });
    std::lock_guard<std::mutex> lock(state.stateMutex);
    state.state = CameraState::kClosed;
    state.setActive(0);
    state.publishStatus();
    return {};
}

tl::expected<CameraStatusView, CameraService::FailureType> CameraServant::observeStatus(std::string_view cameraId) {
    if (auto problem = cameraProblem(cameraId, this->cameraId()))
        return failure(*problem);
    return state_->statusView.view();
}

StreamControlResult CameraServant::startStreams(std::string_view cameraId,
                                                gsl::span<const std::string_view> streamIds) {
    if (auto problem = cameraProblem(cameraId, this->cameraId()))
        return reject<StreamControlResult>(*problem);
    if (streamIds.empty())
        return reject<StreamControlResult>(TransportError::kInvalidArgument);
    auto& state = *state_;
    auto streams = state.resolve(streamIds);
    if (!streams)
        return reject<StreamControlResult>(StreamControlError::kStreamNotFound);
    uint32_t starting = 0;
    for (size_t stream : *streams)
        starting |= bit(stream);
    detail::OrderedPublisher::FlushOnExit flush(state.publisher);
    std::lock_guard<std::mutex> apply(state.applyMutex);
    {
        std::lock_guard<std::mutex> lock(state.stateMutex);
        if (state.state == CameraState::kClosed)
            return reject<StreamControlResult>(StreamControlError::kCameraNotOpen);
        if (state.state == CameraState::kFaulted)
            return reject<StreamControlResult>(StreamControlError::kHardwareFault);
        if ((state.active & starting) != 0)
            return reject<StreamControlResult>(StreamControlError::kStreamAlreadyActive);
    }
    // Frames of these streams are accepted only once the camera reports them running.
    auto result = hook(state.publisher, [&] { return applyStartStreams(state.idsOf(*streams)); });
    std::lock_guard<std::mutex> lock(state.stateMutex);
    if (!result)
        return reject<StreamControlResult>(result.error());
    // writeFault from inside the hook wins over its success.
    if (state.state == CameraState::kFaulted)
        return reject<StreamControlResult>(StreamControlError::kHardwareFault);
    state.setActive(state.active | starting);
    state.publishStatus();
    return {};
}

tl::expected<void, CameraService::FailureType> CameraServant::stopStreams(std::string_view cameraId,
                                                                          gsl::span<const std::string_view> streamIds) {
    if (auto problem = cameraProblem(cameraId, this->cameraId()))
        return failure(*problem);
    if (streamIds.empty())
        return failure(TransportError::kInvalidArgument);
    auto& state = *state_;
    auto streams = state.resolve(streamIds);
    if (!streams)
        return failure(TransportError::kInvalidArgument);
    detail::OrderedPublisher::FlushOnExit flush(state.publisher);
    std::lock_guard<std::mutex> apply(state.applyMutex);
    std::vector<size_t> stopping;
    uint32_t stopped = 0;
    {
        std::lock_guard<std::mutex> lock(state.stateMutex);
        for (size_t stream : *streams)
            if ((state.active & bit(stream)) != 0) {
                stopping.push_back(stream);
                stopped |= bit(stream);
            }
        if (stopping.empty())
            return {};
        state.framesAccepted.store(state.active & ~stopped, std::memory_order_release);
    }
    hook(state.publisher, [&] { applyStopStreams(state.idsOf(stopping)); });
    std::lock_guard<std::mutex> lock(state.stateMutex);
    state.setActive(state.active & ~stopped);
    state.publishStatus();
    return {};
}

tl::expected<void, CameraService::FailureType> CameraServant::stopAllStreams(std::string_view cameraId) {
    if (auto problem = cameraProblem(cameraId, this->cameraId()))
        return failure(*problem);
    auto& state = *state_;
    detail::OrderedPublisher::FlushOnExit flush(state.publisher);
    std::lock_guard<std::mutex> apply(state.applyMutex);
    std::vector<size_t> stopping;
    {
        std::lock_guard<std::mutex> lock(state.stateMutex);
        stopping = state.activeIndices();
        if (stopping.empty())
            return {};
        state.framesAccepted.store(0, std::memory_order_release);
    }
    hook(state.publisher, [&] { applyStopStreams(state.idsOf(stopping)); });
    std::lock_guard<std::mutex> lock(state.stateMutex);
    state.setActive(0);
    state.publishStatus();
    return {};
}

CaptureResult CameraServant::captureFrame(std::string_view cameraId, std::string_view streamId,
                                          std::chrono::nanoseconds timeout) {
    auto frames = captureFrames(cameraId, gsl::span<const std::string_view>(&streamId, 1), timeout);
    if (!frames)
        return tl::make_unexpected(frames.error());
    return std::move(frames->front());
}

CapturesResult CameraServant::captureFrames(std::string_view cameraId, gsl::span<const std::string_view> streamIds,
                                            std::chrono::nanoseconds timeout) {
    if (auto problem = cameraProblem(cameraId, this->cameraId()))
        return reject<CapturesResult>(*problem);
    if (streamIds.empty())
        return reject<CapturesResult>(TransportError::kInvalidArgument);
    auto& state = *state_;
    auto streams = state.resolve(streamIds);
    if (!streams)
        return reject<CapturesResult>(CaptureError::kStreamNotFound);
    {
        std::lock_guard<std::mutex> lock(state.stateMutex);
        if (state.state == CameraState::kClosed)
            return reject<CapturesResult>(CaptureError::kCameraNotOpen);
        if (state.state == CameraState::kFaulted)
            return reject<CapturesResult>(CaptureError::kHardwareFault);
        for (size_t stream : *streams)
            if ((state.active & bit(stream)) == 0)
                return reject<CapturesResult>(CaptureError::kStreamNotActive);
    }
    auto port = std::atomic_load(&state.port);
    if (!port)
        return reject<CapturesResult>(TransportError::kUnavailable);
    std::vector<Reader<CameraFrame>> readers;
    for (size_t stream : *streams) {
        auto reader = port->openFrames(stream);
        if (!reader)
            return reject<CapturesResult>(reasonOf(reader.error()));
        readers.push_back(std::move(*reader));
    }
    return detail::readNextFrames(readers, timeout);
}

tl::expected<Reader<CameraFrame>, CameraService::FailureType> CameraServant::streamFrames(std::string_view cameraId,
                                                                                          std::string_view streamId) {
    if (auto problem = cameraProblem(cameraId, this->cameraId()))
        return failure(*problem);
    const size_t stream = state_->indexOf(streamId);
    if (stream == state_->streamCount())
        return failure(TransportError::kNotFound);
    auto port = std::atomic_load(&state_->port);
    if (!port)
        return failure(TransportError::kUnavailable);
    return port->openFrames(stream);
}

tl::expected<std::vector<StreamProfile>, CameraService::FailureType> CameraServant::listSupportedStreamProfiles(
    std::string_view cameraId) {
    if (auto problem = cameraProblem(cameraId, this->cameraId()))
        return failure(*problem);
    std::vector<StreamProfile> profiles;
    for (size_t i = 0; i < state_->streamCount(); ++i)
        for (const auto& profile : state_->description.streams[i].profiles)
            profiles.push_back(profile);
    return profiles;
}

tl::expected<tl::optional<StreamProfile>, CameraService::FailureType> CameraServant::getStreamProfile(
    std::string_view cameraId, std::string_view streamId) {
    if (auto problem = cameraProblem(cameraId, this->cameraId()))
        return failure(*problem);
    auto& state = *state_;
    const size_t stream = state.indexOf(streamId);
    if (stream == state.streamCount())
        return tl::optional<StreamProfile>{};
    std::lock_guard<std::mutex> lock(state.stateMutex);
    return state.profiles[stream];
}

StreamProfileResult CameraServant::setStreamProfile(std::string_view cameraId, const StreamProfile& profile) {
    if (auto problem = cameraProblem(cameraId, this->cameraId()))
        return reject<StreamProfileResult>(*problem);
    auto& state = *state_;
    const size_t stream = state.indexOf(profile.streamId);
    if (stream == state.streamCount())
        return reject<StreamProfileResult>(StreamProfileError::kStreamNotFound);
    detail::OrderedPublisher::FlushOnExit flush(state.publisher);
    std::lock_guard<std::mutex> apply(state.applyMutex);
    {
        std::lock_guard<std::mutex> lock(state.stateMutex);
        if (state.state == CameraState::kClosed)
            return reject<StreamProfileResult>(StreamProfileError::kCameraNotOpen);
        if (state.state == CameraState::kFaulted)
            return reject<StreamProfileResult>(StreamProfileError::kHardwareFault);
        if ((state.active & bit(stream)) != 0)
            return reject<StreamProfileResult>(StreamProfileError::kStreamAlreadyActive);
    }
    bool supported = false;
    for (const auto& candidate : state.description.streams[stream].profiles)
        supported = supported || detail::sameProfile(candidate, profile);
    if (!supported)
        return reject<StreamProfileResult>(StreamProfileError::kUnsupportedProfile);
    auto result = hook(state.publisher, [&] { return applyStreamProfile(profile); });
    if (!result)
        return reject<StreamProfileResult>(result.error());
    std::lock_guard<std::mutex> lock(state.stateMutex);
    state.profiles[stream] = profile;
    return {};
}

tl::expected<StreamSettingsView, CameraService::FailureType> CameraServant::observeStreamSettings(
    std::string_view cameraId, std::string_view streamId) {
    if (auto problem = cameraProblem(cameraId, this->cameraId()))
        return failure(*problem);
    const size_t stream = state_->indexOf(streamId);
    if (stream == state_->streamCount())
        return failure(TransportError::kNotFound);
    return state_->settingsViews[stream]->view();
}

StreamSettingsResult CameraServant::setStreamSettings(std::string_view cameraId, const StreamSettings& settings) {
    if (auto problem = cameraProblem(cameraId, this->cameraId()))
        return reject<StreamSettingsResult>(*problem);
    if (!detail::anyParameter(settings))
        return reject<StreamSettingsResult>(TransportError::kInvalidArgument);
    auto& state = *state_;
    const size_t stream = state.indexOf(settings.streamId);
    if (stream == state.streamCount())
        return reject<StreamSettingsResult>(StreamSettingsError::kStreamNotFound);
    detail::OrderedPublisher::FlushOnExit flush(state.publisher);
    std::lock_guard<std::mutex> apply(state.applyMutex);
    StreamSettings merged;
    {
        std::lock_guard<std::mutex> lock(state.stateMutex);
        if (state.state == CameraState::kClosed)
            return reject<StreamSettingsResult>(StreamSettingsError::kCameraNotOpen);
        if (state.state == CameraState::kFaulted)
            return reject<StreamSettingsResult>(StreamSettingsError::kHardwareFault);
        merged = state.settings[stream];
    }
    if (!merge(merged.autoExposure, settings.autoExposure) || !merge(merged.exposureTimeUs, settings.exposureTimeUs) ||
        !merge(merged.gain, settings.gain) || !merge(merged.autoWhiteBalance, settings.autoWhiteBalance) ||
        !merge(merged.whiteBalanceTemperature, settings.whiteBalanceTemperature))
        return reject<StreamSettingsResult>(StreamSettingsError::kUnsupportedParameter);
    if (!finiteGain(merged))
        return reject<StreamSettingsResult>(StreamSettingsError::kParameterOutOfRange);
    auto result = hook(state.publisher, [&] { return applyStreamSettings(merged); });
    if (!result)
        return reject<StreamSettingsResult>(result.error());
    std::lock_guard<std::mutex> lock(state.stateMutex);
    state.settings[stream] = merged;
    state.publishSettings(stream);
    return {};
}

tl::expected<std::vector<CameraCalibration>, CameraService::FailureType> CameraServant::listCalibrations(
    std::string_view cameraId) {
    if (auto problem = cameraProblem(cameraId, this->cameraId()))
        return failure(*problem);
    std::lock_guard<std::mutex> lock(state_->stateMutex);
    std::vector<CameraCalibration> calibrations;
    for (const auto& calibration : state_->calibrations)
        if (calibration)
            calibrations.push_back(*calibration);
    return calibrations;
}

tl::expected<CameraCalibrationView, CameraService::FailureType> CameraServant::observeCalibration(
    std::string_view cameraId, std::string_view streamId) {
    if (auto problem = cameraProblem(cameraId, this->cameraId()))
        return failure(*problem);
    const size_t stream = state_->indexOf(streamId);
    if (stream == state_->streamCount())
        return failure(TransportError::kNotFound);
    return state_->calibrationViews[stream]->view();
}

CalibrationResult CameraServant::setCalibration(std::string_view cameraId, const CameraCalibration& calibration) {
    if (auto problem = cameraProblem(cameraId, this->cameraId()))
        return reject<CalibrationResult>(*problem);
    auto& state = *state_;
    const size_t stream = state.indexOf(calibration.streamId);
    if (stream == state.streamCount())
        return reject<CalibrationResult>(CalibrationError::kStreamNotFound);
    detail::OrderedPublisher::FlushOnExit flush(state.publisher);
    std::lock_guard<std::mutex> apply(state.applyMutex);
    {
        std::lock_guard<std::mutex> lock(state.stateMutex);
        // CalibrationError has no fault of its own: a faulted camera is not open.
        if (!state.opened())
            return reject<CalibrationResult>(CalibrationError::kCameraNotOpen);
    }
    if (!detail::validCalibrationData(calibration))
        return reject<CalibrationResult>(CalibrationError::kInvalidCalibrationData);
    CameraCalibration stamped = calibration;
    if (stamped.timestamp == CameraTimestamp{})
        stamped.timestamp = wallClock();
    auto result = hook(state.publisher, [&] { return applyCalibration(stamped); });
    if (!result)
        return reject<CalibrationResult>(result.error());
    std::lock_guard<std::mutex> lock(state.stateMutex);
    state.calibrations[stream] = std::move(stamped);
    state.publishCalibration(stream);
    return {};
}

tl::expected<Loan<CameraFrame>, CameraService::FailureType> CameraServant::loanFrame(std::string_view streamId,
                                                                                     uint64_t bytes) {
    auto& state = *state_;
    const size_t stream = state.indexOf(streamId);
    if (stream == state.streamCount())
        return failure(TransportError::kNotFound);
    if (bytes == 0 || bytes > state.description.streams[stream].maxFrameBytes)
        return failure(TransportError::kOutOfRange);
    if ((state.framesAccepted.load(std::memory_order_acquire) & bit(stream)) == 0)
        return failure(TransportError::kFailedPrecondition);
    auto port = std::atomic_load(&state.port);
    if (!port)
        return failure(TransportError::kUnavailable);
    return port->loanFrame(stream, bytes);
}

tl::expected<void, CameraService::FailureType> CameraServant::writeFrame(Loan<CameraFrame>&& frame) {
    // Consumed on every outcome.
    Loan<CameraFrame> consumed(std::move(frame));
    auto port = std::atomic_load(&state_->port);
    if (!port)
        return failure(TransportError::kUnavailable);
    const auto stream = port->streamOf(consumed);
    if (!stream)
        return failure(TransportError::kInvalidArgument);
    if ((state_->framesAccepted.load(std::memory_order_acquire) & bit(*stream)) == 0)
        return failure(TransportError::kFailedPrecondition);
    return port->writeFrame(std::move(consumed));
}

tl::expected<void, CameraService::FailureType> CameraServant::writeFault() {
    auto& state = *state_;
    detail::OrderedPublisher::FlushOnExit flush(state.publisher);
    std::lock_guard<std::mutex> lock(state.stateMutex);
    if (state.state == CameraState::kClosed)
        return failure(TransportError::kFailedPrecondition);
    state.state = CameraState::kFaulted;
    state.setActive(0);
    state.publishStatus();
    return {};
}

tl::expected<void, CameraService::FailureType> CameraServant::writeStreamSettings(const StreamSettings& settings) {
    auto& state = *state_;
    const size_t stream = state.indexOf(settings.streamId);
    if (stream == state.streamCount())
        return failure(TransportError::kNotFound);
    if (!finiteGain(settings))
        return failure(TransportError::kInvalidArgument);
    detail::OrderedPublisher::FlushOnExit flush(state.publisher);
    std::lock_guard<std::mutex> lock(state.stateMutex);
    state.settings[stream] = settings;
    state.publishSettings(stream);
    return {};
}

tl::expected<void, CameraService::FailureType> CameraServant::writeCalibration(const CameraCalibration& calibration) {
    auto& state = *state_;
    const size_t stream = state.indexOf(calibration.streamId);
    if (stream == state.streamCount())
        return failure(TransportError::kNotFound);
    if (!detail::validCalibrationData(calibration))
        return failure(TransportError::kInvalidArgument);
    CameraCalibration stamped = calibration;
    if (stamped.timestamp == CameraTimestamp{})
        stamped.timestamp = wallClock();
    detail::OrderedPublisher::FlushOnExit flush(state.publisher);
    std::lock_guard<std::mutex> lock(state.stateMutex);
    state.calibrations[stream] = std::move(stamped);
    state.publishCalibration(stream);
    return {};
}

namespace detail {

bool ServantAccess::attached(const CameraServant& servant) noexcept {
    return std::atomic_load(&servant.state_->port) != nullptr;
}

bool ServantAccess::attach(CameraServant& servant, std::shared_ptr<CameraServantPort> port) {
    auto& state = *servant.state_;
    OrderedPublisher::FlushOnExit flush(state.publisher);
    std::lock_guard<std::mutex> lock(state.stateMutex);
    std::shared_ptr<CameraServantPort> none;
    if (!std::atomic_compare_exchange_strong(&state.port, &none, port))
        return false;
    // Remote readers start from the same values as local views, queued after
    // any change still waiting so the port ends on the latest value.
    std::vector<tl::optional<CameraCalibration>> calibrations = state.calibrations;
    state.publisher.enqueue(
        [port, status = state.status(), settings = state.settings, calibrations = std::move(calibrations)] {
            (void)port->writeStatus(status);
            for (size_t stream = 0; stream < settings.size(); ++stream) {
                (void)port->writeStreamSettings(stream, settings[stream]);
                if (calibrations[stream])
                    (void)port->writeCalibration(stream, *calibrations[stream]);
            }
        });
    return true;
}

void ServantAccess::detach(CameraServant& servant, const CameraServantPort& port) noexcept {
    auto& state = *servant.state_;
    std::lock_guard<std::mutex> lock(state.stateMutex);
    auto current = std::atomic_load(&state.port);
    if (current.get() == &port)
        (void)std::atomic_compare_exchange_strong(&state.port, &current, std::shared_ptr<CameraServantPort>{});
}

} // namespace detail
} // namespace rosa::hardware::direct
