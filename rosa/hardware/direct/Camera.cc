#include "rosa/hardware/direct/Camera.h"

#include <condition_variable>
#include <deque>
#include <gsl/assert>
#include <mutex>
#include <utility>

#include "rosa/hardware/direct/detail/CameraCapture.h"
#include "rosa/hardware/direct/detail/CameraWire.h"

namespace rosa::hardware::direct {

bool CameraFrame::valid() const noexcept {
    return cameraId.isValid() && !cameraId.empty() && streamId.isValid() && !streamId.empty() && frameId.isValid() &&
           validUptime(sampledAt) && calibrationRevision.isValid() && widthPx > 0 && heightPx > 0 &&
           rowStrideBytes >= widthPx && encoding.isValid() && !encoding.empty() &&
           static_cast<uint64_t>(heightPx) * rowStrideBytes == data().size();
}

struct CameraFrameStream::Impl : std::enable_shared_from_this<CameraFrameStream::Impl> {
    static constexpr size_t kMaxReadySets = 2;

    Impl(std::vector<Reader<CameraFrame>> readers, std::shared_ptr<void> demandGuard)
        : readers_(std::move(readers)), demandGuard_(std::move(demandGuard)) {
        pending_.resize(readers_.size());
    }

    ~Impl() {
        close();
    }

    tl::expected<void, FailureType> startAggregator() {
        if (readers_.size() <= 1)
            return {};
        auto weak = weak_from_this();
        listeners_.reserve(readers_.size());
        for (size_t idx = 0; idx < readers_.size(); ++idx) {
            auto listener = readers_[idx].listen(
                [weak, idx](::rosa::direct::Lease<CameraFrame> lease) {
                    if (auto self = weak.lock())
                        self->onMultiFrame(idx, std::move(lease));
                },
                [weak](const FailureType& error) {
                    if (auto self = weak.lock())
                        self->onMultiError(error);
                });
            if (!listener) {
                close();
                return tl::make_unexpected(listener.error());
            }
            listeners_.push_back(std::move(*listener));
        }
        return {};
    }

    void onMultiFrame(size_t index, ::rosa::direct::Lease<CameraFrame> lease) {
        CameraFrameSet ready;
        bool hasReady = false;
        std::function<void(CameraFrameSet)> cb;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            if (closed_)
                return;
            pending_[index] = std::move(lease);
            bool allPresent = true;
            for (const auto& slot : pending_) {
                if (!slot) {
                    allPresent = false;
                    break;
                }
            }
            if (!allPresent)
                return;

            ready.frames.reserve(pending_.size());
            uint64_t commonSync = 0;
            bool synced = true;
            for (size_t i = 0; i < pending_.size(); ++i) {
                const uint64_t group = detail::CameraFrameBinder::syncGroupId(**pending_[i]);
                if (i == 0) {
                    commonSync = group;
                    synced = (commonSync != 0);
                } else if (!synced || group != commonSync) {
                    synced = false;
                }
                ready.frames.emplace_back(std::move(*pending_[i]));
                pending_[i].reset();
            }
            ready.hardwareSynced = synced;
            if (onFrames_) {
                cb = onFrames_;
                hasReady = true;
            } else {
                while (readyQueue_.size() >= kMaxReadySets)
                    readyQueue_.pop_front();
                readyQueue_.push_back(std::move(ready));
                cv_.notify_one();
                return;
            }
        }
        if (hasReady && cb)
            cb(std::move(ready));
    }

    void onMultiError(const FailureType& error) {
        std::function<void(const FailureType&)> errCb;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            if (closed_)
                return;
            if (onError_) {
                errCb = onError_;
            } else {
                lastError_ = error;
                cv_.notify_one();
                return;
            }
        }
        if (errCb)
            errCb(error);
    }

    tl::expected<CameraFrameSet, FailureType> read(std::chrono::nanoseconds timeout) {
        if (readers_.size() == 1) {
            auto frame = readers_[0].read(timeout);
            if (!frame)
                return tl::make_unexpected(frame.error());
            CameraFrameSet set;
            set.frames.reserve(1);
            set.frames.emplace_back(std::move(*frame));
            set.hardwareSynced = true;
            return set;
        }
        const auto deadline = std::chrono::steady_clock::now() + std::max(std::chrono::nanoseconds::zero(), timeout);
        std::unique_lock<std::mutex> lock(mutex_);
        cv_.wait_until(lock, deadline, [this] { return closed_ || !readyQueue_.empty() || lastError_.has_value(); });
        if (!readyQueue_.empty()) {
            CameraFrameSet set = std::move(readyQueue_.front());
            readyQueue_.pop_front();
            return set;
        }
        if (lastError_) {
            auto err = *lastError_;
            lastError_.reset();
            return tl::make_unexpected(std::move(err));
        }
        if (closed_)
            return tl::make_unexpected(FailureType(::rosa::remote::TransportError::kDisconnected));
        return tl::make_unexpected(FailureType(::rosa::remote::TransportError::kTimeout));
    }

    tl::expected<tl::optional<CameraFrameSet>, FailureType> tryRead() {
        if (readers_.size() == 1) {
            auto frame = readers_[0].tryRead();
            if (!frame)
                return tl::make_unexpected(frame.error());
            if (!*frame)
                return tl::optional<CameraFrameSet>{};
            CameraFrameSet set;
            set.frames.reserve(1);
            set.frames.emplace_back(std::move(**frame));
            set.hardwareSynced = true;
            return tl::optional<CameraFrameSet>(std::move(set));
        }
        std::lock_guard<std::mutex> lock(mutex_);
        if (!readyQueue_.empty()) {
            CameraFrameSet set = std::move(readyQueue_.front());
            readyQueue_.pop_front();
            return tl::optional<CameraFrameSet>(std::move(set));
        }
        if (lastError_) {
            auto err = *lastError_;
            lastError_.reset();
            return tl::make_unexpected(std::move(err));
        }
        if (closed_)
            return tl::make_unexpected(FailureType(::rosa::remote::TransportError::kDisconnected));
        return tl::optional<CameraFrameSet>{};
    }

    tl::expected<Listener, FailureType> listen(std::function<void(CameraFrameSet)> onFrames,
                                               std::function<void(const FailureType&)> onError) {
        if (!onFrames)
            return tl::make_unexpected(FailureType(::rosa::remote::TransportError::kProtocol));
        auto self = shared_from_this();
        if (readers_.size() == 1) {
            auto safeOnError =
                onError ? std::move(onError) : std::function<void(const FailureType&)>([](const FailureType&) {});
            auto inner = readers_[0].listen(
                [self, cb = std::move(onFrames)](::rosa::direct::Lease<CameraFrame> lease) {
                    CameraFrameSet set;
                    set.frames.reserve(1);
                    set.frames.emplace_back(std::move(lease));
                    set.hardwareSynced = true;
                    cb(std::move(set));
                },
                std::move(safeOnError));
            if (!inner)
                return tl::make_unexpected(inner.error());
            auto sharedInner = std::make_shared<Listener>(std::move(*inner));
            return Listener([sharedInner, self] { sharedInner->cancel(); });
        }
        {
            std::lock_guard<std::mutex> lock(mutex_);
            if (closed_)
                return tl::make_unexpected(FailureType(::rosa::remote::TransportError::kDisconnected));
            if (onFrames_)
                return tl::make_unexpected(FailureType(::rosa::remote::TransportError::kProtocol));
            onFrames_ = std::move(onFrames);
            onError_ = std::move(onError);
        }
        return Listener([self] {
            std::lock_guard<std::mutex> lock(self->mutex_);
            self->onFrames_ = nullptr;
            self->onError_ = nullptr;
        });
    }

    void close() noexcept {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            if (closed_)
                return;
            closed_ = true;
            onFrames_ = nullptr;
            onError_ = nullptr;
        }
        cv_.notify_all();
        for (auto& listener : listeners_)
            listener.cancel();
        listeners_.clear();
        {
            std::lock_guard<std::mutex> lock(mutex_);
            pending_.clear();
            readyQueue_.clear();
        }
        readers_.clear();
        demandGuard_.reset();
    }

    std::vector<Reader<CameraFrame>> readers_;
    std::vector<Listener> listeners_;
    std::shared_ptr<void> demandGuard_;
    std::mutex mutex_;
    std::condition_variable cv_;
    bool closed_{false};
    std::vector<tl::optional<::rosa::direct::Lease<CameraFrame>>> pending_;
    std::deque<CameraFrameSet> readyQueue_;
    tl::optional<FailureType> lastError_;
    std::function<void(CameraFrameSet)> onFrames_;
    std::function<void(const FailureType&)> onError_;
};

CameraFrameStream::CameraFrameStream(std::shared_ptr<Impl> impl) noexcept : impl_(std::move(impl)) {
}

CameraFrameStream::CameraFrameStream(CameraFrameStream&&) noexcept = default;
CameraFrameStream& CameraFrameStream::operator=(CameraFrameStream&&) noexcept = default;
CameraFrameStream::~CameraFrameStream() = default;

CameraFrameStream::operator bool() const noexcept {
    return impl_ != nullptr;
}

tl::expected<CameraFrameSet, CameraFrameStream::FailureType> CameraFrameStream::read(std::chrono::nanoseconds timeout) {
    if (!impl_)
        return tl::make_unexpected(FailureType(::rosa::remote::TransportError::kDisconnected));
    return impl_->read(timeout);
}

tl::expected<tl::optional<CameraFrameSet>, CameraFrameStream::FailureType> CameraFrameStream::tryRead() {
    if (!impl_)
        return tl::make_unexpected(FailureType(::rosa::remote::TransportError::kDisconnected));
    return impl_->tryRead();
}

tl::expected<Listener, CameraFrameStream::FailureType> CameraFrameStream::listen(
    std::function<void(CameraFrameSet)> onFrames, std::function<void(const FailureType&)> onError) {
    if (!impl_)
        return tl::make_unexpected(FailureType(::rosa::remote::TransportError::kDisconnected));
    return impl_->listen(std::move(onFrames), std::move(onError));
}

void CameraFrameStream::close() noexcept {
    if (impl_) {
        impl_->close();
        impl_.reset();
    }
}

namespace detail {
tl::expected<CameraFrameStream, CameraFailure> CameraFrameStreamAccess::make(std::vector<Reader<CameraFrame>> readers,
                                                                             std::shared_ptr<void> demandGuard) {
    if (readers.empty())
        return tl::make_unexpected(CameraFailure(::rosa::remote::TransportError::kProtocol));
    auto impl = std::make_shared<CameraFrameStream::Impl>(std::move(readers), std::move(demandGuard));
    if (auto started = impl->startAggregator(); !started)
        return tl::make_unexpected(started.error());
    return CameraFrameStream(std::move(impl));
}
} // namespace detail

Camera::Camera(std::shared_ptr<CameraService> service, std::string cameraId)
    : service_(std::move(service)), cameraId_(std::move(cameraId)) {
    Expects(service_ != nullptr);
}

Camera::~Camera() = default;

const std::string& Camera::cameraId() const noexcept {
    return cameraId_;
}

tl::expected<CameraDescriptor, Camera::OpFailureType> Camera::queryDescriptor() const {
    auto info = service_->queryDescriptor(cameraId_);
    if (!info) {
        auto reason = info.error().getIf<::rosa::remote::TransportError>();
        return tl::make_unexpected(OpFailureType(reason ? *reason : ::rosa::remote::TransportError::kUnknown,
                                                 info.error().code(), info.error().message()));
    }
    if (!*info)
        return tl::make_unexpected(OpFailureType(CameraError::kCameraNotFound));
    return std::move(**info);
}

tl::expected<CameraStatusView, Camera::OpFailureType> Camera::status() const {
    return service_->observeStatus(cameraId_);
}

tl::expected<CameraCalibrationView, Camera::OpFailureType> Camera::calibration() const {
    return service_->observeCalibration(cameraId_);
}

tl::expected<CameraFrameStream, Camera::OpFailureType> Camera::observeFrames(
    gsl::span<const std::string_view> streamIds) const {
    return service_->observeFrames(cameraId_, streamIds);
}

tl::expected<CameraFrameSet, Camera::OpFailureType> Camera::captureFrames(
    gsl::span<const std::string_view> streamIds, tl::optional<std::chrono::nanoseconds> timeout) const {
    return service_->captureFrames(cameraId_, streamIds, timeout);
}

tl::expected<StreamProfile, Camera::OpFailureType> Camera::queryStreamProfile(std::string_view streamId) const {
    return service_->queryStreamProfile(cameraId_, streamId);
}

CameraResult Camera::setStreamProfile(std::string_view streamId, const StreamProfile& profile) {
    return service_->setStreamProfile(cameraId_, streamId, profile);
}

} // namespace rosa::hardware::direct
