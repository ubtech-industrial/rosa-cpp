// ts2x-generated: DO NOT EDIT.
#include "rosa/hardware/detail/HardwareCodec.h"

namespace rosa::hardware {
namespace detail {

::tl::expected<::std::chrono::time_point<::std::chrono::steady_clock, ::std::chrono::duration<int64_t, ::std::nano>>,
               TransportFailure>
decodeUptime(int64_t ticks) {
    if (ticks < 0) {
        return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "negative Uptime"));
    }
    return ::std::chrono::time_point<::std::chrono::steady_clock, ::std::chrono::duration<int64_t, ::std::nano>>(
        ::std::chrono::duration<int64_t, ::std::nano>(ticks));
}

int64_t encodeUptime(const ::std::chrono::time_point<::std::chrono::steady_clock,
                                                     ::std::chrono::duration<int64_t, ::std::nano>>& domain) {
    const int64_t ticks = domain.time_since_epoch().count();
    if (ticks < 0)
        throw ::std::invalid_argument("negative Uptime");
    return ticks;
}

::tl::expected<::rosa::hardware::CameraCalibration, TransportFailure> decodeCameraCalibration(
    const ::rosa::hardware::grpc::CameraCalibration& wire) {
    ::rosa::hardware::CameraCalibration decoded;
    decoded.binningX = wire.binning_x();
    decoded.binningY = wire.binning_y();
    {
        ::std::vector<double> collected;
        for (const auto& element : wire.d()) {
            collected.push_back(element);
        }
        decoded.d = ::std::move(collected);
    }
    decoded.distortionModel = wire.distortion_model();
    decoded.frameId = wire.frame_id();
    decoded.height = wire.height();
    {
        ::std::vector<double> collected;
        for (const auto& element : wire.k()) {
            collected.push_back(element);
        }
        decoded.k = ::std::move(collected);
    }
    {
        ::std::vector<double> collected;
        for (const auto& element : wire.p()) {
            collected.push_back(element);
        }
        decoded.p = ::std::move(collected);
    }
    {
        ::std::vector<double> collected;
        for (const auto& element : wire.r()) {
            collected.push_back(element);
        }
        decoded.r = ::std::move(collected);
    }
    if (!wire.has_roi()) {
        return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field roi"));
    }
    auto roi_value = decodeRegionOfInterest(wire.roi());
    if (!roi_value) {
        return ::tl::unexpected(decodeAt(roi_value.error(), "roi"));
    }
    decoded.roi = ::std::move(*roi_value);
    decoded.streamId = wire.stream_id();
    decoded.timestamp = ::std::chrono::time_point<::std::chrono::system_clock, ::std::chrono::nanoseconds>(
        ::std::chrono::nanoseconds(wire.timestamp()));
    decoded.width = wire.width();
    return decoded;
}

::rosa::hardware::grpc::CameraCalibration encodeCameraCalibration(const ::rosa::hardware::CameraCalibration& domain) {
    ::rosa::hardware::grpc::CameraCalibration wire;
    wire.set_binning_x(domain.binningX);
    wire.set_binning_y(domain.binningY);
    for (const auto& item : domain.d) {
        wire.add_d(item);
    }
    wire.set_distortion_model(domain.distortionModel);
    wire.set_frame_id(domain.frameId);
    wire.set_height(domain.height);
    for (const auto& item : domain.k) {
        wire.add_k(item);
    }
    for (const auto& item : domain.p) {
        wire.add_p(item);
    }
    for (const auto& item : domain.r) {
        wire.add_r(item);
    }
    *wire.mutable_roi() = encodeRegionOfInterest(domain.roi);
    wire.set_stream_id(domain.streamId);
    wire.set_timestamp(
        ::std::chrono::duration_cast<::std::chrono::nanoseconds>((domain.timestamp).time_since_epoch()).count());
    wire.set_width(domain.width);
    return wire;
}

::tl::expected<::rosa::hardware::CameraDeviceInfo, TransportFailure> decodeCameraDeviceInfo(
    const ::rosa::hardware::grpc::CameraDeviceInfo& wire) {
    ::rosa::hardware::CameraDeviceInfo decoded;
    decoded.cameraId = wire.camera_id();
    if (wire.has_model()) {
        decoded.model = wire.model();
    }
    {
        ::std::vector<::rosa::hardware::StreamDescriptor> collected;
        for (const auto& element : wire.supported_streams()) {
            auto leaf_value = decodeStreamDescriptor(element);
            if (!leaf_value) {
                return ::tl::unexpected(
                    decodeAt(leaf_value.error(), "supported_streams[" + ::std::to_string(collected.size()) + "]"));
            }
            collected.push_back(::std::move(*leaf_value));
        }
        decoded.supportedStreams = ::std::move(collected);
    }
    auto type_value = decodeCameraType(static_cast<::rosa::hardware::grpc::CameraType>(wire.type()));
    if (!type_value) {
        return ::tl::unexpected(decodeAt(type_value.error(), "type"));
    }
    decoded.type = ::std::move(*type_value);
    if (wire.has_vendor()) {
        decoded.vendor = wire.vendor();
    }
    return decoded;
}

::rosa::hardware::grpc::CameraDeviceInfo encodeCameraDeviceInfo(const ::rosa::hardware::CameraDeviceInfo& domain) {
    ::rosa::hardware::grpc::CameraDeviceInfo wire;
    wire.set_camera_id(domain.cameraId);
    if (domain.model) {
        wire.set_model(*domain.model);
    }
    for (const auto& item : domain.supportedStreams) {
        *wire.add_supported_streams() = encodeStreamDescriptor(item);
    }
    wire.set_type(encodeCameraType(domain.type));
    if (domain.vendor) {
        wire.set_vendor(*domain.vendor);
    }
    return wire;
}

::tl::expected<::rosa::hardware::CameraFrame, TransportFailure> decodeCameraFrame(
    const ::rosa::hardware::grpc::CameraFrame& wire) {
    ::rosa::hardware::CameraFrame decoded;
    decoded.data = codec_bytes_from_wire(wire.data());
    decoded.encoding = wire.encoding();
    decoded.frameId = wire.frame_id();
    decoded.height = wire.height();
    decoded.isBigEndian = wire.is_big_endian();
    decoded.step = wire.step();
    decoded.streamId = wire.stream_id();
    decoded.timestamp = ::std::chrono::time_point<::std::chrono::system_clock, ::std::chrono::nanoseconds>(
        ::std::chrono::nanoseconds(wire.timestamp()));
    decoded.width = wire.width();
    return decoded;
}

::rosa::hardware::grpc::CameraFrame encodeCameraFrame(const ::rosa::hardware::CameraFrame& domain) {
    ::rosa::hardware::grpc::CameraFrame wire;
    wire.set_data(codec_bytes_to_wire(domain.data));
    wire.set_encoding(domain.encoding);
    wire.set_frame_id(domain.frameId);
    wire.set_height(domain.height);
    wire.set_is_big_endian(domain.isBigEndian);
    wire.set_step(domain.step);
    wire.set_stream_id(domain.streamId);
    wire.set_timestamp(
        ::std::chrono::duration_cast<::std::chrono::nanoseconds>((domain.timestamp).time_since_epoch()).count());
    wire.set_width(domain.width);
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::hardware::CaptureError, ::rosa::TransportError>, TransportFailure>
decodeCameraServiceCaptureFrameError(const ::rosa::hardware::grpc::CameraServiceCaptureFrameError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::hardware::grpc::CameraServiceCaptureFrameError::kCaptureError: {
        auto reason = decodeCaptureError(static_cast<::rosa::hardware::grpc::CaptureError>(wire.capture_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::hardware::CaptureError, ::rosa::TransportError>(::std::move(*reason),
                                                                                       wire.code(), wire.message());
    }
    case ::rosa::hardware::grpc::CameraServiceCaptureFrameError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::hardware::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::hardware::CaptureError, ::rosa::TransportError>(::std::move(*reason),
                                                                                       wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::hardware::grpc::CameraServiceCaptureFrameError encodeCameraServiceCaptureFrameError(
    const ::rosa::Failure<::rosa::hardware::CaptureError, ::rosa::TransportError>& domain) {
    ::rosa::hardware::grpc::CameraServiceCaptureFrameError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::hardware::CaptureError>()) {
        wire.set_capture_error(encodeCaptureError(*domain.getIf<::rosa::hardware::CaptureError>()));
    }
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<CameraServiceCaptureFrameRequestArguments, TransportFailure> decodeCameraServiceCaptureFrameRequest(
    const ::rosa::hardware::grpc::CameraServiceCaptureFrameRequest& wire) {
    CameraServiceCaptureFrameRequestArguments decoded;
    decoded.cameraId = wire.camera_id();
    decoded.streamId = wire.stream_id();
    return decoded;
}

::rosa::hardware::grpc::CameraServiceCaptureFrameRequest encodeCameraServiceCaptureFrameRequest(
    const CameraServiceCaptureFrameRequestArguments& domain) {
    ::rosa::hardware::grpc::CameraServiceCaptureFrameRequest wire;
    wire.set_camera_id(domain.cameraId);
    wire.set_stream_id(domain.streamId);
    return wire;
}

::tl::expected<::tl::expected<::rosa::hardware::CameraFrame,
                              ::rosa::Failure<::rosa::hardware::CaptureError, ::rosa::TransportError>>,
               TransportFailure>
decodeCameraServiceCaptureFrameResponse(const ::rosa::hardware::grpc::CameraServiceCaptureFrameResponse& wire) {
    if (wire.result_case() == ::rosa::hardware::grpc::CameraServiceCaptureFrameResponse::kError) {
        auto decoded = decodeCameraServiceCaptureFrameError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<::rosa::hardware::CameraFrame,
                              ::rosa::Failure<::rosa::hardware::CaptureError, ::rosa::TransportError>>(
            ::tl::unexpected(::std::move(*decoded)));
    }
    ::rosa::hardware::CameraFrame decoded;
    if (!wire.has_ok()) {
        return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field ok"));
    }
    auto ok_value = decodeCameraFrame(wire.ok());
    if (!ok_value) {
        return ::tl::unexpected(decodeAt(ok_value.error(), "ok"));
    }
    decoded = ::std::move(*ok_value);
    return ::tl::expected<::rosa::hardware::CameraFrame,
                          ::rosa::Failure<::rosa::hardware::CaptureError, ::rosa::TransportError>>(
        ::std::move(decoded));
}

::rosa::hardware::grpc::CameraServiceCaptureFrameResponse encodeCameraServiceCaptureFrameResponse(
    const ::tl::expected<::rosa::hardware::CameraFrame,
                         ::rosa::Failure<::rosa::hardware::CaptureError, ::rosa::TransportError>>& domain) {
    ::rosa::hardware::grpc::CameraServiceCaptureFrameResponse wire;
    if (domain.has_value()) {
        *wire.mutable_ok() = encodeCameraFrame(domain.value());
    } else {
        *wire.mutable_error() = encodeCameraServiceCaptureFrameError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::hardware::CaptureError, ::rosa::TransportError>, TransportFailure>
decodeCameraServiceCaptureFramesError(const ::rosa::hardware::grpc::CameraServiceCaptureFramesError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::hardware::grpc::CameraServiceCaptureFramesError::kCaptureError: {
        auto reason = decodeCaptureError(static_cast<::rosa::hardware::grpc::CaptureError>(wire.capture_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::hardware::CaptureError, ::rosa::TransportError>(::std::move(*reason),
                                                                                       wire.code(), wire.message());
    }
    case ::rosa::hardware::grpc::CameraServiceCaptureFramesError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::hardware::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::hardware::CaptureError, ::rosa::TransportError>(::std::move(*reason),
                                                                                       wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::hardware::grpc::CameraServiceCaptureFramesError encodeCameraServiceCaptureFramesError(
    const ::rosa::Failure<::rosa::hardware::CaptureError, ::rosa::TransportError>& domain) {
    ::rosa::hardware::grpc::CameraServiceCaptureFramesError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::hardware::CaptureError>()) {
        wire.set_capture_error(encodeCaptureError(*domain.getIf<::rosa::hardware::CaptureError>()));
    }
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<CameraServiceCaptureFramesRequestArguments, TransportFailure> decodeCameraServiceCaptureFramesRequest(
    const ::rosa::hardware::grpc::CameraServiceCaptureFramesRequest& wire) {
    CameraServiceCaptureFramesRequestArguments decoded;
    decoded.cameraId = wire.camera_id();
    {
        ::std::vector<::std::string> collected;
        for (const auto& element : wire.stream_ids()) {
            collected.push_back(element);
        }
        decoded.streamIds = ::std::move(collected);
    }
    return decoded;
}

::rosa::hardware::grpc::CameraServiceCaptureFramesRequest encodeCameraServiceCaptureFramesRequest(
    const CameraServiceCaptureFramesRequestArguments& domain) {
    ::rosa::hardware::grpc::CameraServiceCaptureFramesRequest wire;
    wire.set_camera_id(domain.cameraId);
    for (const auto& item : domain.streamIds) {
        wire.add_stream_ids(item);
    }
    return wire;
}

::tl::expected<::tl::expected<::std::vector<::rosa::hardware::CameraFrame>,
                              ::rosa::Failure<::rosa::hardware::CaptureError, ::rosa::TransportError>>,
               TransportFailure>
decodeCameraServiceCaptureFramesResponse(const ::rosa::hardware::grpc::CameraServiceCaptureFramesResponse& wire) {
    if (wire.result_case() == ::rosa::hardware::grpc::CameraServiceCaptureFramesResponse::kError) {
        auto decoded = decodeCameraServiceCaptureFramesError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<::std::vector<::rosa::hardware::CameraFrame>,
                              ::rosa::Failure<::rosa::hardware::CaptureError, ::rosa::TransportError>>(
            ::tl::unexpected(::std::move(*decoded)));
    }
    ::std::vector<::rosa::hardware::CameraFrame> decoded;
    if (!wire.has_ok()) {
        return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field ok"));
    }
    {
        ::std::vector<::rosa::hardware::CameraFrame> collected;
        for (const auto& element : wire.ok().value()) {
            auto leaf_value = decodeCameraFrame(element);
            if (!leaf_value) {
                return ::tl::unexpected(
                    decodeAt(leaf_value.error(), "value[" + ::std::to_string(collected.size()) + "]"));
            }
            collected.push_back(::std::move(*leaf_value));
        }
        decoded = ::std::move(collected);
    }
    return ::tl::expected<::std::vector<::rosa::hardware::CameraFrame>,
                          ::rosa::Failure<::rosa::hardware::CaptureError, ::rosa::TransportError>>(
        ::std::move(decoded));
}

::rosa::hardware::grpc::CameraServiceCaptureFramesResponse encodeCameraServiceCaptureFramesResponse(
    const ::tl::expected<::std::vector<::rosa::hardware::CameraFrame>,
                         ::rosa::Failure<::rosa::hardware::CaptureError, ::rosa::TransportError>>& domain) {
    ::rosa::hardware::grpc::CameraServiceCaptureFramesResponse wire;
    if (domain.has_value()) {
        wire.mutable_ok();
        for (const auto& item : domain.value()) {
            *(*wire.mutable_ok()).add_value() = encodeCameraFrame(item);
        }
    } else {
        *wire.mutable_error() = encodeCameraServiceCaptureFramesError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::TransportError>, TransportFailure> decodeCameraServiceCloseError(
    const ::rosa::hardware::grpc::CameraServiceCloseError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::hardware::grpc::CameraServiceCloseError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::hardware::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::TransportError>(::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::hardware::grpc::CameraServiceCloseError encodeCameraServiceCloseError(
    const ::rosa::Failure<::rosa::TransportError>& domain) {
    ::rosa::hardware::grpc::CameraServiceCloseError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<CameraServiceCloseRequestArguments, TransportFailure> decodeCameraServiceCloseRequest(
    const ::rosa::hardware::grpc::CameraServiceCloseRequest& wire) {
    CameraServiceCloseRequestArguments decoded;
    decoded.cameraId = wire.camera_id();
    return decoded;
}

::rosa::hardware::grpc::CameraServiceCloseRequest encodeCameraServiceCloseRequest(
    const CameraServiceCloseRequestArguments& domain) {
    ::rosa::hardware::grpc::CameraServiceCloseRequest wire;
    wire.set_camera_id(domain.cameraId);
    return wire;
}

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>, TransportFailure>
decodeCameraServiceCloseResponse(const ::rosa::hardware::grpc::CameraServiceCloseResponse& wire) {
    if (wire.result_case() == ::rosa::hardware::grpc::CameraServiceCloseResponse::kError) {
        auto decoded = decodeCameraServiceCloseError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>(::tl::unexpected(::std::move(*decoded)));
    }
    return ::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>();
}

::rosa::hardware::grpc::CameraServiceCloseResponse encodeCameraServiceCloseResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>& domain) {
    ::rosa::hardware::grpc::CameraServiceCloseResponse wire;
    if (domain.has_value()) {
        // A void success sets no arm.
    } else {
        *wire.mutable_error() = encodeCameraServiceCloseError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::TransportError>, TransportFailure> decodeCameraServiceGetDeviceInfoError(
    const ::rosa::hardware::grpc::CameraServiceGetDeviceInfoError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::hardware::grpc::CameraServiceGetDeviceInfoError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::hardware::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::TransportError>(::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::hardware::grpc::CameraServiceGetDeviceInfoError encodeCameraServiceGetDeviceInfoError(
    const ::rosa::Failure<::rosa::TransportError>& domain) {
    ::rosa::hardware::grpc::CameraServiceGetDeviceInfoError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<CameraServiceGetDeviceInfoRequestArguments, TransportFailure> decodeCameraServiceGetDeviceInfoRequest(
    const ::rosa::hardware::grpc::CameraServiceGetDeviceInfoRequest& wire) {
    CameraServiceGetDeviceInfoRequestArguments decoded;
    decoded.cameraId = wire.camera_id();
    return decoded;
}

::rosa::hardware::grpc::CameraServiceGetDeviceInfoRequest encodeCameraServiceGetDeviceInfoRequest(
    const CameraServiceGetDeviceInfoRequestArguments& domain) {
    ::rosa::hardware::grpc::CameraServiceGetDeviceInfoRequest wire;
    wire.set_camera_id(domain.cameraId);
    return wire;
}

::tl::expected<
    ::tl::expected<::tl::optional<::rosa::hardware::CameraDeviceInfo>, ::rosa::Failure<::rosa::TransportError>>,
    TransportFailure>
decodeCameraServiceGetDeviceInfoResponse(const ::rosa::hardware::grpc::CameraServiceGetDeviceInfoResponse& wire) {
    if (wire.result_case() == ::rosa::hardware::grpc::CameraServiceGetDeviceInfoResponse::kError) {
        auto decoded = decodeCameraServiceGetDeviceInfoError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<::tl::optional<::rosa::hardware::CameraDeviceInfo>,
                              ::rosa::Failure<::rosa::TransportError>>(::tl::unexpected(::std::move(*decoded)));
    }
    ::tl::optional<::rosa::hardware::CameraDeviceInfo> decoded;
    if (wire.has_ok()) {
        auto ok_value = decodeCameraDeviceInfo(wire.ok());
        if (!ok_value) {
            return ::tl::unexpected(decodeAt(ok_value.error(), "ok"));
        }
        decoded = ::std::move(*ok_value);
    }
    return ::tl::expected<::tl::optional<::rosa::hardware::CameraDeviceInfo>, ::rosa::Failure<::rosa::TransportError>>(
        ::std::move(decoded));
}

::rosa::hardware::grpc::CameraServiceGetDeviceInfoResponse encodeCameraServiceGetDeviceInfoResponse(
    const ::tl::expected<::tl::optional<::rosa::hardware::CameraDeviceInfo>, ::rosa::Failure<::rosa::TransportError>>&
        domain) {
    ::rosa::hardware::grpc::CameraServiceGetDeviceInfoResponse wire;
    if (domain.has_value()) {
        if (domain.value()) {
            *wire.mutable_ok() = encodeCameraDeviceInfo(*domain.value());
        }
    } else {
        *wire.mutable_error() = encodeCameraServiceGetDeviceInfoError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::TransportError>, TransportFailure> decodeCameraServiceGetStreamProfileError(
    const ::rosa::hardware::grpc::CameraServiceGetStreamProfileError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::hardware::grpc::CameraServiceGetStreamProfileError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::hardware::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::TransportError>(::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::hardware::grpc::CameraServiceGetStreamProfileError encodeCameraServiceGetStreamProfileError(
    const ::rosa::Failure<::rosa::TransportError>& domain) {
    ::rosa::hardware::grpc::CameraServiceGetStreamProfileError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<CameraServiceGetStreamProfileRequestArguments, TransportFailure>
decodeCameraServiceGetStreamProfileRequest(const ::rosa::hardware::grpc::CameraServiceGetStreamProfileRequest& wire) {
    CameraServiceGetStreamProfileRequestArguments decoded;
    decoded.cameraId = wire.camera_id();
    decoded.streamId = wire.stream_id();
    return decoded;
}

::rosa::hardware::grpc::CameraServiceGetStreamProfileRequest encodeCameraServiceGetStreamProfileRequest(
    const CameraServiceGetStreamProfileRequestArguments& domain) {
    ::rosa::hardware::grpc::CameraServiceGetStreamProfileRequest wire;
    wire.set_camera_id(domain.cameraId);
    wire.set_stream_id(domain.streamId);
    return wire;
}

::tl::expected<::tl::expected<::tl::optional<::rosa::hardware::StreamProfile>, ::rosa::Failure<::rosa::TransportError>>,
               TransportFailure>
decodeCameraServiceGetStreamProfileResponse(const ::rosa::hardware::grpc::CameraServiceGetStreamProfileResponse& wire) {
    if (wire.result_case() == ::rosa::hardware::grpc::CameraServiceGetStreamProfileResponse::kError) {
        auto decoded = decodeCameraServiceGetStreamProfileError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<::tl::optional<::rosa::hardware::StreamProfile>, ::rosa::Failure<::rosa::TransportError>>(
            ::tl::unexpected(::std::move(*decoded)));
    }
    ::tl::optional<::rosa::hardware::StreamProfile> decoded;
    if (wire.has_ok()) {
        auto ok_value = decodeStreamProfile(wire.ok());
        if (!ok_value) {
            return ::tl::unexpected(decodeAt(ok_value.error(), "ok"));
        }
        decoded = ::std::move(*ok_value);
    }
    return ::tl::expected<::tl::optional<::rosa::hardware::StreamProfile>, ::rosa::Failure<::rosa::TransportError>>(
        ::std::move(decoded));
}

::rosa::hardware::grpc::CameraServiceGetStreamProfileResponse encodeCameraServiceGetStreamProfileResponse(
    const ::tl::expected<::tl::optional<::rosa::hardware::StreamProfile>, ::rosa::Failure<::rosa::TransportError>>&
        domain) {
    ::rosa::hardware::grpc::CameraServiceGetStreamProfileResponse wire;
    if (domain.has_value()) {
        if (domain.value()) {
            *wire.mutable_ok() = encodeStreamProfile(*domain.value());
        }
    } else {
        *wire.mutable_error() = encodeCameraServiceGetStreamProfileError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::TransportError>, TransportFailure> decodeCameraServiceListCalibrationsError(
    const ::rosa::hardware::grpc::CameraServiceListCalibrationsError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::hardware::grpc::CameraServiceListCalibrationsError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::hardware::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::TransportError>(::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::hardware::grpc::CameraServiceListCalibrationsError encodeCameraServiceListCalibrationsError(
    const ::rosa::Failure<::rosa::TransportError>& domain) {
    ::rosa::hardware::grpc::CameraServiceListCalibrationsError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<CameraServiceListCalibrationsRequestArguments, TransportFailure>
decodeCameraServiceListCalibrationsRequest(const ::rosa::hardware::grpc::CameraServiceListCalibrationsRequest& wire) {
    CameraServiceListCalibrationsRequestArguments decoded;
    decoded.cameraId = wire.camera_id();
    return decoded;
}

::rosa::hardware::grpc::CameraServiceListCalibrationsRequest encodeCameraServiceListCalibrationsRequest(
    const CameraServiceListCalibrationsRequestArguments& domain) {
    ::rosa::hardware::grpc::CameraServiceListCalibrationsRequest wire;
    wire.set_camera_id(domain.cameraId);
    return wire;
}

::tl::expected<
    ::tl::expected<::std::vector<::rosa::hardware::CameraCalibration>, ::rosa::Failure<::rosa::TransportError>>,
    TransportFailure>
decodeCameraServiceListCalibrationsResponse(const ::rosa::hardware::grpc::CameraServiceListCalibrationsResponse& wire) {
    if (wire.result_case() == ::rosa::hardware::grpc::CameraServiceListCalibrationsResponse::kError) {
        auto decoded = decodeCameraServiceListCalibrationsError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<::std::vector<::rosa::hardware::CameraCalibration>,
                              ::rosa::Failure<::rosa::TransportError>>(::tl::unexpected(::std::move(*decoded)));
    }
    ::std::vector<::rosa::hardware::CameraCalibration> decoded;
    if (!wire.has_ok()) {
        return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field ok"));
    }
    {
        ::std::vector<::rosa::hardware::CameraCalibration> collected;
        for (const auto& element : wire.ok().value()) {
            auto leaf_value = decodeCameraCalibration(element);
            if (!leaf_value) {
                return ::tl::unexpected(
                    decodeAt(leaf_value.error(), "value[" + ::std::to_string(collected.size()) + "]"));
            }
            collected.push_back(::std::move(*leaf_value));
        }
        decoded = ::std::move(collected);
    }
    return ::tl::expected<::std::vector<::rosa::hardware::CameraCalibration>, ::rosa::Failure<::rosa::TransportError>>(
        ::std::move(decoded));
}

::rosa::hardware::grpc::CameraServiceListCalibrationsResponse encodeCameraServiceListCalibrationsResponse(
    const ::tl::expected<::std::vector<::rosa::hardware::CameraCalibration>, ::rosa::Failure<::rosa::TransportError>>&
        domain) {
    ::rosa::hardware::grpc::CameraServiceListCalibrationsResponse wire;
    if (domain.has_value()) {
        wire.mutable_ok();
        for (const auto& item : domain.value()) {
            *(*wire.mutable_ok()).add_value() = encodeCameraCalibration(item);
        }
    } else {
        *wire.mutable_error() = encodeCameraServiceListCalibrationsError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::TransportError>, TransportFailure> decodeCameraServiceListCameraIdsError(
    const ::rosa::hardware::grpc::CameraServiceListCameraIdsError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::hardware::grpc::CameraServiceListCameraIdsError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::hardware::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::TransportError>(::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::hardware::grpc::CameraServiceListCameraIdsError encodeCameraServiceListCameraIdsError(
    const ::rosa::Failure<::rosa::TransportError>& domain) {
    ::rosa::hardware::grpc::CameraServiceListCameraIdsError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<CameraServiceListCameraIdsRequestArguments, TransportFailure> decodeCameraServiceListCameraIdsRequest(
    const ::rosa::hardware::grpc::CameraServiceListCameraIdsRequest&) {
    CameraServiceListCameraIdsRequestArguments decoded;
    return decoded;
}

::rosa::hardware::grpc::CameraServiceListCameraIdsRequest encodeCameraServiceListCameraIdsRequest(
    const CameraServiceListCameraIdsRequestArguments&) {
    ::rosa::hardware::grpc::CameraServiceListCameraIdsRequest wire;
    return wire;
}

::tl::expected<::tl::expected<::std::vector<::std::string>, ::rosa::Failure<::rosa::TransportError>>, TransportFailure>
decodeCameraServiceListCameraIdsResponse(const ::rosa::hardware::grpc::CameraServiceListCameraIdsResponse& wire) {
    if (wire.result_case() == ::rosa::hardware::grpc::CameraServiceListCameraIdsResponse::kError) {
        auto decoded = decodeCameraServiceListCameraIdsError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<::std::vector<::std::string>, ::rosa::Failure<::rosa::TransportError>>(
            ::tl::unexpected(::std::move(*decoded)));
    }
    ::std::vector<::std::string> decoded;
    if (!wire.has_ok()) {
        return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field ok"));
    }
    {
        ::std::vector<::std::string> collected;
        for (const auto& element : wire.ok().value()) {
            collected.push_back(element);
        }
        decoded = ::std::move(collected);
    }
    return ::tl::expected<::std::vector<::std::string>, ::rosa::Failure<::rosa::TransportError>>(::std::move(decoded));
}

::rosa::hardware::grpc::CameraServiceListCameraIdsResponse encodeCameraServiceListCameraIdsResponse(
    const ::tl::expected<::std::vector<::std::string>, ::rosa::Failure<::rosa::TransportError>>& domain) {
    ::rosa::hardware::grpc::CameraServiceListCameraIdsResponse wire;
    if (domain.has_value()) {
        wire.mutable_ok();
        for (const auto& item : domain.value()) {
            (*wire.mutable_ok()).add_value(item);
        }
    } else {
        *wire.mutable_error() = encodeCameraServiceListCameraIdsError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::TransportError>, TransportFailure> decodeCameraServiceListCamerasError(
    const ::rosa::hardware::grpc::CameraServiceListCamerasError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::hardware::grpc::CameraServiceListCamerasError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::hardware::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::TransportError>(::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::hardware::grpc::CameraServiceListCamerasError encodeCameraServiceListCamerasError(
    const ::rosa::Failure<::rosa::TransportError>& domain) {
    ::rosa::hardware::grpc::CameraServiceListCamerasError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<CameraServiceListCamerasRequestArguments, TransportFailure> decodeCameraServiceListCamerasRequest(
    const ::rosa::hardware::grpc::CameraServiceListCamerasRequest&) {
    CameraServiceListCamerasRequestArguments decoded;
    return decoded;
}

::rosa::hardware::grpc::CameraServiceListCamerasRequest encodeCameraServiceListCamerasRequest(
    const CameraServiceListCamerasRequestArguments&) {
    ::rosa::hardware::grpc::CameraServiceListCamerasRequest wire;
    return wire;
}

::tl::expected<
    ::tl::expected<::std::vector<::rosa::hardware::CameraDeviceInfo>, ::rosa::Failure<::rosa::TransportError>>,
    TransportFailure>
decodeCameraServiceListCamerasResponse(const ::rosa::hardware::grpc::CameraServiceListCamerasResponse& wire) {
    if (wire.result_case() == ::rosa::hardware::grpc::CameraServiceListCamerasResponse::kError) {
        auto decoded = decodeCameraServiceListCamerasError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<::std::vector<::rosa::hardware::CameraDeviceInfo>,
                              ::rosa::Failure<::rosa::TransportError>>(::tl::unexpected(::std::move(*decoded)));
    }
    ::std::vector<::rosa::hardware::CameraDeviceInfo> decoded;
    if (!wire.has_ok()) {
        return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field ok"));
    }
    {
        ::std::vector<::rosa::hardware::CameraDeviceInfo> collected;
        for (const auto& element : wire.ok().value()) {
            auto leaf_value = decodeCameraDeviceInfo(element);
            if (!leaf_value) {
                return ::tl::unexpected(
                    decodeAt(leaf_value.error(), "value[" + ::std::to_string(collected.size()) + "]"));
            }
            collected.push_back(::std::move(*leaf_value));
        }
        decoded = ::std::move(collected);
    }
    return ::tl::expected<::std::vector<::rosa::hardware::CameraDeviceInfo>, ::rosa::Failure<::rosa::TransportError>>(
        ::std::move(decoded));
}

::rosa::hardware::grpc::CameraServiceListCamerasResponse encodeCameraServiceListCamerasResponse(
    const ::tl::expected<::std::vector<::rosa::hardware::CameraDeviceInfo>, ::rosa::Failure<::rosa::TransportError>>&
        domain) {
    ::rosa::hardware::grpc::CameraServiceListCamerasResponse wire;
    if (domain.has_value()) {
        wire.mutable_ok();
        for (const auto& item : domain.value()) {
            *(*wire.mutable_ok()).add_value() = encodeCameraDeviceInfo(item);
        }
    } else {
        *wire.mutable_error() = encodeCameraServiceListCamerasError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::TransportError>, TransportFailure>
decodeCameraServiceListSupportedStreamProfilesError(
    const ::rosa::hardware::grpc::CameraServiceListSupportedStreamProfilesError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::hardware::grpc::CameraServiceListSupportedStreamProfilesError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::hardware::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::TransportError>(::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::hardware::grpc::CameraServiceListSupportedStreamProfilesError
encodeCameraServiceListSupportedStreamProfilesError(const ::rosa::Failure<::rosa::TransportError>& domain) {
    ::rosa::hardware::grpc::CameraServiceListSupportedStreamProfilesError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<CameraServiceListSupportedStreamProfilesRequestArguments, TransportFailure>
decodeCameraServiceListSupportedStreamProfilesRequest(
    const ::rosa::hardware::grpc::CameraServiceListSupportedStreamProfilesRequest& wire) {
    CameraServiceListSupportedStreamProfilesRequestArguments decoded;
    decoded.cameraId = wire.camera_id();
    return decoded;
}

::rosa::hardware::grpc::CameraServiceListSupportedStreamProfilesRequest
encodeCameraServiceListSupportedStreamProfilesRequest(
    const CameraServiceListSupportedStreamProfilesRequestArguments& domain) {
    ::rosa::hardware::grpc::CameraServiceListSupportedStreamProfilesRequest wire;
    wire.set_camera_id(domain.cameraId);
    return wire;
}

::tl::expected<::tl::expected<::std::vector<::rosa::hardware::StreamProfile>, ::rosa::Failure<::rosa::TransportError>>,
               TransportFailure>
decodeCameraServiceListSupportedStreamProfilesResponse(
    const ::rosa::hardware::grpc::CameraServiceListSupportedStreamProfilesResponse& wire) {
    if (wire.result_case() == ::rosa::hardware::grpc::CameraServiceListSupportedStreamProfilesResponse::kError) {
        auto decoded = decodeCameraServiceListSupportedStreamProfilesError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<::std::vector<::rosa::hardware::StreamProfile>, ::rosa::Failure<::rosa::TransportError>>(
            ::tl::unexpected(::std::move(*decoded)));
    }
    ::std::vector<::rosa::hardware::StreamProfile> decoded;
    if (!wire.has_ok()) {
        return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field ok"));
    }
    {
        ::std::vector<::rosa::hardware::StreamProfile> collected;
        for (const auto& element : wire.ok().value()) {
            auto leaf_value = decodeStreamProfile(element);
            if (!leaf_value) {
                return ::tl::unexpected(
                    decodeAt(leaf_value.error(), "value[" + ::std::to_string(collected.size()) + "]"));
            }
            collected.push_back(::std::move(*leaf_value));
        }
        decoded = ::std::move(collected);
    }
    return ::tl::expected<::std::vector<::rosa::hardware::StreamProfile>, ::rosa::Failure<::rosa::TransportError>>(
        ::std::move(decoded));
}

::rosa::hardware::grpc::CameraServiceListSupportedStreamProfilesResponse
encodeCameraServiceListSupportedStreamProfilesResponse(
    const ::tl::expected<::std::vector<::rosa::hardware::StreamProfile>, ::rosa::Failure<::rosa::TransportError>>&
        domain) {
    ::rosa::hardware::grpc::CameraServiceListSupportedStreamProfilesResponse wire;
    if (domain.has_value()) {
        wire.mutable_ok();
        for (const auto& item : domain.value()) {
            *(*wire.mutable_ok()).add_value() = encodeStreamProfile(item);
        }
    } else {
        *wire.mutable_error() = encodeCameraServiceListSupportedStreamProfilesError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::Issue<::rosa::TransportError>, TransportFailure> decodeCameraServiceObserveCalibrationIssue(
    const ::rosa::hardware::grpc::CameraServiceObserveCalibrationIssue& wire) {
    switch (wire.reason_case()) {
    case ::rosa::hardware::grpc::CameraServiceObserveCalibrationIssue::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::hardware::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Issue<::rosa::TransportError>(::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::hardware::grpc::CameraServiceObserveCalibrationIssue encodeCameraServiceObserveCalibrationIssue(
    const ::rosa::Issue<::rosa::TransportError>& domain) {
    ::rosa::hardware::grpc::CameraServiceObserveCalibrationIssue wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<::rosa::StateSnapshot<::rosa::hardware::CameraCalibration, ::rosa::Issue<::rosa::TransportError>>,
               TransportFailure>
decodeCameraServiceObserveCalibrationNotification(
    const ::rosa::hardware::grpc::CameraServiceObserveCalibrationNotification& wire) {
    if (wire.snapshot_case() == ::rosa::hardware::grpc::CameraServiceObserveCalibrationNotification::kCurrent) {
        ::rosa::hardware::CameraCalibration decoded;
        if (!wire.has_current()) {
            return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field current"));
        }
        auto current_value = decodeCameraCalibration(wire.current());
        if (!current_value) {
            return ::tl::unexpected(decodeAt(current_value.error(), "current"));
        }
        decoded = ::std::move(*current_value);
        return ::rosa::StateSnapshot<::rosa::hardware::CameraCalibration,
                                     ::rosa::Issue<::rosa::TransportError>>::current(::std::move(decoded));
    }
    if (wire.snapshot_case() == ::rosa::hardware::grpc::CameraServiceObserveCalibrationNotification::kStale) {
        const ::rosa::hardware::grpc::CameraServiceObserveCalibrationNotificationStale& snapshot = wire.stale();
        auto stale_issue = decodeCameraServiceObserveCalibrationIssue(snapshot.issue());
        if (!stale_issue) {
            return ::tl::unexpected(stale_issue.error());
        }
        if (snapshot.has_last()) {
            ::rosa::hardware::CameraCalibration stale_last;
            if (!snapshot.has_last()) {
                return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field last"));
            }
            auto last_value = decodeCameraCalibration(snapshot.last());
            if (!last_value) {
                return ::tl::unexpected(decodeAt(last_value.error(), "last"));
            }
            stale_last = ::std::move(*last_value);
            return ::rosa::StateSnapshot<::rosa::hardware::CameraCalibration,
                                         ::rosa::Issue<::rosa::TransportError>>::stale(::std::move(stale_last),
                                                                                       ::std::move(*stale_issue));
        }
        return ::rosa::StateSnapshot<::rosa::hardware::CameraCalibration,
                                     ::rosa::Issue<::rosa::TransportError>>::unavailable(::std::move(*stale_issue));
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing snapshot"));
}

::rosa::hardware::grpc::CameraServiceObserveCalibrationNotification
encodeCameraServiceObserveCalibrationNotificationCurrent(const ::rosa::hardware::CameraCalibration& domain) {
    ::rosa::hardware::grpc::CameraServiceObserveCalibrationNotification wire;
    *wire.mutable_current() = encodeCameraCalibration(domain);
    return wire;
}

::rosa::hardware::grpc::CameraServiceObserveCalibrationNotification
encodeCameraServiceObserveCalibrationNotificationStale(const ::rosa::hardware::CameraCalibration& last,
                                                       const ::rosa::Issue<::rosa::TransportError>& issue) {
    ::rosa::hardware::grpc::CameraServiceObserveCalibrationNotification wire;
    auto& snapshot = *wire.mutable_stale();
    *snapshot.mutable_last() = encodeCameraCalibration(last);
    *snapshot.mutable_issue() = encodeCameraServiceObserveCalibrationIssue(issue);
    return wire;
}

::rosa::hardware::grpc::CameraServiceObserveCalibrationNotification
encodeCameraServiceObserveCalibrationNotificationUnavailable(const ::rosa::Issue<::rosa::TransportError>& issue) {
    ::rosa::hardware::grpc::CameraServiceObserveCalibrationNotification wire;
    auto& snapshot = *wire.mutable_stale();
    *snapshot.mutable_issue() = encodeCameraServiceObserveCalibrationIssue(issue);
    return wire;
}

::tl::expected<CameraServiceObserveCalibrationRequestArguments, TransportFailure>
decodeCameraServiceObserveCalibrationRequest(
    const ::rosa::hardware::grpc::CameraServiceObserveCalibrationRequest& wire) {
    CameraServiceObserveCalibrationRequestArguments decoded;
    decoded.cameraId = wire.camera_id();
    decoded.streamId = wire.stream_id();
    return decoded;
}

::rosa::hardware::grpc::CameraServiceObserveCalibrationRequest encodeCameraServiceObserveCalibrationRequest(
    const CameraServiceObserveCalibrationRequestArguments& domain) {
    ::rosa::hardware::grpc::CameraServiceObserveCalibrationRequest wire;
    wire.set_camera_id(domain.cameraId);
    wire.set_stream_id(domain.streamId);
    return wire;
}

::tl::expected<::rosa::Issue<::rosa::TransportError>, TransportFailure> decodeCameraServiceObserveStatusIssue(
    const ::rosa::hardware::grpc::CameraServiceObserveStatusIssue& wire) {
    switch (wire.reason_case()) {
    case ::rosa::hardware::grpc::CameraServiceObserveStatusIssue::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::hardware::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Issue<::rosa::TransportError>(::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::hardware::grpc::CameraServiceObserveStatusIssue encodeCameraServiceObserveStatusIssue(
    const ::rosa::Issue<::rosa::TransportError>& domain) {
    ::rosa::hardware::grpc::CameraServiceObserveStatusIssue wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<::rosa::StateSnapshot<::rosa::hardware::CameraStatus, ::rosa::Issue<::rosa::TransportError>>,
               TransportFailure>
decodeCameraServiceObserveStatusNotification(
    const ::rosa::hardware::grpc::CameraServiceObserveStatusNotification& wire) {
    if (wire.snapshot_case() == ::rosa::hardware::grpc::CameraServiceObserveStatusNotification::kCurrent) {
        ::rosa::hardware::CameraStatus decoded;
        if (!wire.has_current()) {
            return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field current"));
        }
        auto current_value = decodeCameraStatus(wire.current());
        if (!current_value) {
            return ::tl::unexpected(decodeAt(current_value.error(), "current"));
        }
        decoded = ::std::move(*current_value);
        return ::rosa::StateSnapshot<::rosa::hardware::CameraStatus, ::rosa::Issue<::rosa::TransportError>>::current(
            ::std::move(decoded));
    }
    if (wire.snapshot_case() == ::rosa::hardware::grpc::CameraServiceObserveStatusNotification::kStale) {
        const ::rosa::hardware::grpc::CameraServiceObserveStatusNotificationStale& snapshot = wire.stale();
        auto stale_issue = decodeCameraServiceObserveStatusIssue(snapshot.issue());
        if (!stale_issue) {
            return ::tl::unexpected(stale_issue.error());
        }
        if (snapshot.has_last()) {
            ::rosa::hardware::CameraStatus stale_last;
            if (!snapshot.has_last()) {
                return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field last"));
            }
            auto last_value = decodeCameraStatus(snapshot.last());
            if (!last_value) {
                return ::tl::unexpected(decodeAt(last_value.error(), "last"));
            }
            stale_last = ::std::move(*last_value);
            return ::rosa::StateSnapshot<::rosa::hardware::CameraStatus, ::rosa::Issue<::rosa::TransportError>>::stale(
                ::std::move(stale_last), ::std::move(*stale_issue));
        }
        return ::rosa::StateSnapshot<::rosa::hardware::CameraStatus,
                                     ::rosa::Issue<::rosa::TransportError>>::unavailable(::std::move(*stale_issue));
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing snapshot"));
}

::rosa::hardware::grpc::CameraServiceObserveStatusNotification encodeCameraServiceObserveStatusNotificationCurrent(
    const ::rosa::hardware::CameraStatus& domain) {
    ::rosa::hardware::grpc::CameraServiceObserveStatusNotification wire;
    *wire.mutable_current() = encodeCameraStatus(domain);
    return wire;
}

::rosa::hardware::grpc::CameraServiceObserveStatusNotification encodeCameraServiceObserveStatusNotificationStale(
    const ::rosa::hardware::CameraStatus& last, const ::rosa::Issue<::rosa::TransportError>& issue) {
    ::rosa::hardware::grpc::CameraServiceObserveStatusNotification wire;
    auto& snapshot = *wire.mutable_stale();
    *snapshot.mutable_last() = encodeCameraStatus(last);
    *snapshot.mutable_issue() = encodeCameraServiceObserveStatusIssue(issue);
    return wire;
}

::rosa::hardware::grpc::CameraServiceObserveStatusNotification encodeCameraServiceObserveStatusNotificationUnavailable(
    const ::rosa::Issue<::rosa::TransportError>& issue) {
    ::rosa::hardware::grpc::CameraServiceObserveStatusNotification wire;
    auto& snapshot = *wire.mutable_stale();
    *snapshot.mutable_issue() = encodeCameraServiceObserveStatusIssue(issue);
    return wire;
}

::tl::expected<CameraServiceObserveStatusRequestArguments, TransportFailure> decodeCameraServiceObserveStatusRequest(
    const ::rosa::hardware::grpc::CameraServiceObserveStatusRequest& wire) {
    CameraServiceObserveStatusRequestArguments decoded;
    decoded.cameraId = wire.camera_id();
    return decoded;
}

::rosa::hardware::grpc::CameraServiceObserveStatusRequest encodeCameraServiceObserveStatusRequest(
    const CameraServiceObserveStatusRequestArguments& domain) {
    ::rosa::hardware::grpc::CameraServiceObserveStatusRequest wire;
    wire.set_camera_id(domain.cameraId);
    return wire;
}

::tl::expected<::rosa::Issue<::rosa::TransportError>, TransportFailure> decodeCameraServiceObserveStreamSettingsIssue(
    const ::rosa::hardware::grpc::CameraServiceObserveStreamSettingsIssue& wire) {
    switch (wire.reason_case()) {
    case ::rosa::hardware::grpc::CameraServiceObserveStreamSettingsIssue::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::hardware::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Issue<::rosa::TransportError>(::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::hardware::grpc::CameraServiceObserveStreamSettingsIssue encodeCameraServiceObserveStreamSettingsIssue(
    const ::rosa::Issue<::rosa::TransportError>& domain) {
    ::rosa::hardware::grpc::CameraServiceObserveStreamSettingsIssue wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<::rosa::StateSnapshot<::rosa::hardware::StreamSettings, ::rosa::Issue<::rosa::TransportError>>,
               TransportFailure>
decodeCameraServiceObserveStreamSettingsNotification(
    const ::rosa::hardware::grpc::CameraServiceObserveStreamSettingsNotification& wire) {
    if (wire.snapshot_case() == ::rosa::hardware::grpc::CameraServiceObserveStreamSettingsNotification::kCurrent) {
        ::rosa::hardware::StreamSettings decoded;
        if (!wire.has_current()) {
            return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field current"));
        }
        auto current_value = decodeStreamSettings(wire.current());
        if (!current_value) {
            return ::tl::unexpected(decodeAt(current_value.error(), "current"));
        }
        decoded = ::std::move(*current_value);
        return ::rosa::StateSnapshot<::rosa::hardware::StreamSettings, ::rosa::Issue<::rosa::TransportError>>::current(
            ::std::move(decoded));
    }
    if (wire.snapshot_case() == ::rosa::hardware::grpc::CameraServiceObserveStreamSettingsNotification::kStale) {
        const ::rosa::hardware::grpc::CameraServiceObserveStreamSettingsNotificationStale& snapshot = wire.stale();
        auto stale_issue = decodeCameraServiceObserveStreamSettingsIssue(snapshot.issue());
        if (!stale_issue) {
            return ::tl::unexpected(stale_issue.error());
        }
        if (snapshot.has_last()) {
            ::rosa::hardware::StreamSettings stale_last;
            if (!snapshot.has_last()) {
                return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field last"));
            }
            auto last_value = decodeStreamSettings(snapshot.last());
            if (!last_value) {
                return ::tl::unexpected(decodeAt(last_value.error(), "last"));
            }
            stale_last = ::std::move(*last_value);
            return ::rosa::StateSnapshot<::rosa::hardware::StreamSettings,
                                         ::rosa::Issue<::rosa::TransportError>>::stale(::std::move(stale_last),
                                                                                       ::std::move(*stale_issue));
        }
        return ::rosa::StateSnapshot<::rosa::hardware::StreamSettings,
                                     ::rosa::Issue<::rosa::TransportError>>::unavailable(::std::move(*stale_issue));
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing snapshot"));
}

::rosa::hardware::grpc::CameraServiceObserveStreamSettingsNotification
encodeCameraServiceObserveStreamSettingsNotificationCurrent(const ::rosa::hardware::StreamSettings& domain) {
    ::rosa::hardware::grpc::CameraServiceObserveStreamSettingsNotification wire;
    *wire.mutable_current() = encodeStreamSettings(domain);
    return wire;
}

::rosa::hardware::grpc::CameraServiceObserveStreamSettingsNotification
encodeCameraServiceObserveStreamSettingsNotificationStale(const ::rosa::hardware::StreamSettings& last,
                                                          const ::rosa::Issue<::rosa::TransportError>& issue) {
    ::rosa::hardware::grpc::CameraServiceObserveStreamSettingsNotification wire;
    auto& snapshot = *wire.mutable_stale();
    *snapshot.mutable_last() = encodeStreamSettings(last);
    *snapshot.mutable_issue() = encodeCameraServiceObserveStreamSettingsIssue(issue);
    return wire;
}

::rosa::hardware::grpc::CameraServiceObserveStreamSettingsNotification
encodeCameraServiceObserveStreamSettingsNotificationUnavailable(const ::rosa::Issue<::rosa::TransportError>& issue) {
    ::rosa::hardware::grpc::CameraServiceObserveStreamSettingsNotification wire;
    auto& snapshot = *wire.mutable_stale();
    *snapshot.mutable_issue() = encodeCameraServiceObserveStreamSettingsIssue(issue);
    return wire;
}

::tl::expected<CameraServiceObserveStreamSettingsRequestArguments, TransportFailure>
decodeCameraServiceObserveStreamSettingsRequest(
    const ::rosa::hardware::grpc::CameraServiceObserveStreamSettingsRequest& wire) {
    CameraServiceObserveStreamSettingsRequestArguments decoded;
    decoded.cameraId = wire.camera_id();
    decoded.streamId = wire.stream_id();
    return decoded;
}

::rosa::hardware::grpc::CameraServiceObserveStreamSettingsRequest encodeCameraServiceObserveStreamSettingsRequest(
    const CameraServiceObserveStreamSettingsRequestArguments& domain) {
    ::rosa::hardware::grpc::CameraServiceObserveStreamSettingsRequest wire;
    wire.set_camera_id(domain.cameraId);
    wire.set_stream_id(domain.streamId);
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::hardware::CameraControlError, ::rosa::TransportError>, TransportFailure>
decodeCameraServiceOpenError(const ::rosa::hardware::grpc::CameraServiceOpenError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::hardware::grpc::CameraServiceOpenError::kCameraControlError: {
        auto reason = decodeCameraControlError(
            static_cast<::rosa::hardware::grpc::CameraControlError>(wire.camera_control_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::hardware::CameraControlError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    case ::rosa::hardware::grpc::CameraServiceOpenError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::hardware::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::hardware::CameraControlError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::hardware::grpc::CameraServiceOpenError encodeCameraServiceOpenError(
    const ::rosa::Failure<::rosa::hardware::CameraControlError, ::rosa::TransportError>& domain) {
    ::rosa::hardware::grpc::CameraServiceOpenError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::hardware::CameraControlError>()) {
        wire.set_camera_control_error(encodeCameraControlError(*domain.getIf<::rosa::hardware::CameraControlError>()));
    }
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<CameraServiceOpenRequestArguments, TransportFailure> decodeCameraServiceOpenRequest(
    const ::rosa::hardware::grpc::CameraServiceOpenRequest& wire) {
    CameraServiceOpenRequestArguments decoded;
    decoded.cameraId = wire.camera_id();
    return decoded;
}

::rosa::hardware::grpc::CameraServiceOpenRequest encodeCameraServiceOpenRequest(
    const CameraServiceOpenRequestArguments& domain) {
    ::rosa::hardware::grpc::CameraServiceOpenRequest wire;
    wire.set_camera_id(domain.cameraId);
    return wire;
}

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::hardware::CameraControlError, ::rosa::TransportError>>,
               TransportFailure>
decodeCameraServiceOpenResponse(const ::rosa::hardware::grpc::CameraServiceOpenResponse& wire) {
    if (wire.result_case() == ::rosa::hardware::grpc::CameraServiceOpenResponse::kError) {
        auto decoded = decodeCameraServiceOpenError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<void, ::rosa::Failure<::rosa::hardware::CameraControlError, ::rosa::TransportError>>(
            ::tl::unexpected(::std::move(*decoded)));
    }
    return ::tl::expected<void, ::rosa::Failure<::rosa::hardware::CameraControlError, ::rosa::TransportError>>();
}

::rosa::hardware::grpc::CameraServiceOpenResponse encodeCameraServiceOpenResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::hardware::CameraControlError, ::rosa::TransportError>>& domain) {
    ::rosa::hardware::grpc::CameraServiceOpenResponse wire;
    if (domain.has_value()) {
        // A void success sets no arm.
    } else {
        *wire.mutable_error() = encodeCameraServiceOpenError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::hardware::CalibrationError, ::rosa::TransportError>, TransportFailure>
decodeCameraServiceSetCalibrationError(const ::rosa::hardware::grpc::CameraServiceSetCalibrationError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::hardware::grpc::CameraServiceSetCalibrationError::kCalibrationError: {
        auto reason =
            decodeCalibrationError(static_cast<::rosa::hardware::grpc::CalibrationError>(wire.calibration_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::hardware::CalibrationError, ::rosa::TransportError>(::std::move(*reason),
                                                                                           wire.code(), wire.message());
    }
    case ::rosa::hardware::grpc::CameraServiceSetCalibrationError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::hardware::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::hardware::CalibrationError, ::rosa::TransportError>(::std::move(*reason),
                                                                                           wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::hardware::grpc::CameraServiceSetCalibrationError encodeCameraServiceSetCalibrationError(
    const ::rosa::Failure<::rosa::hardware::CalibrationError, ::rosa::TransportError>& domain) {
    ::rosa::hardware::grpc::CameraServiceSetCalibrationError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::hardware::CalibrationError>()) {
        wire.set_calibration_error(encodeCalibrationError(*domain.getIf<::rosa::hardware::CalibrationError>()));
    }
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<CameraServiceSetCalibrationRequestArguments, TransportFailure> decodeCameraServiceSetCalibrationRequest(
    const ::rosa::hardware::grpc::CameraServiceSetCalibrationRequest& wire) {
    CameraServiceSetCalibrationRequestArguments decoded;
    if (!wire.has_calibration()) {
        return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field calibration"));
    }
    auto calibration_value = decodeCameraCalibration(wire.calibration());
    if (!calibration_value) {
        return ::tl::unexpected(decodeAt(calibration_value.error(), "calibration"));
    }
    decoded.calibration = ::std::move(*calibration_value);
    decoded.cameraId = wire.camera_id();
    return decoded;
}

::rosa::hardware::grpc::CameraServiceSetCalibrationRequest encodeCameraServiceSetCalibrationRequest(
    const CameraServiceSetCalibrationRequestArguments& domain) {
    ::rosa::hardware::grpc::CameraServiceSetCalibrationRequest wire;
    *wire.mutable_calibration() = encodeCameraCalibration(domain.calibration);
    wire.set_camera_id(domain.cameraId);
    return wire;
}

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::hardware::CalibrationError, ::rosa::TransportError>>,
               TransportFailure>
decodeCameraServiceSetCalibrationResponse(const ::rosa::hardware::grpc::CameraServiceSetCalibrationResponse& wire) {
    if (wire.result_case() == ::rosa::hardware::grpc::CameraServiceSetCalibrationResponse::kError) {
        auto decoded = decodeCameraServiceSetCalibrationError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<void, ::rosa::Failure<::rosa::hardware::CalibrationError, ::rosa::TransportError>>(
            ::tl::unexpected(::std::move(*decoded)));
    }
    return ::tl::expected<void, ::rosa::Failure<::rosa::hardware::CalibrationError, ::rosa::TransportError>>();
}

::rosa::hardware::grpc::CameraServiceSetCalibrationResponse encodeCameraServiceSetCalibrationResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::hardware::CalibrationError, ::rosa::TransportError>>& domain) {
    ::rosa::hardware::grpc::CameraServiceSetCalibrationResponse wire;
    if (domain.has_value()) {
        // A void success sets no arm.
    } else {
        *wire.mutable_error() = encodeCameraServiceSetCalibrationError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::hardware::StreamProfileError, ::rosa::TransportError>, TransportFailure>
decodeCameraServiceSetStreamProfileError(const ::rosa::hardware::grpc::CameraServiceSetStreamProfileError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::hardware::grpc::CameraServiceSetStreamProfileError::kStreamProfileError: {
        auto reason = decodeStreamProfileError(
            static_cast<::rosa::hardware::grpc::StreamProfileError>(wire.stream_profile_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::hardware::StreamProfileError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    case ::rosa::hardware::grpc::CameraServiceSetStreamProfileError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::hardware::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::hardware::StreamProfileError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::hardware::grpc::CameraServiceSetStreamProfileError encodeCameraServiceSetStreamProfileError(
    const ::rosa::Failure<::rosa::hardware::StreamProfileError, ::rosa::TransportError>& domain) {
    ::rosa::hardware::grpc::CameraServiceSetStreamProfileError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::hardware::StreamProfileError>()) {
        wire.set_stream_profile_error(encodeStreamProfileError(*domain.getIf<::rosa::hardware::StreamProfileError>()));
    }
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<CameraServiceSetStreamProfileRequestArguments, TransportFailure>
decodeCameraServiceSetStreamProfileRequest(const ::rosa::hardware::grpc::CameraServiceSetStreamProfileRequest& wire) {
    CameraServiceSetStreamProfileRequestArguments decoded;
    decoded.cameraId = wire.camera_id();
    if (!wire.has_profile()) {
        return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field profile"));
    }
    auto profile_value = decodeStreamProfile(wire.profile());
    if (!profile_value) {
        return ::tl::unexpected(decodeAt(profile_value.error(), "profile"));
    }
    decoded.profile = ::std::move(*profile_value);
    return decoded;
}

::rosa::hardware::grpc::CameraServiceSetStreamProfileRequest encodeCameraServiceSetStreamProfileRequest(
    const CameraServiceSetStreamProfileRequestArguments& domain) {
    ::rosa::hardware::grpc::CameraServiceSetStreamProfileRequest wire;
    wire.set_camera_id(domain.cameraId);
    *wire.mutable_profile() = encodeStreamProfile(domain.profile);
    return wire;
}

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::hardware::StreamProfileError, ::rosa::TransportError>>,
               TransportFailure>
decodeCameraServiceSetStreamProfileResponse(const ::rosa::hardware::grpc::CameraServiceSetStreamProfileResponse& wire) {
    if (wire.result_case() == ::rosa::hardware::grpc::CameraServiceSetStreamProfileResponse::kError) {
        auto decoded = decodeCameraServiceSetStreamProfileError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<void, ::rosa::Failure<::rosa::hardware::StreamProfileError, ::rosa::TransportError>>(
            ::tl::unexpected(::std::move(*decoded)));
    }
    return ::tl::expected<void, ::rosa::Failure<::rosa::hardware::StreamProfileError, ::rosa::TransportError>>();
}

::rosa::hardware::grpc::CameraServiceSetStreamProfileResponse encodeCameraServiceSetStreamProfileResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::hardware::StreamProfileError, ::rosa::TransportError>>& domain) {
    ::rosa::hardware::grpc::CameraServiceSetStreamProfileResponse wire;
    if (domain.has_value()) {
        // A void success sets no arm.
    } else {
        *wire.mutable_error() = encodeCameraServiceSetStreamProfileError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::hardware::StreamSettingsError, ::rosa::TransportError>, TransportFailure>
decodeCameraServiceSetStreamSettingsError(const ::rosa::hardware::grpc::CameraServiceSetStreamSettingsError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::hardware::grpc::CameraServiceSetStreamSettingsError::kStreamSettingsError: {
        auto reason = decodeStreamSettingsError(
            static_cast<::rosa::hardware::grpc::StreamSettingsError>(wire.stream_settings_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::hardware::StreamSettingsError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    case ::rosa::hardware::grpc::CameraServiceSetStreamSettingsError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::hardware::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::hardware::StreamSettingsError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::hardware::grpc::CameraServiceSetStreamSettingsError encodeCameraServiceSetStreamSettingsError(
    const ::rosa::Failure<::rosa::hardware::StreamSettingsError, ::rosa::TransportError>& domain) {
    ::rosa::hardware::grpc::CameraServiceSetStreamSettingsError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::hardware::StreamSettingsError>()) {
        wire.set_stream_settings_error(
            encodeStreamSettingsError(*domain.getIf<::rosa::hardware::StreamSettingsError>()));
    }
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<CameraServiceSetStreamSettingsRequestArguments, TransportFailure>
decodeCameraServiceSetStreamSettingsRequest(const ::rosa::hardware::grpc::CameraServiceSetStreamSettingsRequest& wire) {
    CameraServiceSetStreamSettingsRequestArguments decoded;
    decoded.cameraId = wire.camera_id();
    if (!wire.has_settings()) {
        return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field settings"));
    }
    auto settings_value = decodeStreamSettings(wire.settings());
    if (!settings_value) {
        return ::tl::unexpected(decodeAt(settings_value.error(), "settings"));
    }
    decoded.settings = ::std::move(*settings_value);
    return decoded;
}

::rosa::hardware::grpc::CameraServiceSetStreamSettingsRequest encodeCameraServiceSetStreamSettingsRequest(
    const CameraServiceSetStreamSettingsRequestArguments& domain) {
    ::rosa::hardware::grpc::CameraServiceSetStreamSettingsRequest wire;
    wire.set_camera_id(domain.cameraId);
    *wire.mutable_settings() = encodeStreamSettings(domain.settings);
    return wire;
}

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::hardware::StreamSettingsError, ::rosa::TransportError>>,
               TransportFailure>
decodeCameraServiceSetStreamSettingsResponse(
    const ::rosa::hardware::grpc::CameraServiceSetStreamSettingsResponse& wire) {
    if (wire.result_case() == ::rosa::hardware::grpc::CameraServiceSetStreamSettingsResponse::kError) {
        auto decoded = decodeCameraServiceSetStreamSettingsError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<void, ::rosa::Failure<::rosa::hardware::StreamSettingsError, ::rosa::TransportError>>(
            ::tl::unexpected(::std::move(*decoded)));
    }
    return ::tl::expected<void, ::rosa::Failure<::rosa::hardware::StreamSettingsError, ::rosa::TransportError>>();
}

::rosa::hardware::grpc::CameraServiceSetStreamSettingsResponse encodeCameraServiceSetStreamSettingsResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::hardware::StreamSettingsError, ::rosa::TransportError>>&
        domain) {
    ::rosa::hardware::grpc::CameraServiceSetStreamSettingsResponse wire;
    if (domain.has_value()) {
        // A void success sets no arm.
    } else {
        *wire.mutable_error() = encodeCameraServiceSetStreamSettingsError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::hardware::StreamControlError, ::rosa::TransportError>, TransportFailure>
decodeCameraServiceStartStreamsError(const ::rosa::hardware::grpc::CameraServiceStartStreamsError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::hardware::grpc::CameraServiceStartStreamsError::kStreamControlError: {
        auto reason = decodeStreamControlError(
            static_cast<::rosa::hardware::grpc::StreamControlError>(wire.stream_control_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::hardware::StreamControlError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    case ::rosa::hardware::grpc::CameraServiceStartStreamsError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::hardware::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::hardware::StreamControlError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::hardware::grpc::CameraServiceStartStreamsError encodeCameraServiceStartStreamsError(
    const ::rosa::Failure<::rosa::hardware::StreamControlError, ::rosa::TransportError>& domain) {
    ::rosa::hardware::grpc::CameraServiceStartStreamsError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::hardware::StreamControlError>()) {
        wire.set_stream_control_error(encodeStreamControlError(*domain.getIf<::rosa::hardware::StreamControlError>()));
    }
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<CameraServiceStartStreamsRequestArguments, TransportFailure> decodeCameraServiceStartStreamsRequest(
    const ::rosa::hardware::grpc::CameraServiceStartStreamsRequest& wire) {
    CameraServiceStartStreamsRequestArguments decoded;
    decoded.cameraId = wire.camera_id();
    {
        ::std::vector<::std::string> collected;
        for (const auto& element : wire.stream_ids()) {
            collected.push_back(element);
        }
        decoded.streamIds = ::std::move(collected);
    }
    return decoded;
}

::rosa::hardware::grpc::CameraServiceStartStreamsRequest encodeCameraServiceStartStreamsRequest(
    const CameraServiceStartStreamsRequestArguments& domain) {
    ::rosa::hardware::grpc::CameraServiceStartStreamsRequest wire;
    wire.set_camera_id(domain.cameraId);
    for (const auto& item : domain.streamIds) {
        wire.add_stream_ids(item);
    }
    return wire;
}

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::hardware::StreamControlError, ::rosa::TransportError>>,
               TransportFailure>
decodeCameraServiceStartStreamsResponse(const ::rosa::hardware::grpc::CameraServiceStartStreamsResponse& wire) {
    if (wire.result_case() == ::rosa::hardware::grpc::CameraServiceStartStreamsResponse::kError) {
        auto decoded = decodeCameraServiceStartStreamsError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<void, ::rosa::Failure<::rosa::hardware::StreamControlError, ::rosa::TransportError>>(
            ::tl::unexpected(::std::move(*decoded)));
    }
    return ::tl::expected<void, ::rosa::Failure<::rosa::hardware::StreamControlError, ::rosa::TransportError>>();
}

::rosa::hardware::grpc::CameraServiceStartStreamsResponse encodeCameraServiceStartStreamsResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::hardware::StreamControlError, ::rosa::TransportError>>& domain) {
    ::rosa::hardware::grpc::CameraServiceStartStreamsResponse wire;
    if (domain.has_value()) {
        // A void success sets no arm.
    } else {
        *wire.mutable_error() = encodeCameraServiceStartStreamsError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::TransportError>, TransportFailure> decodeCameraServiceStopAllStreamsError(
    const ::rosa::hardware::grpc::CameraServiceStopAllStreamsError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::hardware::grpc::CameraServiceStopAllStreamsError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::hardware::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::TransportError>(::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::hardware::grpc::CameraServiceStopAllStreamsError encodeCameraServiceStopAllStreamsError(
    const ::rosa::Failure<::rosa::TransportError>& domain) {
    ::rosa::hardware::grpc::CameraServiceStopAllStreamsError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<CameraServiceStopAllStreamsRequestArguments, TransportFailure> decodeCameraServiceStopAllStreamsRequest(
    const ::rosa::hardware::grpc::CameraServiceStopAllStreamsRequest& wire) {
    CameraServiceStopAllStreamsRequestArguments decoded;
    decoded.cameraId = wire.camera_id();
    return decoded;
}

::rosa::hardware::grpc::CameraServiceStopAllStreamsRequest encodeCameraServiceStopAllStreamsRequest(
    const CameraServiceStopAllStreamsRequestArguments& domain) {
    ::rosa::hardware::grpc::CameraServiceStopAllStreamsRequest wire;
    wire.set_camera_id(domain.cameraId);
    return wire;
}

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>, TransportFailure>
decodeCameraServiceStopAllStreamsResponse(const ::rosa::hardware::grpc::CameraServiceStopAllStreamsResponse& wire) {
    if (wire.result_case() == ::rosa::hardware::grpc::CameraServiceStopAllStreamsResponse::kError) {
        auto decoded = decodeCameraServiceStopAllStreamsError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>(::tl::unexpected(::std::move(*decoded)));
    }
    return ::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>();
}

::rosa::hardware::grpc::CameraServiceStopAllStreamsResponse encodeCameraServiceStopAllStreamsResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>& domain) {
    ::rosa::hardware::grpc::CameraServiceStopAllStreamsResponse wire;
    if (domain.has_value()) {
        // A void success sets no arm.
    } else {
        *wire.mutable_error() = encodeCameraServiceStopAllStreamsError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::TransportError>, TransportFailure> decodeCameraServiceStopStreamsError(
    const ::rosa::hardware::grpc::CameraServiceStopStreamsError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::hardware::grpc::CameraServiceStopStreamsError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::hardware::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::TransportError>(::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::hardware::grpc::CameraServiceStopStreamsError encodeCameraServiceStopStreamsError(
    const ::rosa::Failure<::rosa::TransportError>& domain) {
    ::rosa::hardware::grpc::CameraServiceStopStreamsError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<CameraServiceStopStreamsRequestArguments, TransportFailure> decodeCameraServiceStopStreamsRequest(
    const ::rosa::hardware::grpc::CameraServiceStopStreamsRequest& wire) {
    CameraServiceStopStreamsRequestArguments decoded;
    decoded.cameraId = wire.camera_id();
    {
        ::std::vector<::std::string> collected;
        for (const auto& element : wire.stream_ids()) {
            collected.push_back(element);
        }
        decoded.streamIds = ::std::move(collected);
    }
    return decoded;
}

::rosa::hardware::grpc::CameraServiceStopStreamsRequest encodeCameraServiceStopStreamsRequest(
    const CameraServiceStopStreamsRequestArguments& domain) {
    ::rosa::hardware::grpc::CameraServiceStopStreamsRequest wire;
    wire.set_camera_id(domain.cameraId);
    for (const auto& item : domain.streamIds) {
        wire.add_stream_ids(item);
    }
    return wire;
}

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>, TransportFailure>
decodeCameraServiceStopStreamsResponse(const ::rosa::hardware::grpc::CameraServiceStopStreamsResponse& wire) {
    if (wire.result_case() == ::rosa::hardware::grpc::CameraServiceStopStreamsResponse::kError) {
        auto decoded = decodeCameraServiceStopStreamsError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>(::tl::unexpected(::std::move(*decoded)));
    }
    return ::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>();
}

::rosa::hardware::grpc::CameraServiceStopStreamsResponse encodeCameraServiceStopStreamsResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>& domain) {
    ::rosa::hardware::grpc::CameraServiceStopStreamsResponse wire;
    if (domain.has_value()) {
        // A void success sets no arm.
    } else {
        *wire.mutable_error() = encodeCameraServiceStopStreamsError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::Issue<::rosa::TransportError>, TransportFailure> decodeCameraServiceStreamFramesIssue(
    const ::rosa::hardware::grpc::CameraServiceStreamFramesIssue& wire) {
    switch (wire.reason_case()) {
    case ::rosa::hardware::grpc::CameraServiceStreamFramesIssue::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::hardware::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Issue<::rosa::TransportError>(::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::hardware::grpc::CameraServiceStreamFramesIssue encodeCameraServiceStreamFramesIssue(
    const ::rosa::Issue<::rosa::TransportError>& domain) {
    ::rosa::hardware::grpc::CameraServiceStreamFramesIssue wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

bool is_CameraServiceStreamFramesNotification_gap(
    const ::rosa::hardware::grpc::CameraServiceStreamFramesNotification& wire) {
    return wire.notification_case() == ::rosa::hardware::grpc::CameraServiceStreamFramesNotification::kDiscontinuity;
}

::tl::expected<::tl::expected<::rosa::hardware::CameraFrame, ::rosa::Issue<::rosa::TransportError>>, TransportFailure>
decodeCameraServiceStreamFramesNotification(const ::rosa::hardware::grpc::CameraServiceStreamFramesNotification& wire) {
    if (wire.notification_case() == ::rosa::hardware::grpc::CameraServiceStreamFramesNotification::kEvent) {
        ::rosa::hardware::CameraFrame decoded;
        if (!wire.has_event()) {
            return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field event"));
        }
        auto event_value = decodeCameraFrame(wire.event());
        if (!event_value) {
            return ::tl::unexpected(decodeAt(event_value.error(), "event"));
        }
        decoded = ::std::move(*event_value);
        return ::tl::expected<::rosa::hardware::CameraFrame, ::rosa::Issue<::rosa::TransportError>>(
            ::std::move(decoded));
    }
    if (wire.notification_case() == ::rosa::hardware::grpc::CameraServiceStreamFramesNotification::kIssue) {
        auto decoded = decodeCameraServiceStreamFramesIssue(wire.issue());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<::rosa::hardware::CameraFrame, ::rosa::Issue<::rosa::TransportError>>(
            ::tl::unexpected(::std::move(*decoded)));
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing notification"));
}

::rosa::hardware::grpc::CameraServiceStreamFramesNotification encodeCameraServiceStreamFramesNotificationEvent(
    const ::rosa::hardware::CameraFrame& domain) {
    ::rosa::hardware::grpc::CameraServiceStreamFramesNotification wire;
    *wire.mutable_event() = encodeCameraFrame(domain);
    return wire;
}

::rosa::hardware::grpc::CameraServiceStreamFramesNotification
encodeCameraServiceStreamFramesNotificationDiscontinuity() {
    ::rosa::hardware::grpc::CameraServiceStreamFramesNotification wire;
    wire.mutable_discontinuity();
    return wire;
}

::rosa::hardware::grpc::CameraServiceStreamFramesNotification encodeCameraServiceStreamFramesNotificationIssue(
    const ::rosa::Issue<::rosa::TransportError>& domain) {
    ::rosa::hardware::grpc::CameraServiceStreamFramesNotification wire;
    *wire.mutable_issue() = encodeCameraServiceStreamFramesIssue(domain);
    return wire;
}

::tl::expected<CameraServiceStreamFramesRequestArguments, TransportFailure> decodeCameraServiceStreamFramesRequest(
    const ::rosa::hardware::grpc::CameraServiceStreamFramesRequest& wire) {
    CameraServiceStreamFramesRequestArguments decoded;
    decoded.cameraId = wire.camera_id();
    decoded.streamId = wire.stream_id();
    return decoded;
}

::rosa::hardware::grpc::CameraServiceStreamFramesRequest encodeCameraServiceStreamFramesRequest(
    const CameraServiceStreamFramesRequestArguments& domain) {
    ::rosa::hardware::grpc::CameraServiceStreamFramesRequest wire;
    wire.set_camera_id(domain.cameraId);
    wire.set_stream_id(domain.streamId);
    return wire;
}

::tl::expected<::rosa::hardware::CameraStatus, TransportFailure> decodeCameraStatus(
    const ::rosa::hardware::grpc::CameraStatus& wire) {
    ::rosa::hardware::CameraStatus decoded;
    {
        ::std::vector<::std::string> collected;
        for (const auto& element : wire.active_streams()) {
            collected.push_back(element);
        }
        decoded.activeStreams = ::std::move(collected);
    }
    decoded.cameraId = wire.camera_id();
    auto state_value = decodeCameraState(static_cast<::rosa::hardware::grpc::CameraState>(wire.state()));
    if (!state_value) {
        return ::tl::unexpected(decodeAt(state_value.error(), "state"));
    }
    decoded.state = ::std::move(*state_value);
    decoded.timestamp = ::std::chrono::time_point<::std::chrono::system_clock, ::std::chrono::nanoseconds>(
        ::std::chrono::nanoseconds(wire.timestamp()));
    return decoded;
}

::rosa::hardware::grpc::CameraStatus encodeCameraStatus(const ::rosa::hardware::CameraStatus& domain) {
    ::rosa::hardware::grpc::CameraStatus wire;
    for (const auto& item : domain.activeStreams) {
        wire.add_active_streams(item);
    }
    wire.set_camera_id(domain.cameraId);
    wire.set_state(encodeCameraState(domain.state));
    wire.set_timestamp(
        ::std::chrono::duration_cast<::std::chrono::nanoseconds>((domain.timestamp).time_since_epoch()).count());
    return wire;
}

::tl::expected<::rosa::hardware::ChassisDeviceInfo, TransportFailure> decodeChassisDeviceInfo(
    const ::rosa::hardware::grpc::ChassisDeviceInfo& wire) {
    ::rosa::hardware::ChassisDeviceInfo decoded;
    decoded.chassisId = wire.chassis_id();
    auto kinematic_type_value =
        decodeChassisKinematicType(static_cast<::rosa::hardware::grpc::ChassisKinematicType>(wire.kinematic_type()));
    if (!kinematic_type_value) {
        return ::tl::unexpected(decodeAt(kinematic_type_value.error(), "kinematic_type"));
    }
    decoded.kinematicType = ::std::move(*kinematic_type_value);
    decoded.maxAngularSpeedZ = wire.max_angular_speed_z();
    decoded.maxLinearSpeedX = wire.max_linear_speed_x();
    decoded.maxLinearSpeedY = wire.max_linear_speed_y();
    if (wire.has_track_width()) {
        decoded.trackWidth = wire.track_width();
    }
    if (wire.has_wheel_base()) {
        decoded.wheelBase = wire.wheel_base();
    }
    return decoded;
}

::rosa::hardware::grpc::ChassisDeviceInfo encodeChassisDeviceInfo(const ::rosa::hardware::ChassisDeviceInfo& domain) {
    ::rosa::hardware::grpc::ChassisDeviceInfo wire;
    wire.set_chassis_id(domain.chassisId);
    wire.set_kinematic_type(encodeChassisKinematicType(domain.kinematicType));
    wire.set_max_angular_speed_z(domain.maxAngularSpeedZ);
    wire.set_max_linear_speed_x(domain.maxLinearSpeedX);
    wire.set_max_linear_speed_y(domain.maxLinearSpeedY);
    if (domain.trackWidth) {
        wire.set_track_width(*domain.trackWidth);
    }
    if (domain.wheelBase) {
        wire.set_wheel_base(*domain.wheelBase);
    }
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::hardware::DriveError, ::rosa::TransportError>, TransportFailure>
decodeChassisDriveError(const ::rosa::hardware::grpc::ChassisDriveError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::hardware::grpc::ChassisDriveError::kDriveError: {
        auto reason = decodeDriveError(static_cast<::rosa::hardware::grpc::DriveError>(wire.drive_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::hardware::DriveError, ::rosa::TransportError>(::std::move(*reason), wire.code(),
                                                                                     wire.message());
    }
    case ::rosa::hardware::grpc::ChassisDriveError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::hardware::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::hardware::DriveError, ::rosa::TransportError>(::std::move(*reason), wire.code(),
                                                                                     wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::hardware::grpc::ChassisDriveError encodeChassisDriveError(
    const ::rosa::Failure<::rosa::hardware::DriveError, ::rosa::TransportError>& domain) {
    ::rosa::hardware::grpc::ChassisDriveError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::hardware::DriveError>()) {
        wire.set_drive_error(encodeDriveError(*domain.getIf<::rosa::hardware::DriveError>()));
    }
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<ChassisDriveRequestArguments, TransportFailure> decodeChassisDriveRequest(
    const ::rosa::hardware::grpc::ChassisDriveRequest& wire) {
    ChassisDriveRequestArguments decoded;
    if (!wire.has_velocity()) {
        return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field velocity"));
    }
    auto velocity_value = decodeChassisVelocity(wire.velocity());
    if (!velocity_value) {
        return ::tl::unexpected(decodeAt(velocity_value.error(), "velocity"));
    }
    decoded.velocity = ::std::move(*velocity_value);
    if (wire.has_watchdog_timeout()) {
        decoded.watchdogTimeout = ::std::chrono::duration<int64_t, ::std::nano>(wire.watchdog_timeout());
    }
    return decoded;
}

::rosa::hardware::grpc::ChassisDriveRequest encodeChassisDriveRequest(const ChassisDriveRequestArguments& domain) {
    ::rosa::hardware::grpc::ChassisDriveRequest wire;
    *wire.mutable_velocity() = encodeChassisVelocity(domain.velocity);
    if (domain.watchdogTimeout) {
        wire.set_watchdog_timeout(
            ::std::chrono::duration_cast<::std::chrono::nanoseconds>((*domain.watchdogTimeout)).count());
    }
    return wire;
}

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::hardware::DriveError, ::rosa::TransportError>>,
               TransportFailure>
decodeChassisDriveResponse(const ::rosa::hardware::grpc::ChassisDriveResponse& wire) {
    if (wire.result_case() == ::rosa::hardware::grpc::ChassisDriveResponse::kError) {
        auto decoded = decodeChassisDriveError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<void, ::rosa::Failure<::rosa::hardware::DriveError, ::rosa::TransportError>>(
            ::tl::unexpected(::std::move(*decoded)));
    }
    return ::tl::expected<void, ::rosa::Failure<::rosa::hardware::DriveError, ::rosa::TransportError>>();
}

::rosa::hardware::grpc::ChassisDriveResponse encodeChassisDriveResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::hardware::DriveError, ::rosa::TransportError>>& domain) {
    ::rosa::hardware::grpc::ChassisDriveResponse wire;
    if (domain.has_value()) {
        // A void success sets no arm.
    } else {
        *wire.mutable_error() = encodeChassisDriveError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::hardware::FreeDriveError, ::rosa::TransportError>, TransportFailure>
decodeChassisEnterFreeDriveError(const ::rosa::hardware::grpc::ChassisEnterFreeDriveError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::hardware::grpc::ChassisEnterFreeDriveError::kFreeDriveError: {
        auto reason =
            decodeFreeDriveError(static_cast<::rosa::hardware::grpc::FreeDriveError>(wire.free_drive_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::hardware::FreeDriveError, ::rosa::TransportError>(::std::move(*reason),
                                                                                         wire.code(), wire.message());
    }
    case ::rosa::hardware::grpc::ChassisEnterFreeDriveError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::hardware::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::hardware::FreeDriveError, ::rosa::TransportError>(::std::move(*reason),
                                                                                         wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::hardware::grpc::ChassisEnterFreeDriveError encodeChassisEnterFreeDriveError(
    const ::rosa::Failure<::rosa::hardware::FreeDriveError, ::rosa::TransportError>& domain) {
    ::rosa::hardware::grpc::ChassisEnterFreeDriveError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::hardware::FreeDriveError>()) {
        wire.set_free_drive_error(encodeFreeDriveError(*domain.getIf<::rosa::hardware::FreeDriveError>()));
    }
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<ChassisEnterFreeDriveRequestArguments, TransportFailure> decodeChassisEnterFreeDriveRequest(
    const ::rosa::hardware::grpc::ChassisEnterFreeDriveRequest&) {
    ChassisEnterFreeDriveRequestArguments decoded;
    return decoded;
}

::rosa::hardware::grpc::ChassisEnterFreeDriveRequest encodeChassisEnterFreeDriveRequest(
    const ChassisEnterFreeDriveRequestArguments&) {
    ::rosa::hardware::grpc::ChassisEnterFreeDriveRequest wire;
    return wire;
}

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::hardware::FreeDriveError, ::rosa::TransportError>>,
               TransportFailure>
decodeChassisEnterFreeDriveResponse(const ::rosa::hardware::grpc::ChassisEnterFreeDriveResponse& wire) {
    if (wire.result_case() == ::rosa::hardware::grpc::ChassisEnterFreeDriveResponse::kError) {
        auto decoded = decodeChassisEnterFreeDriveError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<void, ::rosa::Failure<::rosa::hardware::FreeDriveError, ::rosa::TransportError>>(
            ::tl::unexpected(::std::move(*decoded)));
    }
    return ::tl::expected<void, ::rosa::Failure<::rosa::hardware::FreeDriveError, ::rosa::TransportError>>();
}

::rosa::hardware::grpc::ChassisEnterFreeDriveResponse encodeChassisEnterFreeDriveResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::hardware::FreeDriveError, ::rosa::TransportError>>& domain) {
    ::rosa::hardware::grpc::ChassisEnterFreeDriveResponse wire;
    if (domain.has_value()) {
        // A void success sets no arm.
    } else {
        *wire.mutable_error() = encodeChassisEnterFreeDriveError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::TransportError>, TransportFailure> decodeChassisEstopError(
    const ::rosa::hardware::grpc::ChassisEstopError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::hardware::grpc::ChassisEstopError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::hardware::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::TransportError>(::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::hardware::grpc::ChassisEstopError encodeChassisEstopError(
    const ::rosa::Failure<::rosa::TransportError>& domain) {
    ::rosa::hardware::grpc::ChassisEstopError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<ChassisEstopRequestArguments, TransportFailure> decodeChassisEstopRequest(
    const ::rosa::hardware::grpc::ChassisEstopRequest&) {
    ChassisEstopRequestArguments decoded;
    return decoded;
}

::rosa::hardware::grpc::ChassisEstopRequest encodeChassisEstopRequest(const ChassisEstopRequestArguments&) {
    ::rosa::hardware::grpc::ChassisEstopRequest wire;
    return wire;
}

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>, TransportFailure>
decodeChassisEstopResponse(const ::rosa::hardware::grpc::ChassisEstopResponse& wire) {
    if (wire.result_case() == ::rosa::hardware::grpc::ChassisEstopResponse::kError) {
        auto decoded = decodeChassisEstopError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>(::tl::unexpected(::std::move(*decoded)));
    }
    return ::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>();
}

::rosa::hardware::grpc::ChassisEstopResponse encodeChassisEstopResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>& domain) {
    ::rosa::hardware::grpc::ChassisEstopResponse wire;
    if (domain.has_value()) {
        // A void success sets no arm.
    } else {
        *wire.mutable_error() = encodeChassisEstopError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::TransportError>, TransportFailure> decodeChassisGetDeviceInfoError(
    const ::rosa::hardware::grpc::ChassisGetDeviceInfoError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::hardware::grpc::ChassisGetDeviceInfoError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::hardware::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::TransportError>(::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::hardware::grpc::ChassisGetDeviceInfoError encodeChassisGetDeviceInfoError(
    const ::rosa::Failure<::rosa::TransportError>& domain) {
    ::rosa::hardware::grpc::ChassisGetDeviceInfoError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<ChassisGetDeviceInfoRequestArguments, TransportFailure> decodeChassisGetDeviceInfoRequest(
    const ::rosa::hardware::grpc::ChassisGetDeviceInfoRequest&) {
    ChassisGetDeviceInfoRequestArguments decoded;
    return decoded;
}

::rosa::hardware::grpc::ChassisGetDeviceInfoRequest encodeChassisGetDeviceInfoRequest(
    const ChassisGetDeviceInfoRequestArguments&) {
    ::rosa::hardware::grpc::ChassisGetDeviceInfoRequest wire;
    return wire;
}

::tl::expected<::tl::expected<::rosa::hardware::ChassisDeviceInfo, ::rosa::Failure<::rosa::TransportError>>,
               TransportFailure>
decodeChassisGetDeviceInfoResponse(const ::rosa::hardware::grpc::ChassisGetDeviceInfoResponse& wire) {
    if (wire.result_case() == ::rosa::hardware::grpc::ChassisGetDeviceInfoResponse::kError) {
        auto decoded = decodeChassisGetDeviceInfoError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<::rosa::hardware::ChassisDeviceInfo, ::rosa::Failure<::rosa::TransportError>>(
            ::tl::unexpected(::std::move(*decoded)));
    }
    ::rosa::hardware::ChassisDeviceInfo decoded;
    if (!wire.has_ok()) {
        return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field ok"));
    }
    auto ok_value = decodeChassisDeviceInfo(wire.ok());
    if (!ok_value) {
        return ::tl::unexpected(decodeAt(ok_value.error(), "ok"));
    }
    decoded = ::std::move(*ok_value);
    return ::tl::expected<::rosa::hardware::ChassisDeviceInfo, ::rosa::Failure<::rosa::TransportError>>(
        ::std::move(decoded));
}

::rosa::hardware::grpc::ChassisGetDeviceInfoResponse encodeChassisGetDeviceInfoResponse(
    const ::tl::expected<::rosa::hardware::ChassisDeviceInfo, ::rosa::Failure<::rosa::TransportError>>& domain) {
    ::rosa::hardware::grpc::ChassisGetDeviceInfoResponse wire;
    if (domain.has_value()) {
        *wire.mutable_ok() = encodeChassisDeviceInfo(domain.value());
    } else {
        *wire.mutable_error() = encodeChassisGetDeviceInfoError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::Issue<::rosa::TransportError>, TransportFailure> decodeChassisObserveOdometryIssue(
    const ::rosa::hardware::grpc::ChassisObserveOdometryIssue& wire) {
    switch (wire.reason_case()) {
    case ::rosa::hardware::grpc::ChassisObserveOdometryIssue::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::hardware::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Issue<::rosa::TransportError>(::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::hardware::grpc::ChassisObserveOdometryIssue encodeChassisObserveOdometryIssue(
    const ::rosa::Issue<::rosa::TransportError>& domain) {
    ::rosa::hardware::grpc::ChassisObserveOdometryIssue wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<::rosa::StateSnapshot<::rosa::hardware::Odometry, ::rosa::Issue<::rosa::TransportError>>,
               TransportFailure>
decodeChassisObserveOdometryNotification(const ::rosa::hardware::grpc::ChassisObserveOdometryNotification& wire) {
    if (wire.snapshot_case() == ::rosa::hardware::grpc::ChassisObserveOdometryNotification::kCurrent) {
        ::rosa::hardware::Odometry decoded;
        if (!wire.has_current()) {
            return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field current"));
        }
        auto current_value = decodeOdometry(wire.current());
        if (!current_value) {
            return ::tl::unexpected(decodeAt(current_value.error(), "current"));
        }
        decoded = ::std::move(*current_value);
        return ::rosa::StateSnapshot<::rosa::hardware::Odometry, ::rosa::Issue<::rosa::TransportError>>::current(
            ::std::move(decoded));
    }
    if (wire.snapshot_case() == ::rosa::hardware::grpc::ChassisObserveOdometryNotification::kStale) {
        const ::rosa::hardware::grpc::ChassisObserveOdometryNotificationStale& snapshot = wire.stale();
        auto stale_issue = decodeChassisObserveOdometryIssue(snapshot.issue());
        if (!stale_issue) {
            return ::tl::unexpected(stale_issue.error());
        }
        if (snapshot.has_last()) {
            ::rosa::hardware::Odometry stale_last;
            if (!snapshot.has_last()) {
                return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field last"));
            }
            auto last_value = decodeOdometry(snapshot.last());
            if (!last_value) {
                return ::tl::unexpected(decodeAt(last_value.error(), "last"));
            }
            stale_last = ::std::move(*last_value);
            return ::rosa::StateSnapshot<::rosa::hardware::Odometry, ::rosa::Issue<::rosa::TransportError>>::stale(
                ::std::move(stale_last), ::std::move(*stale_issue));
        }
        return ::rosa::StateSnapshot<::rosa::hardware::Odometry, ::rosa::Issue<::rosa::TransportError>>::unavailable(
            ::std::move(*stale_issue));
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing snapshot"));
}

::rosa::hardware::grpc::ChassisObserveOdometryNotification encodeChassisObserveOdometryNotificationCurrent(
    const ::rosa::hardware::Odometry& domain) {
    ::rosa::hardware::grpc::ChassisObserveOdometryNotification wire;
    *wire.mutable_current() = encodeOdometry(domain);
    return wire;
}

::rosa::hardware::grpc::ChassisObserveOdometryNotification encodeChassisObserveOdometryNotificationStale(
    const ::rosa::hardware::Odometry& last, const ::rosa::Issue<::rosa::TransportError>& issue) {
    ::rosa::hardware::grpc::ChassisObserveOdometryNotification wire;
    auto& snapshot = *wire.mutable_stale();
    *snapshot.mutable_last() = encodeOdometry(last);
    *snapshot.mutable_issue() = encodeChassisObserveOdometryIssue(issue);
    return wire;
}

::rosa::hardware::grpc::ChassisObserveOdometryNotification encodeChassisObserveOdometryNotificationUnavailable(
    const ::rosa::Issue<::rosa::TransportError>& issue) {
    ::rosa::hardware::grpc::ChassisObserveOdometryNotification wire;
    auto& snapshot = *wire.mutable_stale();
    *snapshot.mutable_issue() = encodeChassisObserveOdometryIssue(issue);
    return wire;
}

::tl::expected<ChassisObserveOdometryRequestArguments, TransportFailure> decodeChassisObserveOdometryRequest(
    const ::rosa::hardware::grpc::ChassisObserveOdometryRequest&) {
    ChassisObserveOdometryRequestArguments decoded;
    return decoded;
}

::rosa::hardware::grpc::ChassisObserveOdometryRequest encodeChassisObserveOdometryRequest(
    const ChassisObserveOdometryRequestArguments&) {
    ::rosa::hardware::grpc::ChassisObserveOdometryRequest wire;
    return wire;
}

::tl::expected<::rosa::Issue<::rosa::TransportError>, TransportFailure> decodeChassisObserveStatusIssue(
    const ::rosa::hardware::grpc::ChassisObserveStatusIssue& wire) {
    switch (wire.reason_case()) {
    case ::rosa::hardware::grpc::ChassisObserveStatusIssue::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::hardware::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Issue<::rosa::TransportError>(::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::hardware::grpc::ChassisObserveStatusIssue encodeChassisObserveStatusIssue(
    const ::rosa::Issue<::rosa::TransportError>& domain) {
    ::rosa::hardware::grpc::ChassisObserveStatusIssue wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<::rosa::StateSnapshot<::rosa::hardware::ChassisStatus, ::rosa::Issue<::rosa::TransportError>>,
               TransportFailure>
decodeChassisObserveStatusNotification(const ::rosa::hardware::grpc::ChassisObserveStatusNotification& wire) {
    if (wire.snapshot_case() == ::rosa::hardware::grpc::ChassisObserveStatusNotification::kCurrent) {
        ::rosa::hardware::ChassisStatus decoded;
        if (!wire.has_current()) {
            return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field current"));
        }
        auto current_value = decodeChassisStatus(wire.current());
        if (!current_value) {
            return ::tl::unexpected(decodeAt(current_value.error(), "current"));
        }
        decoded = ::std::move(*current_value);
        return ::rosa::StateSnapshot<::rosa::hardware::ChassisStatus, ::rosa::Issue<::rosa::TransportError>>::current(
            ::std::move(decoded));
    }
    if (wire.snapshot_case() == ::rosa::hardware::grpc::ChassisObserveStatusNotification::kStale) {
        const ::rosa::hardware::grpc::ChassisObserveStatusNotificationStale& snapshot = wire.stale();
        auto stale_issue = decodeChassisObserveStatusIssue(snapshot.issue());
        if (!stale_issue) {
            return ::tl::unexpected(stale_issue.error());
        }
        if (snapshot.has_last()) {
            ::rosa::hardware::ChassisStatus stale_last;
            if (!snapshot.has_last()) {
                return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field last"));
            }
            auto last_value = decodeChassisStatus(snapshot.last());
            if (!last_value) {
                return ::tl::unexpected(decodeAt(last_value.error(), "last"));
            }
            stale_last = ::std::move(*last_value);
            return ::rosa::StateSnapshot<::rosa::hardware::ChassisStatus, ::rosa::Issue<::rosa::TransportError>>::stale(
                ::std::move(stale_last), ::std::move(*stale_issue));
        }
        return ::rosa::StateSnapshot<::rosa::hardware::ChassisStatus,
                                     ::rosa::Issue<::rosa::TransportError>>::unavailable(::std::move(*stale_issue));
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing snapshot"));
}

::rosa::hardware::grpc::ChassisObserveStatusNotification encodeChassisObserveStatusNotificationCurrent(
    const ::rosa::hardware::ChassisStatus& domain) {
    ::rosa::hardware::grpc::ChassisObserveStatusNotification wire;
    *wire.mutable_current() = encodeChassisStatus(domain);
    return wire;
}

::rosa::hardware::grpc::ChassisObserveStatusNotification encodeChassisObserveStatusNotificationStale(
    const ::rosa::hardware::ChassisStatus& last, const ::rosa::Issue<::rosa::TransportError>& issue) {
    ::rosa::hardware::grpc::ChassisObserveStatusNotification wire;
    auto& snapshot = *wire.mutable_stale();
    *snapshot.mutable_last() = encodeChassisStatus(last);
    *snapshot.mutable_issue() = encodeChassisObserveStatusIssue(issue);
    return wire;
}

::rosa::hardware::grpc::ChassisObserveStatusNotification encodeChassisObserveStatusNotificationUnavailable(
    const ::rosa::Issue<::rosa::TransportError>& issue) {
    ::rosa::hardware::grpc::ChassisObserveStatusNotification wire;
    auto& snapshot = *wire.mutable_stale();
    *snapshot.mutable_issue() = encodeChassisObserveStatusIssue(issue);
    return wire;
}

::tl::expected<ChassisObserveStatusRequestArguments, TransportFailure> decodeChassisObserveStatusRequest(
    const ::rosa::hardware::grpc::ChassisObserveStatusRequest&) {
    ChassisObserveStatusRequestArguments decoded;
    return decoded;
}

::rosa::hardware::grpc::ChassisObserveStatusRequest encodeChassisObserveStatusRequest(
    const ChassisObserveStatusRequestArguments&) {
    ::rosa::hardware::grpc::ChassisObserveStatusRequest wire;
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::hardware::ParkError, ::rosa::TransportError>, TransportFailure>
decodeChassisParkError(const ::rosa::hardware::grpc::ChassisParkError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::hardware::grpc::ChassisParkError::kParkError: {
        auto reason = decodeParkError(static_cast<::rosa::hardware::grpc::ParkError>(wire.park_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::hardware::ParkError, ::rosa::TransportError>(::std::move(*reason), wire.code(),
                                                                                    wire.message());
    }
    case ::rosa::hardware::grpc::ChassisParkError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::hardware::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::hardware::ParkError, ::rosa::TransportError>(::std::move(*reason), wire.code(),
                                                                                    wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::hardware::grpc::ChassisParkError encodeChassisParkError(
    const ::rosa::Failure<::rosa::hardware::ParkError, ::rosa::TransportError>& domain) {
    ::rosa::hardware::grpc::ChassisParkError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::hardware::ParkError>()) {
        wire.set_park_error(encodeParkError(*domain.getIf<::rosa::hardware::ParkError>()));
    }
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<ChassisParkRequestArguments, TransportFailure> decodeChassisParkRequest(
    const ::rosa::hardware::grpc::ChassisParkRequest&) {
    ChassisParkRequestArguments decoded;
    return decoded;
}

::rosa::hardware::grpc::ChassisParkRequest encodeChassisParkRequest(const ChassisParkRequestArguments&) {
    ::rosa::hardware::grpc::ChassisParkRequest wire;
    return wire;
}

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::hardware::ParkError, ::rosa::TransportError>>,
               TransportFailure>
decodeChassisParkResponse(const ::rosa::hardware::grpc::ChassisParkResponse& wire) {
    if (wire.result_case() == ::rosa::hardware::grpc::ChassisParkResponse::kError) {
        auto decoded = decodeChassisParkError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<void, ::rosa::Failure<::rosa::hardware::ParkError, ::rosa::TransportError>>(
            ::tl::unexpected(::std::move(*decoded)));
    }
    return ::tl::expected<void, ::rosa::Failure<::rosa::hardware::ParkError, ::rosa::TransportError>>();
}

::rosa::hardware::grpc::ChassisParkResponse encodeChassisParkResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::hardware::ParkError, ::rosa::TransportError>>& domain) {
    ::rosa::hardware::grpc::ChassisParkResponse wire;
    if (domain.has_value()) {
        // A void success sets no arm.
    } else {
        *wire.mutable_error() = encodeChassisParkError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::hardware::ResetEstopError, ::rosa::TransportError>, TransportFailure>
decodeChassisResetEstopError(const ::rosa::hardware::grpc::ChassisResetEstopError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::hardware::grpc::ChassisResetEstopError::kResetEstopError: {
        auto reason =
            decodeResetEstopError(static_cast<::rosa::hardware::grpc::ResetEstopError>(wire.reset_estop_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::hardware::ResetEstopError, ::rosa::TransportError>(::std::move(*reason),
                                                                                          wire.code(), wire.message());
    }
    case ::rosa::hardware::grpc::ChassisResetEstopError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::hardware::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::hardware::ResetEstopError, ::rosa::TransportError>(::std::move(*reason),
                                                                                          wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::hardware::grpc::ChassisResetEstopError encodeChassisResetEstopError(
    const ::rosa::Failure<::rosa::hardware::ResetEstopError, ::rosa::TransportError>& domain) {
    ::rosa::hardware::grpc::ChassisResetEstopError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::hardware::ResetEstopError>()) {
        wire.set_reset_estop_error(encodeResetEstopError(*domain.getIf<::rosa::hardware::ResetEstopError>()));
    }
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<ChassisResetEstopRequestArguments, TransportFailure> decodeChassisResetEstopRequest(
    const ::rosa::hardware::grpc::ChassisResetEstopRequest&) {
    ChassisResetEstopRequestArguments decoded;
    return decoded;
}

::rosa::hardware::grpc::ChassisResetEstopRequest encodeChassisResetEstopRequest(
    const ChassisResetEstopRequestArguments&) {
    ::rosa::hardware::grpc::ChassisResetEstopRequest wire;
    return wire;
}

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::hardware::ResetEstopError, ::rosa::TransportError>>,
               TransportFailure>
decodeChassisResetEstopResponse(const ::rosa::hardware::grpc::ChassisResetEstopResponse& wire) {
    if (wire.result_case() == ::rosa::hardware::grpc::ChassisResetEstopResponse::kError) {
        auto decoded = decodeChassisResetEstopError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<void, ::rosa::Failure<::rosa::hardware::ResetEstopError, ::rosa::TransportError>>(
            ::tl::unexpected(::std::move(*decoded)));
    }
    return ::tl::expected<void, ::rosa::Failure<::rosa::hardware::ResetEstopError, ::rosa::TransportError>>();
}

::rosa::hardware::grpc::ChassisResetEstopResponse encodeChassisResetEstopResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::hardware::ResetEstopError, ::rosa::TransportError>>& domain) {
    ::rosa::hardware::grpc::ChassisResetEstopResponse wire;
    if (domain.has_value()) {
        // A void success sets no arm.
    } else {
        *wire.mutable_error() = encodeChassisResetEstopError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::hardware::ResetOdometryError, ::rosa::TransportError>, TransportFailure>
decodeChassisResetOdometryError(const ::rosa::hardware::grpc::ChassisResetOdometryError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::hardware::grpc::ChassisResetOdometryError::kResetOdometryError: {
        auto reason = decodeResetOdometryError(
            static_cast<::rosa::hardware::grpc::ResetOdometryError>(wire.reset_odometry_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::hardware::ResetOdometryError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    case ::rosa::hardware::grpc::ChassisResetOdometryError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::hardware::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::hardware::ResetOdometryError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::hardware::grpc::ChassisResetOdometryError encodeChassisResetOdometryError(
    const ::rosa::Failure<::rosa::hardware::ResetOdometryError, ::rosa::TransportError>& domain) {
    ::rosa::hardware::grpc::ChassisResetOdometryError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::hardware::ResetOdometryError>()) {
        wire.set_reset_odometry_error(encodeResetOdometryError(*domain.getIf<::rosa::hardware::ResetOdometryError>()));
    }
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<ChassisResetOdometryRequestArguments, TransportFailure> decodeChassisResetOdometryRequest(
    const ::rosa::hardware::grpc::ChassisResetOdometryRequest& wire) {
    ChassisResetOdometryRequestArguments decoded;
    if (wire.has_new_pose()) {
        auto new_pose_value = ::rosa::geometry::detail::decodePose(wire.new_pose());
        if (!new_pose_value) {
            return ::tl::unexpected(decodeAt(new_pose_value.error(), "new_pose"));
        }
        decoded.newPose = ::std::move(*new_pose_value);
    }
    return decoded;
}

::rosa::hardware::grpc::ChassisResetOdometryRequest encodeChassisResetOdometryRequest(
    const ChassisResetOdometryRequestArguments& domain) {
    ::rosa::hardware::grpc::ChassisResetOdometryRequest wire;
    if (domain.newPose) {
        *wire.mutable_new_pose() = ::rosa::geometry::detail::encodePose(*domain.newPose);
    }
    return wire;
}

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::hardware::ResetOdometryError, ::rosa::TransportError>>,
               TransportFailure>
decodeChassisResetOdometryResponse(const ::rosa::hardware::grpc::ChassisResetOdometryResponse& wire) {
    if (wire.result_case() == ::rosa::hardware::grpc::ChassisResetOdometryResponse::kError) {
        auto decoded = decodeChassisResetOdometryError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<void, ::rosa::Failure<::rosa::hardware::ResetOdometryError, ::rosa::TransportError>>(
            ::tl::unexpected(::std::move(*decoded)));
    }
    return ::tl::expected<void, ::rosa::Failure<::rosa::hardware::ResetOdometryError, ::rosa::TransportError>>();
}

::rosa::hardware::grpc::ChassisResetOdometryResponse encodeChassisResetOdometryResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::hardware::ResetOdometryError, ::rosa::TransportError>>& domain) {
    ::rosa::hardware::grpc::ChassisResetOdometryResponse wire;
    if (domain.has_value()) {
        // A void success sets no arm.
    } else {
        *wire.mutable_error() = encodeChassisResetOdometryError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::hardware::ChassisStatus, TransportFailure> decodeChassisStatus(
    const ::rosa::hardware::grpc::ChassisStatus& wire) {
    ::rosa::hardware::ChassisStatus decoded;
    decoded.estop = wire.estop();
    decoded.fault = wire.fault();
    auto mode_value = decodeChassisMode(static_cast<::rosa::hardware::grpc::ChassisMode>(wire.mode()));
    if (!mode_value) {
        return ::tl::unexpected(decodeAt(mode_value.error(), "mode"));
    }
    decoded.mode = ::std::move(*mode_value);
    decoded.moving = wire.moving();
    decoded.timestamp = ::std::chrono::time_point<::std::chrono::system_clock, ::std::chrono::nanoseconds>(
        ::std::chrono::nanoseconds(wire.timestamp()));
    return decoded;
}

::rosa::hardware::grpc::ChassisStatus encodeChassisStatus(const ::rosa::hardware::ChassisStatus& domain) {
    ::rosa::hardware::grpc::ChassisStatus wire;
    wire.set_estop(domain.estop);
    wire.set_fault(domain.fault);
    wire.set_mode(encodeChassisMode(domain.mode));
    wire.set_moving(domain.moving);
    wire.set_timestamp(
        ::std::chrono::duration_cast<::std::chrono::nanoseconds>((domain.timestamp).time_since_epoch()).count());
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::TransportError>, TransportFailure> decodeChassisStopError(
    const ::rosa::hardware::grpc::ChassisStopError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::hardware::grpc::ChassisStopError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::hardware::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::TransportError>(::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::hardware::grpc::ChassisStopError encodeChassisStopError(const ::rosa::Failure<::rosa::TransportError>& domain) {
    ::rosa::hardware::grpc::ChassisStopError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<ChassisStopRequestArguments, TransportFailure> decodeChassisStopRequest(
    const ::rosa::hardware::grpc::ChassisStopRequest&) {
    ChassisStopRequestArguments decoded;
    return decoded;
}

::rosa::hardware::grpc::ChassisStopRequest encodeChassisStopRequest(const ChassisStopRequestArguments&) {
    ::rosa::hardware::grpc::ChassisStopRequest wire;
    return wire;
}

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>, TransportFailure>
decodeChassisStopResponse(const ::rosa::hardware::grpc::ChassisStopResponse& wire) {
    if (wire.result_case() == ::rosa::hardware::grpc::ChassisStopResponse::kError) {
        auto decoded = decodeChassisStopError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>(::tl::unexpected(::std::move(*decoded)));
    }
    return ::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>();
}

::rosa::hardware::grpc::ChassisStopResponse encodeChassisStopResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>& domain) {
    ::rosa::hardware::grpc::ChassisStopResponse wire;
    if (domain.has_value()) {
        // A void success sets no arm.
    } else {
        *wire.mutable_error() = encodeChassisStopError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::hardware::ChassisVelocity, TransportFailure> decodeChassisVelocity(
    const ::rosa::hardware::grpc::ChassisVelocity& wire) {
    ::rosa::hardware::ChassisVelocity decoded;
    decoded.angularZ = wire.angular_z();
    decoded.linearX = wire.linear_x();
    decoded.linearY = wire.linear_y();
    return decoded;
}

::rosa::hardware::grpc::ChassisVelocity encodeChassisVelocity(const ::rosa::hardware::ChassisVelocity& domain) {
    ::rosa::hardware::grpc::ChassisVelocity wire;
    wire.set_angular_z(domain.angularZ);
    wire.set_linear_x(domain.linearX);
    wire.set_linear_y(domain.linearY);
    return wire;
}

::tl::expected<::rosa::hardware::ImuDeviceInfo, TransportFailure> decodeImuDeviceInfo(
    const ::rosa::hardware::grpc::ImuDeviceInfo& wire) {
    ::rosa::hardware::ImuDeviceInfo decoded;
    if (wire.has_model()) {
        decoded.model = wire.model();
    }
    decoded.nominalRateHz = wire.nominal_rate_hz();
    decoded.sensorId = wire.sensor_id();
    decoded.supportsMagnetometer = wire.supports_magnetometer();
    decoded.supportsOrientation = wire.supports_orientation();
    decoded.supportsTemperature = wire.supports_temperature();
    if (wire.has_vendor()) {
        decoded.vendor = wire.vendor();
    }
    return decoded;
}

::rosa::hardware::grpc::ImuDeviceInfo encodeImuDeviceInfo(const ::rosa::hardware::ImuDeviceInfo& domain) {
    ::rosa::hardware::grpc::ImuDeviceInfo wire;
    if (domain.model) {
        wire.set_model(*domain.model);
    }
    wire.set_nominal_rate_hz(domain.nominalRateHz);
    wire.set_sensor_id(domain.sensorId);
    wire.set_supports_magnetometer(domain.supportsMagnetometer);
    wire.set_supports_orientation(domain.supportsOrientation);
    wire.set_supports_temperature(domain.supportsTemperature);
    if (domain.vendor) {
        wire.set_vendor(*domain.vendor);
    }
    return wire;
}

::tl::expected<::rosa::hardware::ImuMeasurement, TransportFailure> decodeImuMeasurement(
    const ::rosa::hardware::grpc::ImuMeasurement& wire) {
    ::rosa::hardware::ImuMeasurement decoded;
    if (!wire.has_angular_velocity()) {
        return ::tl::unexpected(
            TransportFailure(::rosa::TransportError::kInternal, 0, "missing field angular_velocity"));
    }
    auto angular_velocity_value = ::rosa::geometry::detail::decodeVector3(wire.angular_velocity());
    if (!angular_velocity_value) {
        return ::tl::unexpected(decodeAt(angular_velocity_value.error(), "angular_velocity"));
    }
    decoded.angularVelocity = ::std::move(*angular_velocity_value);
    if (wire.has_angular_velocity_covariance()) {
        {
            ::std::vector<double> collected;
            for (const auto& element : wire.angular_velocity_covariance().value()) {
                collected.push_back(element);
            }
            decoded.angularVelocityCovariance = ::std::move(collected);
        }
    }
    decoded.frameId = wire.frame_id();
    if (!wire.has_linear_acceleration()) {
        return ::tl::unexpected(
            TransportFailure(::rosa::TransportError::kInternal, 0, "missing field linear_acceleration"));
    }
    auto linear_acceleration_value = ::rosa::geometry::detail::decodeVector3(wire.linear_acceleration());
    if (!linear_acceleration_value) {
        return ::tl::unexpected(decodeAt(linear_acceleration_value.error(), "linear_acceleration"));
    }
    decoded.linearAcceleration = ::std::move(*linear_acceleration_value);
    if (wire.has_linear_acceleration_covariance()) {
        {
            ::std::vector<double> collected;
            for (const auto& element : wire.linear_acceleration_covariance().value()) {
                collected.push_back(element);
            }
            decoded.linearAccelerationCovariance = ::std::move(collected);
        }
    }
    if (wire.has_magnetic_field()) {
        auto magnetic_field_value = ::rosa::geometry::detail::decodeVector3(wire.magnetic_field());
        if (!magnetic_field_value) {
            return ::tl::unexpected(decodeAt(magnetic_field_value.error(), "magnetic_field"));
        }
        decoded.magneticField = ::std::move(*magnetic_field_value);
    }
    if (wire.has_magnetic_field_covariance()) {
        {
            ::std::vector<double> collected;
            for (const auto& element : wire.magnetic_field_covariance().value()) {
                collected.push_back(element);
            }
            decoded.magneticFieldCovariance = ::std::move(collected);
        }
    }
    if (wire.has_orientation()) {
        auto orientation_value = ::rosa::geometry::detail::decodeQuaternion(wire.orientation());
        if (!orientation_value) {
            return ::tl::unexpected(decodeAt(orientation_value.error(), "orientation"));
        }
        decoded.orientation = ::std::move(*orientation_value);
    }
    if (wire.has_orientation_covariance()) {
        {
            ::std::vector<double> collected;
            for (const auto& element : wire.orientation_covariance().value()) {
                collected.push_back(element);
            }
            decoded.orientationCovariance = ::std::move(collected);
        }
    }
    decoded.sensorId = wire.sensor_id();
    if (wire.has_temperature()) {
        decoded.temperature = wire.temperature();
    }
    decoded.timestamp = ::std::chrono::time_point<::std::chrono::system_clock, ::std::chrono::nanoseconds>(
        ::std::chrono::nanoseconds(wire.timestamp()));
    return decoded;
}

::rosa::hardware::grpc::ImuMeasurement encodeImuMeasurement(const ::rosa::hardware::ImuMeasurement& domain) {
    ::rosa::hardware::grpc::ImuMeasurement wire;
    *wire.mutable_angular_velocity() = ::rosa::geometry::detail::encodeVector3(domain.angularVelocity);
    if (domain.angularVelocityCovariance) {
        wire.mutable_angular_velocity_covariance();
        for (const auto& item : *domain.angularVelocityCovariance) {
            (*wire.mutable_angular_velocity_covariance()).add_value(item);
        }
    }
    wire.set_frame_id(domain.frameId);
    *wire.mutable_linear_acceleration() = ::rosa::geometry::detail::encodeVector3(domain.linearAcceleration);
    if (domain.linearAccelerationCovariance) {
        wire.mutable_linear_acceleration_covariance();
        for (const auto& item : *domain.linearAccelerationCovariance) {
            (*wire.mutable_linear_acceleration_covariance()).add_value(item);
        }
    }
    if (domain.magneticField) {
        *wire.mutable_magnetic_field() = ::rosa::geometry::detail::encodeVector3(*domain.magneticField);
    }
    if (domain.magneticFieldCovariance) {
        wire.mutable_magnetic_field_covariance();
        for (const auto& item : *domain.magneticFieldCovariance) {
            (*wire.mutable_magnetic_field_covariance()).add_value(item);
        }
    }
    if (domain.orientation) {
        *wire.mutable_orientation() = ::rosa::geometry::detail::encodeQuaternion(*domain.orientation);
    }
    if (domain.orientationCovariance) {
        wire.mutable_orientation_covariance();
        for (const auto& item : *domain.orientationCovariance) {
            (*wire.mutable_orientation_covariance()).add_value(item);
        }
    }
    wire.set_sensor_id(domain.sensorId);
    if (domain.temperature) {
        wire.set_temperature(*domain.temperature);
    }
    wire.set_timestamp(
        ::std::chrono::duration_cast<::std::chrono::nanoseconds>((domain.timestamp).time_since_epoch()).count());
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::hardware::ImuCalibrationError, ::rosa::TransportError>, TransportFailure>
decodeImuSensorServiceCalibrateZeroBiasError(
    const ::rosa::hardware::grpc::ImuSensorServiceCalibrateZeroBiasError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::hardware::grpc::ImuSensorServiceCalibrateZeroBiasError::kImuCalibrationError: {
        auto reason = decodeImuCalibrationError(
            static_cast<::rosa::hardware::grpc::ImuCalibrationError>(wire.imu_calibration_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::hardware::ImuCalibrationError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    case ::rosa::hardware::grpc::ImuSensorServiceCalibrateZeroBiasError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::hardware::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::hardware::ImuCalibrationError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::hardware::grpc::ImuSensorServiceCalibrateZeroBiasError encodeImuSensorServiceCalibrateZeroBiasError(
    const ::rosa::Failure<::rosa::hardware::ImuCalibrationError, ::rosa::TransportError>& domain) {
    ::rosa::hardware::grpc::ImuSensorServiceCalibrateZeroBiasError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::hardware::ImuCalibrationError>()) {
        wire.set_imu_calibration_error(
            encodeImuCalibrationError(*domain.getIf<::rosa::hardware::ImuCalibrationError>()));
    }
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<ImuSensorServiceCalibrateZeroBiasRequestArguments, TransportFailure>
decodeImuSensorServiceCalibrateZeroBiasRequest(
    const ::rosa::hardware::grpc::ImuSensorServiceCalibrateZeroBiasRequest& wire) {
    ImuSensorServiceCalibrateZeroBiasRequestArguments decoded;
    decoded.duration = ::std::chrono::duration<int64_t, ::std::nano>(wire.duration());
    decoded.sensorId = wire.sensor_id();
    return decoded;
}

::rosa::hardware::grpc::ImuSensorServiceCalibrateZeroBiasRequest encodeImuSensorServiceCalibrateZeroBiasRequest(
    const ImuSensorServiceCalibrateZeroBiasRequestArguments& domain) {
    ::rosa::hardware::grpc::ImuSensorServiceCalibrateZeroBiasRequest wire;
    wire.set_duration(::std::chrono::duration_cast<::std::chrono::nanoseconds>((domain.duration)).count());
    wire.set_sensor_id(domain.sensorId);
    return wire;
}

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::hardware::ImuCalibrationError, ::rosa::TransportError>>,
               TransportFailure>
decodeImuSensorServiceCalibrateZeroBiasResponse(
    const ::rosa::hardware::grpc::ImuSensorServiceCalibrateZeroBiasResponse& wire) {
    if (wire.result_case() == ::rosa::hardware::grpc::ImuSensorServiceCalibrateZeroBiasResponse::kError) {
        auto decoded = decodeImuSensorServiceCalibrateZeroBiasError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<void, ::rosa::Failure<::rosa::hardware::ImuCalibrationError, ::rosa::TransportError>>(
            ::tl::unexpected(::std::move(*decoded)));
    }
    return ::tl::expected<void, ::rosa::Failure<::rosa::hardware::ImuCalibrationError, ::rosa::TransportError>>();
}

::rosa::hardware::grpc::ImuSensorServiceCalibrateZeroBiasResponse encodeImuSensorServiceCalibrateZeroBiasResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::hardware::ImuCalibrationError, ::rosa::TransportError>>&
        domain) {
    ::rosa::hardware::grpc::ImuSensorServiceCalibrateZeroBiasResponse wire;
    if (domain.has_value()) {
        // A void success sets no arm.
    } else {
        *wire.mutable_error() = encodeImuSensorServiceCalibrateZeroBiasError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::TransportError>, TransportFailure> decodeImuSensorServiceGetDeviceInfoError(
    const ::rosa::hardware::grpc::ImuSensorServiceGetDeviceInfoError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::hardware::grpc::ImuSensorServiceGetDeviceInfoError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::hardware::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::TransportError>(::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::hardware::grpc::ImuSensorServiceGetDeviceInfoError encodeImuSensorServiceGetDeviceInfoError(
    const ::rosa::Failure<::rosa::TransportError>& domain) {
    ::rosa::hardware::grpc::ImuSensorServiceGetDeviceInfoError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<ImuSensorServiceGetDeviceInfoRequestArguments, TransportFailure>
decodeImuSensorServiceGetDeviceInfoRequest(const ::rosa::hardware::grpc::ImuSensorServiceGetDeviceInfoRequest& wire) {
    ImuSensorServiceGetDeviceInfoRequestArguments decoded;
    decoded.sensorId = wire.sensor_id();
    return decoded;
}

::rosa::hardware::grpc::ImuSensorServiceGetDeviceInfoRequest encodeImuSensorServiceGetDeviceInfoRequest(
    const ImuSensorServiceGetDeviceInfoRequestArguments& domain) {
    ::rosa::hardware::grpc::ImuSensorServiceGetDeviceInfoRequest wire;
    wire.set_sensor_id(domain.sensorId);
    return wire;
}

::tl::expected<::tl::expected<::tl::optional<::rosa::hardware::ImuDeviceInfo>, ::rosa::Failure<::rosa::TransportError>>,
               TransportFailure>
decodeImuSensorServiceGetDeviceInfoResponse(const ::rosa::hardware::grpc::ImuSensorServiceGetDeviceInfoResponse& wire) {
    if (wire.result_case() == ::rosa::hardware::grpc::ImuSensorServiceGetDeviceInfoResponse::kError) {
        auto decoded = decodeImuSensorServiceGetDeviceInfoError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<::tl::optional<::rosa::hardware::ImuDeviceInfo>, ::rosa::Failure<::rosa::TransportError>>(
            ::tl::unexpected(::std::move(*decoded)));
    }
    ::tl::optional<::rosa::hardware::ImuDeviceInfo> decoded;
    if (wire.has_ok()) {
        auto ok_value = decodeImuDeviceInfo(wire.ok());
        if (!ok_value) {
            return ::tl::unexpected(decodeAt(ok_value.error(), "ok"));
        }
        decoded = ::std::move(*ok_value);
    }
    return ::tl::expected<::tl::optional<::rosa::hardware::ImuDeviceInfo>, ::rosa::Failure<::rosa::TransportError>>(
        ::std::move(decoded));
}

::rosa::hardware::grpc::ImuSensorServiceGetDeviceInfoResponse encodeImuSensorServiceGetDeviceInfoResponse(
    const ::tl::expected<::tl::optional<::rosa::hardware::ImuDeviceInfo>, ::rosa::Failure<::rosa::TransportError>>&
        domain) {
    ::rosa::hardware::grpc::ImuSensorServiceGetDeviceInfoResponse wire;
    if (domain.has_value()) {
        if (domain.value()) {
            *wire.mutable_ok() = encodeImuDeviceInfo(*domain.value());
        }
    } else {
        *wire.mutable_error() = encodeImuSensorServiceGetDeviceInfoError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::TransportError>, TransportFailure>
decodeImuSensorServiceGetLatestMeasurementError(
    const ::rosa::hardware::grpc::ImuSensorServiceGetLatestMeasurementError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::hardware::grpc::ImuSensorServiceGetLatestMeasurementError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::hardware::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::TransportError>(::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::hardware::grpc::ImuSensorServiceGetLatestMeasurementError encodeImuSensorServiceGetLatestMeasurementError(
    const ::rosa::Failure<::rosa::TransportError>& domain) {
    ::rosa::hardware::grpc::ImuSensorServiceGetLatestMeasurementError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<ImuSensorServiceGetLatestMeasurementRequestArguments, TransportFailure>
decodeImuSensorServiceGetLatestMeasurementRequest(
    const ::rosa::hardware::grpc::ImuSensorServiceGetLatestMeasurementRequest& wire) {
    ImuSensorServiceGetLatestMeasurementRequestArguments decoded;
    decoded.sensorId = wire.sensor_id();
    return decoded;
}

::rosa::hardware::grpc::ImuSensorServiceGetLatestMeasurementRequest encodeImuSensorServiceGetLatestMeasurementRequest(
    const ImuSensorServiceGetLatestMeasurementRequestArguments& domain) {
    ::rosa::hardware::grpc::ImuSensorServiceGetLatestMeasurementRequest wire;
    wire.set_sensor_id(domain.sensorId);
    return wire;
}

::tl::expected<
    ::tl::expected<::tl::optional<::rosa::hardware::ImuMeasurement>, ::rosa::Failure<::rosa::TransportError>>,
    TransportFailure>
decodeImuSensorServiceGetLatestMeasurementResponse(
    const ::rosa::hardware::grpc::ImuSensorServiceGetLatestMeasurementResponse& wire) {
    if (wire.result_case() == ::rosa::hardware::grpc::ImuSensorServiceGetLatestMeasurementResponse::kError) {
        auto decoded = decodeImuSensorServiceGetLatestMeasurementError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<::tl::optional<::rosa::hardware::ImuMeasurement>,
                              ::rosa::Failure<::rosa::TransportError>>(::tl::unexpected(::std::move(*decoded)));
    }
    ::tl::optional<::rosa::hardware::ImuMeasurement> decoded;
    if (wire.has_ok()) {
        auto ok_value = decodeImuMeasurement(wire.ok());
        if (!ok_value) {
            return ::tl::unexpected(decodeAt(ok_value.error(), "ok"));
        }
        decoded = ::std::move(*ok_value);
    }
    return ::tl::expected<::tl::optional<::rosa::hardware::ImuMeasurement>, ::rosa::Failure<::rosa::TransportError>>(
        ::std::move(decoded));
}

::rosa::hardware::grpc::ImuSensorServiceGetLatestMeasurementResponse encodeImuSensorServiceGetLatestMeasurementResponse(
    const ::tl::expected<::tl::optional<::rosa::hardware::ImuMeasurement>, ::rosa::Failure<::rosa::TransportError>>&
        domain) {
    ::rosa::hardware::grpc::ImuSensorServiceGetLatestMeasurementResponse wire;
    if (domain.has_value()) {
        if (domain.value()) {
            *wire.mutable_ok() = encodeImuMeasurement(*domain.value());
        }
    } else {
        *wire.mutable_error() = encodeImuSensorServiceGetLatestMeasurementError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::TransportError>, TransportFailure> decodeImuSensorServiceListSensorIdsError(
    const ::rosa::hardware::grpc::ImuSensorServiceListSensorIdsError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::hardware::grpc::ImuSensorServiceListSensorIdsError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::hardware::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::TransportError>(::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::hardware::grpc::ImuSensorServiceListSensorIdsError encodeImuSensorServiceListSensorIdsError(
    const ::rosa::Failure<::rosa::TransportError>& domain) {
    ::rosa::hardware::grpc::ImuSensorServiceListSensorIdsError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<ImuSensorServiceListSensorIdsRequestArguments, TransportFailure>
decodeImuSensorServiceListSensorIdsRequest(const ::rosa::hardware::grpc::ImuSensorServiceListSensorIdsRequest&) {
    ImuSensorServiceListSensorIdsRequestArguments decoded;
    return decoded;
}

::rosa::hardware::grpc::ImuSensorServiceListSensorIdsRequest encodeImuSensorServiceListSensorIdsRequest(
    const ImuSensorServiceListSensorIdsRequestArguments&) {
    ::rosa::hardware::grpc::ImuSensorServiceListSensorIdsRequest wire;
    return wire;
}

::tl::expected<::tl::expected<::std::vector<::std::string>, ::rosa::Failure<::rosa::TransportError>>, TransportFailure>
decodeImuSensorServiceListSensorIdsResponse(const ::rosa::hardware::grpc::ImuSensorServiceListSensorIdsResponse& wire) {
    if (wire.result_case() == ::rosa::hardware::grpc::ImuSensorServiceListSensorIdsResponse::kError) {
        auto decoded = decodeImuSensorServiceListSensorIdsError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<::std::vector<::std::string>, ::rosa::Failure<::rosa::TransportError>>(
            ::tl::unexpected(::std::move(*decoded)));
    }
    ::std::vector<::std::string> decoded;
    if (!wire.has_ok()) {
        return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field ok"));
    }
    {
        ::std::vector<::std::string> collected;
        for (const auto& element : wire.ok().value()) {
            collected.push_back(element);
        }
        decoded = ::std::move(collected);
    }
    return ::tl::expected<::std::vector<::std::string>, ::rosa::Failure<::rosa::TransportError>>(::std::move(decoded));
}

::rosa::hardware::grpc::ImuSensorServiceListSensorIdsResponse encodeImuSensorServiceListSensorIdsResponse(
    const ::tl::expected<::std::vector<::std::string>, ::rosa::Failure<::rosa::TransportError>>& domain) {
    ::rosa::hardware::grpc::ImuSensorServiceListSensorIdsResponse wire;
    if (domain.has_value()) {
        wire.mutable_ok();
        for (const auto& item : domain.value()) {
            (*wire.mutable_ok()).add_value(item);
        }
    } else {
        *wire.mutable_error() = encodeImuSensorServiceListSensorIdsError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::TransportError>, TransportFailure> decodeImuSensorServiceListSensorsError(
    const ::rosa::hardware::grpc::ImuSensorServiceListSensorsError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::hardware::grpc::ImuSensorServiceListSensorsError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::hardware::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::TransportError>(::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::hardware::grpc::ImuSensorServiceListSensorsError encodeImuSensorServiceListSensorsError(
    const ::rosa::Failure<::rosa::TransportError>& domain) {
    ::rosa::hardware::grpc::ImuSensorServiceListSensorsError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<ImuSensorServiceListSensorsRequestArguments, TransportFailure> decodeImuSensorServiceListSensorsRequest(
    const ::rosa::hardware::grpc::ImuSensorServiceListSensorsRequest&) {
    ImuSensorServiceListSensorsRequestArguments decoded;
    return decoded;
}

::rosa::hardware::grpc::ImuSensorServiceListSensorsRequest encodeImuSensorServiceListSensorsRequest(
    const ImuSensorServiceListSensorsRequestArguments&) {
    ::rosa::hardware::grpc::ImuSensorServiceListSensorsRequest wire;
    return wire;
}

::tl::expected<::tl::expected<::std::vector<::rosa::hardware::ImuDeviceInfo>, ::rosa::Failure<::rosa::TransportError>>,
               TransportFailure>
decodeImuSensorServiceListSensorsResponse(const ::rosa::hardware::grpc::ImuSensorServiceListSensorsResponse& wire) {
    if (wire.result_case() == ::rosa::hardware::grpc::ImuSensorServiceListSensorsResponse::kError) {
        auto decoded = decodeImuSensorServiceListSensorsError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<::std::vector<::rosa::hardware::ImuDeviceInfo>, ::rosa::Failure<::rosa::TransportError>>(
            ::tl::unexpected(::std::move(*decoded)));
    }
    ::std::vector<::rosa::hardware::ImuDeviceInfo> decoded;
    if (!wire.has_ok()) {
        return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field ok"));
    }
    {
        ::std::vector<::rosa::hardware::ImuDeviceInfo> collected;
        for (const auto& element : wire.ok().value()) {
            auto leaf_value = decodeImuDeviceInfo(element);
            if (!leaf_value) {
                return ::tl::unexpected(
                    decodeAt(leaf_value.error(), "value[" + ::std::to_string(collected.size()) + "]"));
            }
            collected.push_back(::std::move(*leaf_value));
        }
        decoded = ::std::move(collected);
    }
    return ::tl::expected<::std::vector<::rosa::hardware::ImuDeviceInfo>, ::rosa::Failure<::rosa::TransportError>>(
        ::std::move(decoded));
}

::rosa::hardware::grpc::ImuSensorServiceListSensorsResponse encodeImuSensorServiceListSensorsResponse(
    const ::tl::expected<::std::vector<::rosa::hardware::ImuDeviceInfo>, ::rosa::Failure<::rosa::TransportError>>&
        domain) {
    ::rosa::hardware::grpc::ImuSensorServiceListSensorsResponse wire;
    if (domain.has_value()) {
        wire.mutable_ok();
        for (const auto& item : domain.value()) {
            *(*wire.mutable_ok()).add_value() = encodeImuDeviceInfo(item);
        }
    } else {
        *wire.mutable_error() = encodeImuSensorServiceListSensorsError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::Issue<::rosa::TransportError>, TransportFailure> decodeImuSensorServiceObserveStatusIssue(
    const ::rosa::hardware::grpc::ImuSensorServiceObserveStatusIssue& wire) {
    switch (wire.reason_case()) {
    case ::rosa::hardware::grpc::ImuSensorServiceObserveStatusIssue::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::hardware::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Issue<::rosa::TransportError>(::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::hardware::grpc::ImuSensorServiceObserveStatusIssue encodeImuSensorServiceObserveStatusIssue(
    const ::rosa::Issue<::rosa::TransportError>& domain) {
    ::rosa::hardware::grpc::ImuSensorServiceObserveStatusIssue wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<::rosa::StateSnapshot<::rosa::hardware::ImuSensorStatus, ::rosa::Issue<::rosa::TransportError>>,
               TransportFailure>
decodeImuSensorServiceObserveStatusNotification(
    const ::rosa::hardware::grpc::ImuSensorServiceObserveStatusNotification& wire) {
    if (wire.snapshot_case() == ::rosa::hardware::grpc::ImuSensorServiceObserveStatusNotification::kCurrent) {
        ::rosa::hardware::ImuSensorStatus decoded;
        if (!wire.has_current()) {
            return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field current"));
        }
        auto current_value = decodeImuSensorStatus(wire.current());
        if (!current_value) {
            return ::tl::unexpected(decodeAt(current_value.error(), "current"));
        }
        decoded = ::std::move(*current_value);
        return ::rosa::StateSnapshot<::rosa::hardware::ImuSensorStatus, ::rosa::Issue<::rosa::TransportError>>::current(
            ::std::move(decoded));
    }
    if (wire.snapshot_case() == ::rosa::hardware::grpc::ImuSensorServiceObserveStatusNotification::kStale) {
        const ::rosa::hardware::grpc::ImuSensorServiceObserveStatusNotificationStale& snapshot = wire.stale();
        auto stale_issue = decodeImuSensorServiceObserveStatusIssue(snapshot.issue());
        if (!stale_issue) {
            return ::tl::unexpected(stale_issue.error());
        }
        if (snapshot.has_last()) {
            ::rosa::hardware::ImuSensorStatus stale_last;
            if (!snapshot.has_last()) {
                return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field last"));
            }
            auto last_value = decodeImuSensorStatus(snapshot.last());
            if (!last_value) {
                return ::tl::unexpected(decodeAt(last_value.error(), "last"));
            }
            stale_last = ::std::move(*last_value);
            return ::rosa::StateSnapshot<::rosa::hardware::ImuSensorStatus,
                                         ::rosa::Issue<::rosa::TransportError>>::stale(::std::move(stale_last),
                                                                                       ::std::move(*stale_issue));
        }
        return ::rosa::StateSnapshot<::rosa::hardware::ImuSensorStatus,
                                     ::rosa::Issue<::rosa::TransportError>>::unavailable(::std::move(*stale_issue));
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing snapshot"));
}

::rosa::hardware::grpc::ImuSensorServiceObserveStatusNotification
encodeImuSensorServiceObserveStatusNotificationCurrent(const ::rosa::hardware::ImuSensorStatus& domain) {
    ::rosa::hardware::grpc::ImuSensorServiceObserveStatusNotification wire;
    *wire.mutable_current() = encodeImuSensorStatus(domain);
    return wire;
}

::rosa::hardware::grpc::ImuSensorServiceObserveStatusNotification encodeImuSensorServiceObserveStatusNotificationStale(
    const ::rosa::hardware::ImuSensorStatus& last, const ::rosa::Issue<::rosa::TransportError>& issue) {
    ::rosa::hardware::grpc::ImuSensorServiceObserveStatusNotification wire;
    auto& snapshot = *wire.mutable_stale();
    *snapshot.mutable_last() = encodeImuSensorStatus(last);
    *snapshot.mutable_issue() = encodeImuSensorServiceObserveStatusIssue(issue);
    return wire;
}

::rosa::hardware::grpc::ImuSensorServiceObserveStatusNotification
encodeImuSensorServiceObserveStatusNotificationUnavailable(const ::rosa::Issue<::rosa::TransportError>& issue) {
    ::rosa::hardware::grpc::ImuSensorServiceObserveStatusNotification wire;
    auto& snapshot = *wire.mutable_stale();
    *snapshot.mutable_issue() = encodeImuSensorServiceObserveStatusIssue(issue);
    return wire;
}

::tl::expected<ImuSensorServiceObserveStatusRequestArguments, TransportFailure>
decodeImuSensorServiceObserveStatusRequest(const ::rosa::hardware::grpc::ImuSensorServiceObserveStatusRequest& wire) {
    ImuSensorServiceObserveStatusRequestArguments decoded;
    decoded.sensorId = wire.sensor_id();
    return decoded;
}

::rosa::hardware::grpc::ImuSensorServiceObserveStatusRequest encodeImuSensorServiceObserveStatusRequest(
    const ImuSensorServiceObserveStatusRequestArguments& domain) {
    ::rosa::hardware::grpc::ImuSensorServiceObserveStatusRequest wire;
    wire.set_sensor_id(domain.sensorId);
    return wire;
}

::tl::expected<::rosa::Issue<::rosa::TransportError>, TransportFailure>
decodeImuSensorServiceSubscribeMeasurementsIssue(
    const ::rosa::hardware::grpc::ImuSensorServiceSubscribeMeasurementsIssue& wire) {
    switch (wire.reason_case()) {
    case ::rosa::hardware::grpc::ImuSensorServiceSubscribeMeasurementsIssue::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::hardware::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Issue<::rosa::TransportError>(::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::hardware::grpc::ImuSensorServiceSubscribeMeasurementsIssue encodeImuSensorServiceSubscribeMeasurementsIssue(
    const ::rosa::Issue<::rosa::TransportError>& domain) {
    ::rosa::hardware::grpc::ImuSensorServiceSubscribeMeasurementsIssue wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

bool is_ImuSensorServiceSubscribeMeasurementsNotification_gap(
    const ::rosa::hardware::grpc::ImuSensorServiceSubscribeMeasurementsNotification& wire) {
    return wire.notification_case() ==
           ::rosa::hardware::grpc::ImuSensorServiceSubscribeMeasurementsNotification::kDiscontinuity;
}

::tl::expected<::tl::expected<::rosa::hardware::ImuMeasurement, ::rosa::Issue<::rosa::TransportError>>,
               TransportFailure>
decodeImuSensorServiceSubscribeMeasurementsNotification(
    const ::rosa::hardware::grpc::ImuSensorServiceSubscribeMeasurementsNotification& wire) {
    if (wire.notification_case() == ::rosa::hardware::grpc::ImuSensorServiceSubscribeMeasurementsNotification::kEvent) {
        ::rosa::hardware::ImuMeasurement decoded;
        if (!wire.has_event()) {
            return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field event"));
        }
        auto event_value = decodeImuMeasurement(wire.event());
        if (!event_value) {
            return ::tl::unexpected(decodeAt(event_value.error(), "event"));
        }
        decoded = ::std::move(*event_value);
        return ::tl::expected<::rosa::hardware::ImuMeasurement, ::rosa::Issue<::rosa::TransportError>>(
            ::std::move(decoded));
    }
    if (wire.notification_case() == ::rosa::hardware::grpc::ImuSensorServiceSubscribeMeasurementsNotification::kIssue) {
        auto decoded = decodeImuSensorServiceSubscribeMeasurementsIssue(wire.issue());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<::rosa::hardware::ImuMeasurement, ::rosa::Issue<::rosa::TransportError>>(
            ::tl::unexpected(::std::move(*decoded)));
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing notification"));
}

::rosa::hardware::grpc::ImuSensorServiceSubscribeMeasurementsNotification
encodeImuSensorServiceSubscribeMeasurementsNotificationEvent(const ::rosa::hardware::ImuMeasurement& domain) {
    ::rosa::hardware::grpc::ImuSensorServiceSubscribeMeasurementsNotification wire;
    *wire.mutable_event() = encodeImuMeasurement(domain);
    return wire;
}

::rosa::hardware::grpc::ImuSensorServiceSubscribeMeasurementsNotification
encodeImuSensorServiceSubscribeMeasurementsNotificationDiscontinuity() {
    ::rosa::hardware::grpc::ImuSensorServiceSubscribeMeasurementsNotification wire;
    wire.mutable_discontinuity();
    return wire;
}

::rosa::hardware::grpc::ImuSensorServiceSubscribeMeasurementsNotification
encodeImuSensorServiceSubscribeMeasurementsNotificationIssue(const ::rosa::Issue<::rosa::TransportError>& domain) {
    ::rosa::hardware::grpc::ImuSensorServiceSubscribeMeasurementsNotification wire;
    *wire.mutable_issue() = encodeImuSensorServiceSubscribeMeasurementsIssue(domain);
    return wire;
}

::tl::expected<ImuSensorServiceSubscribeMeasurementsRequestArguments, TransportFailure>
decodeImuSensorServiceSubscribeMeasurementsRequest(
    const ::rosa::hardware::grpc::ImuSensorServiceSubscribeMeasurementsRequest& wire) {
    ImuSensorServiceSubscribeMeasurementsRequestArguments decoded;
    decoded.sensorId = wire.sensor_id();
    return decoded;
}

::rosa::hardware::grpc::ImuSensorServiceSubscribeMeasurementsRequest encodeImuSensorServiceSubscribeMeasurementsRequest(
    const ImuSensorServiceSubscribeMeasurementsRequestArguments& domain) {
    ::rosa::hardware::grpc::ImuSensorServiceSubscribeMeasurementsRequest wire;
    wire.set_sensor_id(domain.sensorId);
    return wire;
}

::tl::expected<::rosa::hardware::ImuSensorStatus, TransportFailure> decodeImuSensorStatus(
    const ::rosa::hardware::grpc::ImuSensorStatus& wire) {
    ::rosa::hardware::ImuSensorStatus decoded;
    decoded.sensorId = wire.sensor_id();
    auto state_value = decodeImuSensorState(static_cast<::rosa::hardware::grpc::ImuSensorState>(wire.state()));
    if (!state_value) {
        return ::tl::unexpected(decodeAt(state_value.error(), "state"));
    }
    decoded.state = ::std::move(*state_value);
    decoded.timestamp = ::std::chrono::time_point<::std::chrono::system_clock, ::std::chrono::nanoseconds>(
        ::std::chrono::nanoseconds(wire.timestamp()));
    return decoded;
}

::rosa::hardware::grpc::ImuSensorStatus encodeImuSensorStatus(const ::rosa::hardware::ImuSensorStatus& domain) {
    ::rosa::hardware::grpc::ImuSensorStatus wire;
    wire.set_sensor_id(domain.sensorId);
    wire.set_state(encodeImuSensorState(domain.state));
    wire.set_timestamp(
        ::std::chrono::duration_cast<::std::chrono::nanoseconds>((domain.timestamp).time_since_epoch()).count());
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::TransportError>, TransportFailure> decodeJointControlServiceDisableError(
    const ::rosa::hardware::grpc::JointControlServiceDisableError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::hardware::grpc::JointControlServiceDisableError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::hardware::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::TransportError>(::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::hardware::grpc::JointControlServiceDisableError encodeJointControlServiceDisableError(
    const ::rosa::Failure<::rosa::TransportError>& domain) {
    ::rosa::hardware::grpc::JointControlServiceDisableError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<JointControlServiceDisableRequestArguments, TransportFailure> decodeJointControlServiceDisableRequest(
    const ::rosa::hardware::grpc::JointControlServiceDisableRequest& wire) {
    JointControlServiceDisableRequestArguments decoded;
    {
        ::std::vector<::std::string> collected;
        for (const auto& element : wire.joint_ids()) {
            collected.push_back(element);
        }
        decoded.jointIds = ::std::move(collected);
    }
    return decoded;
}

::rosa::hardware::grpc::JointControlServiceDisableRequest encodeJointControlServiceDisableRequest(
    const JointControlServiceDisableRequestArguments& domain) {
    ::rosa::hardware::grpc::JointControlServiceDisableRequest wire;
    for (const auto& item : domain.jointIds) {
        wire.add_joint_ids(item);
    }
    return wire;
}

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>, TransportFailure>
decodeJointControlServiceDisableResponse(const ::rosa::hardware::grpc::JointControlServiceDisableResponse& wire) {
    if (wire.result_case() == ::rosa::hardware::grpc::JointControlServiceDisableResponse::kError) {
        auto decoded = decodeJointControlServiceDisableError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>(::tl::unexpected(::std::move(*decoded)));
    }
    return ::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>();
}

::rosa::hardware::grpc::JointControlServiceDisableResponse encodeJointControlServiceDisableResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>& domain) {
    ::rosa::hardware::grpc::JointControlServiceDisableResponse wire;
    if (domain.has_value()) {
        // A void success sets no arm.
    } else {
        *wire.mutable_error() = encodeJointControlServiceDisableError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::hardware::EnableJointError, ::rosa::TransportError>, TransportFailure>
decodeJointControlServiceEnableError(const ::rosa::hardware::grpc::JointControlServiceEnableError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::hardware::grpc::JointControlServiceEnableError::kEnableJointError: {
        auto reason =
            decodeEnableJointError(static_cast<::rosa::hardware::grpc::EnableJointError>(wire.enable_joint_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::hardware::EnableJointError, ::rosa::TransportError>(::std::move(*reason),
                                                                                           wire.code(), wire.message());
    }
    case ::rosa::hardware::grpc::JointControlServiceEnableError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::hardware::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::hardware::EnableJointError, ::rosa::TransportError>(::std::move(*reason),
                                                                                           wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::hardware::grpc::JointControlServiceEnableError encodeJointControlServiceEnableError(
    const ::rosa::Failure<::rosa::hardware::EnableJointError, ::rosa::TransportError>& domain) {
    ::rosa::hardware::grpc::JointControlServiceEnableError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::hardware::EnableJointError>()) {
        wire.set_enable_joint_error(encodeEnableJointError(*domain.getIf<::rosa::hardware::EnableJointError>()));
    }
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<JointControlServiceEnableRequestArguments, TransportFailure> decodeJointControlServiceEnableRequest(
    const ::rosa::hardware::grpc::JointControlServiceEnableRequest& wire) {
    JointControlServiceEnableRequestArguments decoded;
    {
        ::std::vector<::std::string> collected;
        for (const auto& element : wire.joint_ids()) {
            collected.push_back(element);
        }
        decoded.jointIds = ::std::move(collected);
    }
    return decoded;
}

::rosa::hardware::grpc::JointControlServiceEnableRequest encodeJointControlServiceEnableRequest(
    const JointControlServiceEnableRequestArguments& domain) {
    ::rosa::hardware::grpc::JointControlServiceEnableRequest wire;
    for (const auto& item : domain.jointIds) {
        wire.add_joint_ids(item);
    }
    return wire;
}

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::hardware::EnableJointError, ::rosa::TransportError>>,
               TransportFailure>
decodeJointControlServiceEnableResponse(const ::rosa::hardware::grpc::JointControlServiceEnableResponse& wire) {
    if (wire.result_case() == ::rosa::hardware::grpc::JointControlServiceEnableResponse::kError) {
        auto decoded = decodeJointControlServiceEnableError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<void, ::rosa::Failure<::rosa::hardware::EnableJointError, ::rosa::TransportError>>(
            ::tl::unexpected(::std::move(*decoded)));
    }
    return ::tl::expected<void, ::rosa::Failure<::rosa::hardware::EnableJointError, ::rosa::TransportError>>();
}

::rosa::hardware::grpc::JointControlServiceEnableResponse encodeJointControlServiceEnableResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::hardware::EnableJointError, ::rosa::TransportError>>& domain) {
    ::rosa::hardware::grpc::JointControlServiceEnableResponse wire;
    if (domain.has_value()) {
        // A void success sets no arm.
    } else {
        *wire.mutable_error() = encodeJointControlServiceEnableError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::TransportError>, TransportFailure> decodeJointControlServiceGetJointIdsError(
    const ::rosa::hardware::grpc::JointControlServiceGetJointIdsError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::hardware::grpc::JointControlServiceGetJointIdsError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::hardware::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::TransportError>(::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::hardware::grpc::JointControlServiceGetJointIdsError encodeJointControlServiceGetJointIdsError(
    const ::rosa::Failure<::rosa::TransportError>& domain) {
    ::rosa::hardware::grpc::JointControlServiceGetJointIdsError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<JointControlServiceGetJointIdsRequestArguments, TransportFailure>
decodeJointControlServiceGetJointIdsRequest(const ::rosa::hardware::grpc::JointControlServiceGetJointIdsRequest&) {
    JointControlServiceGetJointIdsRequestArguments decoded;
    return decoded;
}

::rosa::hardware::grpc::JointControlServiceGetJointIdsRequest encodeJointControlServiceGetJointIdsRequest(
    const JointControlServiceGetJointIdsRequestArguments&) {
    ::rosa::hardware::grpc::JointControlServiceGetJointIdsRequest wire;
    return wire;
}

::tl::expected<::tl::expected<::std::vector<::std::string>, ::rosa::Failure<::rosa::TransportError>>, TransportFailure>
decodeJointControlServiceGetJointIdsResponse(
    const ::rosa::hardware::grpc::JointControlServiceGetJointIdsResponse& wire) {
    if (wire.result_case() == ::rosa::hardware::grpc::JointControlServiceGetJointIdsResponse::kError) {
        auto decoded = decodeJointControlServiceGetJointIdsError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<::std::vector<::std::string>, ::rosa::Failure<::rosa::TransportError>>(
            ::tl::unexpected(::std::move(*decoded)));
    }
    ::std::vector<::std::string> decoded;
    if (!wire.has_ok()) {
        return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field ok"));
    }
    {
        ::std::vector<::std::string> collected;
        for (const auto& element : wire.ok().value()) {
            collected.push_back(element);
        }
        decoded = ::std::move(collected);
    }
    return ::tl::expected<::std::vector<::std::string>, ::rosa::Failure<::rosa::TransportError>>(::std::move(decoded));
}

::rosa::hardware::grpc::JointControlServiceGetJointIdsResponse encodeJointControlServiceGetJointIdsResponse(
    const ::tl::expected<::std::vector<::std::string>, ::rosa::Failure<::rosa::TransportError>>& domain) {
    ::rosa::hardware::grpc::JointControlServiceGetJointIdsResponse wire;
    if (domain.has_value()) {
        wire.mutable_ok();
        for (const auto& item : domain.value()) {
            (*wire.mutable_ok()).add_value(item);
        }
    } else {
        *wire.mutable_error() = encodeJointControlServiceGetJointIdsError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::Issue<::rosa::TransportError>, TransportFailure> decodeJointControlServiceObserveStatesIssue(
    const ::rosa::hardware::grpc::JointControlServiceObserveStatesIssue& wire) {
    switch (wire.reason_case()) {
    case ::rosa::hardware::grpc::JointControlServiceObserveStatesIssue::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::hardware::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Issue<::rosa::TransportError>(::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::hardware::grpc::JointControlServiceObserveStatesIssue encodeJointControlServiceObserveStatesIssue(
    const ::rosa::Issue<::rosa::TransportError>& domain) {
    ::rosa::hardware::grpc::JointControlServiceObserveStatesIssue wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<::rosa::StateSnapshot<::rosa::hardware::JointStateGroup, ::rosa::Issue<::rosa::TransportError>>,
               TransportFailure>
decodeJointControlServiceObserveStatesNotification(
    const ::rosa::hardware::grpc::JointControlServiceObserveStatesNotification& wire) {
    if (wire.snapshot_case() == ::rosa::hardware::grpc::JointControlServiceObserveStatesNotification::kCurrent) {
        ::rosa::hardware::JointStateGroup decoded;
        if (!wire.has_current()) {
            return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field current"));
        }
        auto current_value = decodeJointStateGroup(wire.current());
        if (!current_value) {
            return ::tl::unexpected(decodeAt(current_value.error(), "current"));
        }
        decoded = ::std::move(*current_value);
        return ::rosa::StateSnapshot<::rosa::hardware::JointStateGroup, ::rosa::Issue<::rosa::TransportError>>::current(
            ::std::move(decoded));
    }
    if (wire.snapshot_case() == ::rosa::hardware::grpc::JointControlServiceObserveStatesNotification::kStale) {
        const ::rosa::hardware::grpc::JointControlServiceObserveStatesNotificationStale& snapshot = wire.stale();
        auto stale_issue = decodeJointControlServiceObserveStatesIssue(snapshot.issue());
        if (!stale_issue) {
            return ::tl::unexpected(stale_issue.error());
        }
        if (snapshot.has_last()) {
            ::rosa::hardware::JointStateGroup stale_last;
            if (!snapshot.has_last()) {
                return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field last"));
            }
            auto last_value = decodeJointStateGroup(snapshot.last());
            if (!last_value) {
                return ::tl::unexpected(decodeAt(last_value.error(), "last"));
            }
            stale_last = ::std::move(*last_value);
            return ::rosa::StateSnapshot<::rosa::hardware::JointStateGroup,
                                         ::rosa::Issue<::rosa::TransportError>>::stale(::std::move(stale_last),
                                                                                       ::std::move(*stale_issue));
        }
        return ::rosa::StateSnapshot<::rosa::hardware::JointStateGroup,
                                     ::rosa::Issue<::rosa::TransportError>>::unavailable(::std::move(*stale_issue));
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing snapshot"));
}

::rosa::hardware::grpc::JointControlServiceObserveStatesNotification
encodeJointControlServiceObserveStatesNotificationCurrent(const ::rosa::hardware::JointStateGroup& domain) {
    ::rosa::hardware::grpc::JointControlServiceObserveStatesNotification wire;
    *wire.mutable_current() = encodeJointStateGroup(domain);
    return wire;
}

::rosa::hardware::grpc::JointControlServiceObserveStatesNotification
encodeJointControlServiceObserveStatesNotificationStale(const ::rosa::hardware::JointStateGroup& last,
                                                        const ::rosa::Issue<::rosa::TransportError>& issue) {
    ::rosa::hardware::grpc::JointControlServiceObserveStatesNotification wire;
    auto& snapshot = *wire.mutable_stale();
    *snapshot.mutable_last() = encodeJointStateGroup(last);
    *snapshot.mutable_issue() = encodeJointControlServiceObserveStatesIssue(issue);
    return wire;
}

::rosa::hardware::grpc::JointControlServiceObserveStatesNotification
encodeJointControlServiceObserveStatesNotificationUnavailable(const ::rosa::Issue<::rosa::TransportError>& issue) {
    ::rosa::hardware::grpc::JointControlServiceObserveStatesNotification wire;
    auto& snapshot = *wire.mutable_stale();
    *snapshot.mutable_issue() = encodeJointControlServiceObserveStatesIssue(issue);
    return wire;
}

::tl::expected<JointControlServiceObserveStatesRequestArguments, TransportFailure>
decodeJointControlServiceObserveStatesRequest(
    const ::rosa::hardware::grpc::JointControlServiceObserveStatesRequest& wire) {
    JointControlServiceObserveStatesRequestArguments decoded;
    {
        ::std::vector<::std::string> collected;
        for (const auto& element : wire.joint_ids()) {
            collected.push_back(element);
        }
        decoded.jointIds = ::std::move(collected);
    }
    return decoded;
}

::rosa::hardware::grpc::JointControlServiceObserveStatesRequest encodeJointControlServiceObserveStatesRequest(
    const JointControlServiceObserveStatesRequestArguments& domain) {
    ::rosa::hardware::grpc::JointControlServiceObserveStatesRequest wire;
    for (const auto& item : domain.jointIds) {
        wire.add_joint_ids(item);
    }
    return wire;
}

::tl::expected<::rosa::Issue<::rosa::TransportError>, TransportFailure> decodeJointControlServiceObserveStatusesIssue(
    const ::rosa::hardware::grpc::JointControlServiceObserveStatusesIssue& wire) {
    switch (wire.reason_case()) {
    case ::rosa::hardware::grpc::JointControlServiceObserveStatusesIssue::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::hardware::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Issue<::rosa::TransportError>(::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::hardware::grpc::JointControlServiceObserveStatusesIssue encodeJointControlServiceObserveStatusesIssue(
    const ::rosa::Issue<::rosa::TransportError>& domain) {
    ::rosa::hardware::grpc::JointControlServiceObserveStatusesIssue wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<::rosa::StateSnapshot<::rosa::hardware::JointStatusGroup, ::rosa::Issue<::rosa::TransportError>>,
               TransportFailure>
decodeJointControlServiceObserveStatusesNotification(
    const ::rosa::hardware::grpc::JointControlServiceObserveStatusesNotification& wire) {
    if (wire.snapshot_case() == ::rosa::hardware::grpc::JointControlServiceObserveStatusesNotification::kCurrent) {
        ::rosa::hardware::JointStatusGroup decoded;
        if (!wire.has_current()) {
            return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field current"));
        }
        auto current_value = decodeJointStatusGroup(wire.current());
        if (!current_value) {
            return ::tl::unexpected(decodeAt(current_value.error(), "current"));
        }
        decoded = ::std::move(*current_value);
        return ::rosa::StateSnapshot<::rosa::hardware::JointStatusGroup,
                                     ::rosa::Issue<::rosa::TransportError>>::current(::std::move(decoded));
    }
    if (wire.snapshot_case() == ::rosa::hardware::grpc::JointControlServiceObserveStatusesNotification::kStale) {
        const ::rosa::hardware::grpc::JointControlServiceObserveStatusesNotificationStale& snapshot = wire.stale();
        auto stale_issue = decodeJointControlServiceObserveStatusesIssue(snapshot.issue());
        if (!stale_issue) {
            return ::tl::unexpected(stale_issue.error());
        }
        if (snapshot.has_last()) {
            ::rosa::hardware::JointStatusGroup stale_last;
            if (!snapshot.has_last()) {
                return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field last"));
            }
            auto last_value = decodeJointStatusGroup(snapshot.last());
            if (!last_value) {
                return ::tl::unexpected(decodeAt(last_value.error(), "last"));
            }
            stale_last = ::std::move(*last_value);
            return ::rosa::StateSnapshot<::rosa::hardware::JointStatusGroup,
                                         ::rosa::Issue<::rosa::TransportError>>::stale(::std::move(stale_last),
                                                                                       ::std::move(*stale_issue));
        }
        return ::rosa::StateSnapshot<::rosa::hardware::JointStatusGroup,
                                     ::rosa::Issue<::rosa::TransportError>>::unavailable(::std::move(*stale_issue));
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing snapshot"));
}

::rosa::hardware::grpc::JointControlServiceObserveStatusesNotification
encodeJointControlServiceObserveStatusesNotificationCurrent(const ::rosa::hardware::JointStatusGroup& domain) {
    ::rosa::hardware::grpc::JointControlServiceObserveStatusesNotification wire;
    *wire.mutable_current() = encodeJointStatusGroup(domain);
    return wire;
}

::rosa::hardware::grpc::JointControlServiceObserveStatusesNotification
encodeJointControlServiceObserveStatusesNotificationStale(const ::rosa::hardware::JointStatusGroup& last,
                                                          const ::rosa::Issue<::rosa::TransportError>& issue) {
    ::rosa::hardware::grpc::JointControlServiceObserveStatusesNotification wire;
    auto& snapshot = *wire.mutable_stale();
    *snapshot.mutable_last() = encodeJointStatusGroup(last);
    *snapshot.mutable_issue() = encodeJointControlServiceObserveStatusesIssue(issue);
    return wire;
}

::rosa::hardware::grpc::JointControlServiceObserveStatusesNotification
encodeJointControlServiceObserveStatusesNotificationUnavailable(const ::rosa::Issue<::rosa::TransportError>& issue) {
    ::rosa::hardware::grpc::JointControlServiceObserveStatusesNotification wire;
    auto& snapshot = *wire.mutable_stale();
    *snapshot.mutable_issue() = encodeJointControlServiceObserveStatusesIssue(issue);
    return wire;
}

::tl::expected<JointControlServiceObserveStatusesRequestArguments, TransportFailure>
decodeJointControlServiceObserveStatusesRequest(
    const ::rosa::hardware::grpc::JointControlServiceObserveStatusesRequest& wire) {
    JointControlServiceObserveStatusesRequestArguments decoded;
    {
        ::std::vector<::std::string> collected;
        for (const auto& element : wire.joint_ids()) {
            collected.push_back(element);
        }
        decoded.jointIds = ::std::move(collected);
    }
    return decoded;
}

::rosa::hardware::grpc::JointControlServiceObserveStatusesRequest encodeJointControlServiceObserveStatusesRequest(
    const JointControlServiceObserveStatusesRequestArguments& domain) {
    ::rosa::hardware::grpc::JointControlServiceObserveStatusesRequest wire;
    for (const auto& item : domain.jointIds) {
        wire.add_joint_ids(item);
    }
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::hardware::SetJointTargetError, ::rosa::TransportError>, TransportFailure>
decodeJointControlServiceSetTargetsError(const ::rosa::hardware::grpc::JointControlServiceSetTargetsError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::hardware::grpc::JointControlServiceSetTargetsError::kSetJointTargetError: {
        auto reason = decodeSetJointTargetError(
            static_cast<::rosa::hardware::grpc::SetJointTargetError>(wire.set_joint_target_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::hardware::SetJointTargetError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    case ::rosa::hardware::grpc::JointControlServiceSetTargetsError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::hardware::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::hardware::SetJointTargetError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::hardware::grpc::JointControlServiceSetTargetsError encodeJointControlServiceSetTargetsError(
    const ::rosa::Failure<::rosa::hardware::SetJointTargetError, ::rosa::TransportError>& domain) {
    ::rosa::hardware::grpc::JointControlServiceSetTargetsError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::hardware::SetJointTargetError>()) {
        wire.set_set_joint_target_error(
            encodeSetJointTargetError(*domain.getIf<::rosa::hardware::SetJointTargetError>()));
    }
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<JointControlServiceSetTargetsRequestArguments, TransportFailure>
decodeJointControlServiceSetTargetsRequest(const ::rosa::hardware::grpc::JointControlServiceSetTargetsRequest& wire) {
    JointControlServiceSetTargetsRequestArguments decoded;
    {
        ::std::vector<::rosa::hardware::JointTarget> collected;
        for (const auto& element : wire.targets()) {
            auto leaf_value = decodeJointTarget(element);
            if (!leaf_value) {
                return ::tl::unexpected(
                    decodeAt(leaf_value.error(), "targets[" + ::std::to_string(collected.size()) + "]"));
            }
            collected.push_back(::std::move(*leaf_value));
        }
        decoded.targets = ::std::move(collected);
    }
    return decoded;
}

::rosa::hardware::grpc::JointControlServiceSetTargetsRequest encodeJointControlServiceSetTargetsRequest(
    const JointControlServiceSetTargetsRequestArguments& domain) {
    ::rosa::hardware::grpc::JointControlServiceSetTargetsRequest wire;
    for (const auto& item : domain.targets) {
        *wire.add_targets() = encodeJointTarget(item);
    }
    return wire;
}

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::hardware::SetJointTargetError, ::rosa::TransportError>>,
               TransportFailure>
decodeJointControlServiceSetTargetsResponse(const ::rosa::hardware::grpc::JointControlServiceSetTargetsResponse& wire) {
    if (wire.result_case() == ::rosa::hardware::grpc::JointControlServiceSetTargetsResponse::kError) {
        auto decoded = decodeJointControlServiceSetTargetsError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<void, ::rosa::Failure<::rosa::hardware::SetJointTargetError, ::rosa::TransportError>>(
            ::tl::unexpected(::std::move(*decoded)));
    }
    return ::tl::expected<void, ::rosa::Failure<::rosa::hardware::SetJointTargetError, ::rosa::TransportError>>();
}

::rosa::hardware::grpc::JointControlServiceSetTargetsResponse encodeJointControlServiceSetTargetsResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::hardware::SetJointTargetError, ::rosa::TransportError>>&
        domain) {
    ::rosa::hardware::grpc::JointControlServiceSetTargetsResponse wire;
    if (domain.has_value()) {
        // A void success sets no arm.
    } else {
        *wire.mutable_error() = encodeJointControlServiceSetTargetsError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::hardware::JointState, TransportFailure> decodeJointState(
    const ::rosa::hardware::grpc::JointState& wire) {
    ::rosa::hardware::JointState decoded;
    if (wire.has_effort()) {
        decoded.effort = wire.effort();
    }
    decoded.jointId = wire.joint_id();
    decoded.position = wire.position();
    if (wire.has_velocity()) {
        decoded.velocity = wire.velocity();
    }
    return decoded;
}

::rosa::hardware::grpc::JointState encodeJointState(const ::rosa::hardware::JointState& domain) {
    ::rosa::hardware::grpc::JointState wire;
    if (domain.effort) {
        wire.set_effort(*domain.effort);
    }
    wire.set_joint_id(domain.jointId);
    wire.set_position(domain.position);
    if (domain.velocity) {
        wire.set_velocity(*domain.velocity);
    }
    return wire;
}

::tl::expected<::rosa::hardware::JointStateGroup, TransportFailure> decodeJointStateGroup(
    const ::rosa::hardware::grpc::JointStateGroup& wire) {
    ::rosa::hardware::JointStateGroup decoded;
    decoded.sequence = wire.sequence();
    {
        ::std::vector<::rosa::hardware::JointState> collected;
        for (const auto& element : wire.states()) {
            auto leaf_value = decodeJointState(element);
            if (!leaf_value) {
                return ::tl::unexpected(
                    decodeAt(leaf_value.error(), "states[" + ::std::to_string(collected.size()) + "]"));
            }
            collected.push_back(::std::move(*leaf_value));
        }
        decoded.states = ::std::move(collected);
    }
    auto timestamp_value = decodeUptime(wire.timestamp());
    if (!timestamp_value) {
        return ::tl::unexpected(decodeAt(timestamp_value.error(), "timestamp"));
    }
    decoded.timestamp = ::std::move(*timestamp_value);
    return decoded;
}

::rosa::hardware::grpc::JointStateGroup encodeJointStateGroup(const ::rosa::hardware::JointStateGroup& domain) {
    ::rosa::hardware::grpc::JointStateGroup wire;
    wire.set_sequence(domain.sequence);
    for (const auto& item : domain.states) {
        *wire.add_states() = encodeJointState(item);
    }
    wire.set_timestamp(encodeUptime(domain.timestamp));
    return wire;
}

::tl::expected<::rosa::hardware::JointStatus, TransportFailure> decodeJointStatus(
    const ::rosa::hardware::grpc::JointStatus& wire) {
    ::rosa::hardware::JointStatus decoded;
    decoded.enabled = wire.enabled();
    decoded.estop = wire.estop();
    decoded.fault = wire.fault();
    decoded.jointId = wire.joint_id();
    decoded.moving = wire.moving();
    return decoded;
}

::rosa::hardware::grpc::JointStatus encodeJointStatus(const ::rosa::hardware::JointStatus& domain) {
    ::rosa::hardware::grpc::JointStatus wire;
    wire.set_enabled(domain.enabled);
    wire.set_estop(domain.estop);
    wire.set_fault(domain.fault);
    wire.set_joint_id(domain.jointId);
    wire.set_moving(domain.moving);
    return wire;
}

::tl::expected<::rosa::hardware::JointStatusGroup, TransportFailure> decodeJointStatusGroup(
    const ::rosa::hardware::grpc::JointStatusGroup& wire) {
    ::rosa::hardware::JointStatusGroup decoded;
    decoded.sequence = wire.sequence();
    {
        ::std::vector<::rosa::hardware::JointStatus> collected;
        for (const auto& element : wire.statuses()) {
            auto leaf_value = decodeJointStatus(element);
            if (!leaf_value) {
                return ::tl::unexpected(
                    decodeAt(leaf_value.error(), "statuses[" + ::std::to_string(collected.size()) + "]"));
            }
            collected.push_back(::std::move(*leaf_value));
        }
        decoded.statuses = ::std::move(collected);
    }
    auto timestamp_value = decodeUptime(wire.timestamp());
    if (!timestamp_value) {
        return ::tl::unexpected(decodeAt(timestamp_value.error(), "timestamp"));
    }
    decoded.timestamp = ::std::move(*timestamp_value);
    return decoded;
}

::rosa::hardware::grpc::JointStatusGroup encodeJointStatusGroup(const ::rosa::hardware::JointStatusGroup& domain) {
    ::rosa::hardware::grpc::JointStatusGroup wire;
    wire.set_sequence(domain.sequence);
    for (const auto& item : domain.statuses) {
        *wire.add_statuses() = encodeJointStatus(item);
    }
    wire.set_timestamp(encodeUptime(domain.timestamp));
    return wire;
}

::tl::expected<::rosa::hardware::JointTarget, TransportFailure> decodeJointTarget(
    const ::rosa::hardware::grpc::JointTarget& wire) {
    ::rosa::hardware::JointTarget decoded;
    if (wire.has_effort()) {
        decoded.effort = wire.effort();
    }
    decoded.jointId = wire.joint_id();
    if (wire.has_position()) {
        decoded.position = wire.position();
    }
    if (wire.has_velocity()) {
        decoded.velocity = wire.velocity();
    }
    return decoded;
}

::rosa::hardware::grpc::JointTarget encodeJointTarget(const ::rosa::hardware::JointTarget& domain) {
    ::rosa::hardware::grpc::JointTarget wire;
    if (domain.effort) {
        wire.set_effort(*domain.effort);
    }
    wire.set_joint_id(domain.jointId);
    if (domain.position) {
        wire.set_position(*domain.position);
    }
    if (domain.velocity) {
        wire.set_velocity(*domain.velocity);
    }
    return wire;
}

::tl::expected<::rosa::hardware::LaserScan, TransportFailure> decodeLaserScan(
    const ::rosa::hardware::grpc::LaserScan& wire) {
    ::rosa::hardware::LaserScan decoded;
    decoded.angleIncrement = wire.angle_increment();
    decoded.angleMax = wire.angle_max();
    decoded.angleMin = wire.angle_min();
    decoded.frameId = wire.frame_id();
    {
        ::std::vector<float> collected;
        for (const auto& element : wire.intensities()) {
            collected.push_back(element);
        }
        decoded.intensities = ::std::move(collected);
    }
    decoded.rangeMax = wire.range_max();
    decoded.rangeMin = wire.range_min();
    {
        ::std::vector<float> collected;
        for (const auto& element : wire.ranges()) {
            collected.push_back(element);
        }
        decoded.ranges = ::std::move(collected);
    }
    decoded.scanTime = wire.scan_time();
    decoded.sensorId = wire.sensor_id();
    decoded.timeIncrement = wire.time_increment();
    decoded.timestamp = ::std::chrono::time_point<::std::chrono::system_clock, ::std::chrono::nanoseconds>(
        ::std::chrono::nanoseconds(wire.timestamp()));
    return decoded;
}

::rosa::hardware::grpc::LaserScan encodeLaserScan(const ::rosa::hardware::LaserScan& domain) {
    ::rosa::hardware::grpc::LaserScan wire;
    wire.set_angle_increment(domain.angleIncrement);
    wire.set_angle_max(domain.angleMax);
    wire.set_angle_min(domain.angleMin);
    wire.set_frame_id(domain.frameId);
    for (const auto& item : domain.intensities) {
        wire.add_intensities(item);
    }
    wire.set_range_max(domain.rangeMax);
    wire.set_range_min(domain.rangeMin);
    for (const auto& item : domain.ranges) {
        wire.add_ranges(item);
    }
    wire.set_scan_time(domain.scanTime);
    wire.set_sensor_id(domain.sensorId);
    wire.set_time_increment(domain.timeIncrement);
    wire.set_timestamp(
        ::std::chrono::duration_cast<::std::chrono::nanoseconds>((domain.timestamp).time_since_epoch()).count());
    return wire;
}

::tl::expected<::rosa::hardware::Lidar2DDeviceInfo, TransportFailure> decodeLidar2DDeviceInfo(
    const ::rosa::hardware::grpc::Lidar2DDeviceInfo& wire) {
    ::rosa::hardware::Lidar2DDeviceInfo decoded;
    decoded.maxFrequency = wire.max_frequency();
    decoded.maxRange = wire.max_range();
    decoded.minFrequency = wire.min_frequency();
    decoded.minRange = wire.min_range();
    if (wire.has_model()) {
        decoded.model = wire.model();
    }
    decoded.sensorId = wire.sensor_id();
    decoded.supportsIntensity = wire.supports_intensity();
    if (wire.has_vendor()) {
        decoded.vendor = wire.vendor();
    }
    return decoded;
}

::rosa::hardware::grpc::Lidar2DDeviceInfo encodeLidar2DDeviceInfo(const ::rosa::hardware::Lidar2DDeviceInfo& domain) {
    ::rosa::hardware::grpc::Lidar2DDeviceInfo wire;
    wire.set_max_frequency(domain.maxFrequency);
    wire.set_max_range(domain.maxRange);
    wire.set_min_frequency(domain.minFrequency);
    wire.set_min_range(domain.minRange);
    if (domain.model) {
        wire.set_model(*domain.model);
    }
    wire.set_sensor_id(domain.sensorId);
    wire.set_supports_intensity(domain.supportsIntensity);
    if (domain.vendor) {
        wire.set_vendor(*domain.vendor);
    }
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::TransportError>, TransportFailure> decodeLidar2DSensorServiceGetDeviceInfoError(
    const ::rosa::hardware::grpc::Lidar2DSensorServiceGetDeviceInfoError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::hardware::grpc::Lidar2DSensorServiceGetDeviceInfoError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::hardware::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::TransportError>(::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::hardware::grpc::Lidar2DSensorServiceGetDeviceInfoError encodeLidar2DSensorServiceGetDeviceInfoError(
    const ::rosa::Failure<::rosa::TransportError>& domain) {
    ::rosa::hardware::grpc::Lidar2DSensorServiceGetDeviceInfoError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<Lidar2DSensorServiceGetDeviceInfoRequestArguments, TransportFailure>
decodeLidar2DSensorServiceGetDeviceInfoRequest(
    const ::rosa::hardware::grpc::Lidar2DSensorServiceGetDeviceInfoRequest& wire) {
    Lidar2DSensorServiceGetDeviceInfoRequestArguments decoded;
    decoded.sensorId = wire.sensor_id();
    return decoded;
}

::rosa::hardware::grpc::Lidar2DSensorServiceGetDeviceInfoRequest encodeLidar2DSensorServiceGetDeviceInfoRequest(
    const Lidar2DSensorServiceGetDeviceInfoRequestArguments& domain) {
    ::rosa::hardware::grpc::Lidar2DSensorServiceGetDeviceInfoRequest wire;
    wire.set_sensor_id(domain.sensorId);
    return wire;
}

::tl::expected<
    ::tl::expected<::tl::optional<::rosa::hardware::Lidar2DDeviceInfo>, ::rosa::Failure<::rosa::TransportError>>,
    TransportFailure>
decodeLidar2DSensorServiceGetDeviceInfoResponse(
    const ::rosa::hardware::grpc::Lidar2DSensorServiceGetDeviceInfoResponse& wire) {
    if (wire.result_case() == ::rosa::hardware::grpc::Lidar2DSensorServiceGetDeviceInfoResponse::kError) {
        auto decoded = decodeLidar2DSensorServiceGetDeviceInfoError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<::tl::optional<::rosa::hardware::Lidar2DDeviceInfo>,
                              ::rosa::Failure<::rosa::TransportError>>(::tl::unexpected(::std::move(*decoded)));
    }
    ::tl::optional<::rosa::hardware::Lidar2DDeviceInfo> decoded;
    if (wire.has_ok()) {
        auto ok_value = decodeLidar2DDeviceInfo(wire.ok());
        if (!ok_value) {
            return ::tl::unexpected(decodeAt(ok_value.error(), "ok"));
        }
        decoded = ::std::move(*ok_value);
    }
    return ::tl::expected<::tl::optional<::rosa::hardware::Lidar2DDeviceInfo>, ::rosa::Failure<::rosa::TransportError>>(
        ::std::move(decoded));
}

::rosa::hardware::grpc::Lidar2DSensorServiceGetDeviceInfoResponse encodeLidar2DSensorServiceGetDeviceInfoResponse(
    const ::tl::expected<::tl::optional<::rosa::hardware::Lidar2DDeviceInfo>, ::rosa::Failure<::rosa::TransportError>>&
        domain) {
    ::rosa::hardware::grpc::Lidar2DSensorServiceGetDeviceInfoResponse wire;
    if (domain.has_value()) {
        if (domain.value()) {
            *wire.mutable_ok() = encodeLidar2DDeviceInfo(*domain.value());
        }
    } else {
        *wire.mutable_error() = encodeLidar2DSensorServiceGetDeviceInfoError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::TransportError>, TransportFailure> decodeLidar2DSensorServiceGetLatestScanError(
    const ::rosa::hardware::grpc::Lidar2DSensorServiceGetLatestScanError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::hardware::grpc::Lidar2DSensorServiceGetLatestScanError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::hardware::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::TransportError>(::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::hardware::grpc::Lidar2DSensorServiceGetLatestScanError encodeLidar2DSensorServiceGetLatestScanError(
    const ::rosa::Failure<::rosa::TransportError>& domain) {
    ::rosa::hardware::grpc::Lidar2DSensorServiceGetLatestScanError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<Lidar2DSensorServiceGetLatestScanRequestArguments, TransportFailure>
decodeLidar2DSensorServiceGetLatestScanRequest(
    const ::rosa::hardware::grpc::Lidar2DSensorServiceGetLatestScanRequest& wire) {
    Lidar2DSensorServiceGetLatestScanRequestArguments decoded;
    decoded.sensorId = wire.sensor_id();
    return decoded;
}

::rosa::hardware::grpc::Lidar2DSensorServiceGetLatestScanRequest encodeLidar2DSensorServiceGetLatestScanRequest(
    const Lidar2DSensorServiceGetLatestScanRequestArguments& domain) {
    ::rosa::hardware::grpc::Lidar2DSensorServiceGetLatestScanRequest wire;
    wire.set_sensor_id(domain.sensorId);
    return wire;
}

::tl::expected<::tl::expected<::tl::optional<::rosa::hardware::LaserScan>, ::rosa::Failure<::rosa::TransportError>>,
               TransportFailure>
decodeLidar2DSensorServiceGetLatestScanResponse(
    const ::rosa::hardware::grpc::Lidar2DSensorServiceGetLatestScanResponse& wire) {
    if (wire.result_case() == ::rosa::hardware::grpc::Lidar2DSensorServiceGetLatestScanResponse::kError) {
        auto decoded = decodeLidar2DSensorServiceGetLatestScanError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<::tl::optional<::rosa::hardware::LaserScan>, ::rosa::Failure<::rosa::TransportError>>(
            ::tl::unexpected(::std::move(*decoded)));
    }
    ::tl::optional<::rosa::hardware::LaserScan> decoded;
    if (wire.has_ok()) {
        auto ok_value = decodeLaserScan(wire.ok());
        if (!ok_value) {
            return ::tl::unexpected(decodeAt(ok_value.error(), "ok"));
        }
        decoded = ::std::move(*ok_value);
    }
    return ::tl::expected<::tl::optional<::rosa::hardware::LaserScan>, ::rosa::Failure<::rosa::TransportError>>(
        ::std::move(decoded));
}

::rosa::hardware::grpc::Lidar2DSensorServiceGetLatestScanResponse encodeLidar2DSensorServiceGetLatestScanResponse(
    const ::tl::expected<::tl::optional<::rosa::hardware::LaserScan>, ::rosa::Failure<::rosa::TransportError>>&
        domain) {
    ::rosa::hardware::grpc::Lidar2DSensorServiceGetLatestScanResponse wire;
    if (domain.has_value()) {
        if (domain.value()) {
            *wire.mutable_ok() = encodeLaserScan(*domain.value());
        }
    } else {
        *wire.mutable_error() = encodeLidar2DSensorServiceGetLatestScanError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::TransportError>, TransportFailure> decodeLidar2DSensorServiceListSensorIdsError(
    const ::rosa::hardware::grpc::Lidar2DSensorServiceListSensorIdsError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::hardware::grpc::Lidar2DSensorServiceListSensorIdsError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::hardware::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::TransportError>(::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::hardware::grpc::Lidar2DSensorServiceListSensorIdsError encodeLidar2DSensorServiceListSensorIdsError(
    const ::rosa::Failure<::rosa::TransportError>& domain) {
    ::rosa::hardware::grpc::Lidar2DSensorServiceListSensorIdsError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<Lidar2DSensorServiceListSensorIdsRequestArguments, TransportFailure>
decodeLidar2DSensorServiceListSensorIdsRequest(
    const ::rosa::hardware::grpc::Lidar2DSensorServiceListSensorIdsRequest&) {
    Lidar2DSensorServiceListSensorIdsRequestArguments decoded;
    return decoded;
}

::rosa::hardware::grpc::Lidar2DSensorServiceListSensorIdsRequest encodeLidar2DSensorServiceListSensorIdsRequest(
    const Lidar2DSensorServiceListSensorIdsRequestArguments&) {
    ::rosa::hardware::grpc::Lidar2DSensorServiceListSensorIdsRequest wire;
    return wire;
}

::tl::expected<::tl::expected<::std::vector<::std::string>, ::rosa::Failure<::rosa::TransportError>>, TransportFailure>
decodeLidar2DSensorServiceListSensorIdsResponse(
    const ::rosa::hardware::grpc::Lidar2DSensorServiceListSensorIdsResponse& wire) {
    if (wire.result_case() == ::rosa::hardware::grpc::Lidar2DSensorServiceListSensorIdsResponse::kError) {
        auto decoded = decodeLidar2DSensorServiceListSensorIdsError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<::std::vector<::std::string>, ::rosa::Failure<::rosa::TransportError>>(
            ::tl::unexpected(::std::move(*decoded)));
    }
    ::std::vector<::std::string> decoded;
    if (!wire.has_ok()) {
        return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field ok"));
    }
    {
        ::std::vector<::std::string> collected;
        for (const auto& element : wire.ok().value()) {
            collected.push_back(element);
        }
        decoded = ::std::move(collected);
    }
    return ::tl::expected<::std::vector<::std::string>, ::rosa::Failure<::rosa::TransportError>>(::std::move(decoded));
}

::rosa::hardware::grpc::Lidar2DSensorServiceListSensorIdsResponse encodeLidar2DSensorServiceListSensorIdsResponse(
    const ::tl::expected<::std::vector<::std::string>, ::rosa::Failure<::rosa::TransportError>>& domain) {
    ::rosa::hardware::grpc::Lidar2DSensorServiceListSensorIdsResponse wire;
    if (domain.has_value()) {
        wire.mutable_ok();
        for (const auto& item : domain.value()) {
            (*wire.mutable_ok()).add_value(item);
        }
    } else {
        *wire.mutable_error() = encodeLidar2DSensorServiceListSensorIdsError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::TransportError>, TransportFailure> decodeLidar2DSensorServiceListSensorsError(
    const ::rosa::hardware::grpc::Lidar2DSensorServiceListSensorsError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::hardware::grpc::Lidar2DSensorServiceListSensorsError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::hardware::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::TransportError>(::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::hardware::grpc::Lidar2DSensorServiceListSensorsError encodeLidar2DSensorServiceListSensorsError(
    const ::rosa::Failure<::rosa::TransportError>& domain) {
    ::rosa::hardware::grpc::Lidar2DSensorServiceListSensorsError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<Lidar2DSensorServiceListSensorsRequestArguments, TransportFailure>
decodeLidar2DSensorServiceListSensorsRequest(const ::rosa::hardware::grpc::Lidar2DSensorServiceListSensorsRequest&) {
    Lidar2DSensorServiceListSensorsRequestArguments decoded;
    return decoded;
}

::rosa::hardware::grpc::Lidar2DSensorServiceListSensorsRequest encodeLidar2DSensorServiceListSensorsRequest(
    const Lidar2DSensorServiceListSensorsRequestArguments&) {
    ::rosa::hardware::grpc::Lidar2DSensorServiceListSensorsRequest wire;
    return wire;
}

::tl::expected<
    ::tl::expected<::std::vector<::rosa::hardware::Lidar2DDeviceInfo>, ::rosa::Failure<::rosa::TransportError>>,
    TransportFailure>
decodeLidar2DSensorServiceListSensorsResponse(
    const ::rosa::hardware::grpc::Lidar2DSensorServiceListSensorsResponse& wire) {
    if (wire.result_case() == ::rosa::hardware::grpc::Lidar2DSensorServiceListSensorsResponse::kError) {
        auto decoded = decodeLidar2DSensorServiceListSensorsError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<::std::vector<::rosa::hardware::Lidar2DDeviceInfo>,
                              ::rosa::Failure<::rosa::TransportError>>(::tl::unexpected(::std::move(*decoded)));
    }
    ::std::vector<::rosa::hardware::Lidar2DDeviceInfo> decoded;
    if (!wire.has_ok()) {
        return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field ok"));
    }
    {
        ::std::vector<::rosa::hardware::Lidar2DDeviceInfo> collected;
        for (const auto& element : wire.ok().value()) {
            auto leaf_value = decodeLidar2DDeviceInfo(element);
            if (!leaf_value) {
                return ::tl::unexpected(
                    decodeAt(leaf_value.error(), "value[" + ::std::to_string(collected.size()) + "]"));
            }
            collected.push_back(::std::move(*leaf_value));
        }
        decoded = ::std::move(collected);
    }
    return ::tl::expected<::std::vector<::rosa::hardware::Lidar2DDeviceInfo>, ::rosa::Failure<::rosa::TransportError>>(
        ::std::move(decoded));
}

::rosa::hardware::grpc::Lidar2DSensorServiceListSensorsResponse encodeLidar2DSensorServiceListSensorsResponse(
    const ::tl::expected<::std::vector<::rosa::hardware::Lidar2DDeviceInfo>, ::rosa::Failure<::rosa::TransportError>>&
        domain) {
    ::rosa::hardware::grpc::Lidar2DSensorServiceListSensorsResponse wire;
    if (domain.has_value()) {
        wire.mutable_ok();
        for (const auto& item : domain.value()) {
            *(*wire.mutable_ok()).add_value() = encodeLidar2DDeviceInfo(item);
        }
    } else {
        *wire.mutable_error() = encodeLidar2DSensorServiceListSensorsError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::Issue<::rosa::TransportError>, TransportFailure> decodeLidar2DSensorServiceObserveStatusIssue(
    const ::rosa::hardware::grpc::Lidar2DSensorServiceObserveStatusIssue& wire) {
    switch (wire.reason_case()) {
    case ::rosa::hardware::grpc::Lidar2DSensorServiceObserveStatusIssue::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::hardware::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Issue<::rosa::TransportError>(::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::hardware::grpc::Lidar2DSensorServiceObserveStatusIssue encodeLidar2DSensorServiceObserveStatusIssue(
    const ::rosa::Issue<::rosa::TransportError>& domain) {
    ::rosa::hardware::grpc::Lidar2DSensorServiceObserveStatusIssue wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<::rosa::StateSnapshot<::rosa::hardware::Lidar2DStatus, ::rosa::Issue<::rosa::TransportError>>,
               TransportFailure>
decodeLidar2DSensorServiceObserveStatusNotification(
    const ::rosa::hardware::grpc::Lidar2DSensorServiceObserveStatusNotification& wire) {
    if (wire.snapshot_case() == ::rosa::hardware::grpc::Lidar2DSensorServiceObserveStatusNotification::kCurrent) {
        ::rosa::hardware::Lidar2DStatus decoded;
        if (!wire.has_current()) {
            return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field current"));
        }
        auto current_value = decodeLidar2DStatus(wire.current());
        if (!current_value) {
            return ::tl::unexpected(decodeAt(current_value.error(), "current"));
        }
        decoded = ::std::move(*current_value);
        return ::rosa::StateSnapshot<::rosa::hardware::Lidar2DStatus, ::rosa::Issue<::rosa::TransportError>>::current(
            ::std::move(decoded));
    }
    if (wire.snapshot_case() == ::rosa::hardware::grpc::Lidar2DSensorServiceObserveStatusNotification::kStale) {
        const ::rosa::hardware::grpc::Lidar2DSensorServiceObserveStatusNotificationStale& snapshot = wire.stale();
        auto stale_issue = decodeLidar2DSensorServiceObserveStatusIssue(snapshot.issue());
        if (!stale_issue) {
            return ::tl::unexpected(stale_issue.error());
        }
        if (snapshot.has_last()) {
            ::rosa::hardware::Lidar2DStatus stale_last;
            if (!snapshot.has_last()) {
                return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field last"));
            }
            auto last_value = decodeLidar2DStatus(snapshot.last());
            if (!last_value) {
                return ::tl::unexpected(decodeAt(last_value.error(), "last"));
            }
            stale_last = ::std::move(*last_value);
            return ::rosa::StateSnapshot<::rosa::hardware::Lidar2DStatus, ::rosa::Issue<::rosa::TransportError>>::stale(
                ::std::move(stale_last), ::std::move(*stale_issue));
        }
        return ::rosa::StateSnapshot<::rosa::hardware::Lidar2DStatus,
                                     ::rosa::Issue<::rosa::TransportError>>::unavailable(::std::move(*stale_issue));
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing snapshot"));
}

::rosa::hardware::grpc::Lidar2DSensorServiceObserveStatusNotification
encodeLidar2DSensorServiceObserveStatusNotificationCurrent(const ::rosa::hardware::Lidar2DStatus& domain) {
    ::rosa::hardware::grpc::Lidar2DSensorServiceObserveStatusNotification wire;
    *wire.mutable_current() = encodeLidar2DStatus(domain);
    return wire;
}

::rosa::hardware::grpc::Lidar2DSensorServiceObserveStatusNotification
encodeLidar2DSensorServiceObserveStatusNotificationStale(const ::rosa::hardware::Lidar2DStatus& last,
                                                         const ::rosa::Issue<::rosa::TransportError>& issue) {
    ::rosa::hardware::grpc::Lidar2DSensorServiceObserveStatusNotification wire;
    auto& snapshot = *wire.mutable_stale();
    *snapshot.mutable_last() = encodeLidar2DStatus(last);
    *snapshot.mutable_issue() = encodeLidar2DSensorServiceObserveStatusIssue(issue);
    return wire;
}

::rosa::hardware::grpc::Lidar2DSensorServiceObserveStatusNotification
encodeLidar2DSensorServiceObserveStatusNotificationUnavailable(const ::rosa::Issue<::rosa::TransportError>& issue) {
    ::rosa::hardware::grpc::Lidar2DSensorServiceObserveStatusNotification wire;
    auto& snapshot = *wire.mutable_stale();
    *snapshot.mutable_issue() = encodeLidar2DSensorServiceObserveStatusIssue(issue);
    return wire;
}

::tl::expected<Lidar2DSensorServiceObserveStatusRequestArguments, TransportFailure>
decodeLidar2DSensorServiceObserveStatusRequest(
    const ::rosa::hardware::grpc::Lidar2DSensorServiceObserveStatusRequest& wire) {
    Lidar2DSensorServiceObserveStatusRequestArguments decoded;
    decoded.sensorId = wire.sensor_id();
    return decoded;
}

::rosa::hardware::grpc::Lidar2DSensorServiceObserveStatusRequest encodeLidar2DSensorServiceObserveStatusRequest(
    const Lidar2DSensorServiceObserveStatusRequestArguments& domain) {
    ::rosa::hardware::grpc::Lidar2DSensorServiceObserveStatusRequest wire;
    wire.set_sensor_id(domain.sensorId);
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::hardware::ScanFrequencyError, ::rosa::TransportError>, TransportFailure>
decodeLidar2DSensorServiceSetScanFrequencyError(
    const ::rosa::hardware::grpc::Lidar2DSensorServiceSetScanFrequencyError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::hardware::grpc::Lidar2DSensorServiceSetScanFrequencyError::kScanFrequencyError: {
        auto reason = decodeScanFrequencyError(
            static_cast<::rosa::hardware::grpc::ScanFrequencyError>(wire.scan_frequency_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::hardware::ScanFrequencyError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    case ::rosa::hardware::grpc::Lidar2DSensorServiceSetScanFrequencyError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::hardware::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::hardware::ScanFrequencyError, ::rosa::TransportError>(
            ::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::hardware::grpc::Lidar2DSensorServiceSetScanFrequencyError encodeLidar2DSensorServiceSetScanFrequencyError(
    const ::rosa::Failure<::rosa::hardware::ScanFrequencyError, ::rosa::TransportError>& domain) {
    ::rosa::hardware::grpc::Lidar2DSensorServiceSetScanFrequencyError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::hardware::ScanFrequencyError>()) {
        wire.set_scan_frequency_error(encodeScanFrequencyError(*domain.getIf<::rosa::hardware::ScanFrequencyError>()));
    }
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<Lidar2DSensorServiceSetScanFrequencyRequestArguments, TransportFailure>
decodeLidar2DSensorServiceSetScanFrequencyRequest(
    const ::rosa::hardware::grpc::Lidar2DSensorServiceSetScanFrequencyRequest& wire) {
    Lidar2DSensorServiceSetScanFrequencyRequestArguments decoded;
    decoded.frequencyHz = wire.frequency_hz();
    decoded.sensorId = wire.sensor_id();
    return decoded;
}

::rosa::hardware::grpc::Lidar2DSensorServiceSetScanFrequencyRequest encodeLidar2DSensorServiceSetScanFrequencyRequest(
    const Lidar2DSensorServiceSetScanFrequencyRequestArguments& domain) {
    ::rosa::hardware::grpc::Lidar2DSensorServiceSetScanFrequencyRequest wire;
    wire.set_frequency_hz(domain.frequencyHz);
    wire.set_sensor_id(domain.sensorId);
    return wire;
}

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::hardware::ScanFrequencyError, ::rosa::TransportError>>,
               TransportFailure>
decodeLidar2DSensorServiceSetScanFrequencyResponse(
    const ::rosa::hardware::grpc::Lidar2DSensorServiceSetScanFrequencyResponse& wire) {
    if (wire.result_case() == ::rosa::hardware::grpc::Lidar2DSensorServiceSetScanFrequencyResponse::kError) {
        auto decoded = decodeLidar2DSensorServiceSetScanFrequencyError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<void, ::rosa::Failure<::rosa::hardware::ScanFrequencyError, ::rosa::TransportError>>(
            ::tl::unexpected(::std::move(*decoded)));
    }
    return ::tl::expected<void, ::rosa::Failure<::rosa::hardware::ScanFrequencyError, ::rosa::TransportError>>();
}

::rosa::hardware::grpc::Lidar2DSensorServiceSetScanFrequencyResponse encodeLidar2DSensorServiceSetScanFrequencyResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::hardware::ScanFrequencyError, ::rosa::TransportError>>& domain) {
    ::rosa::hardware::grpc::Lidar2DSensorServiceSetScanFrequencyResponse wire;
    if (domain.has_value()) {
        // A void success sets no arm.
    } else {
        *wire.mutable_error() = encodeLidar2DSensorServiceSetScanFrequencyError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::hardware::ScanControlError, ::rosa::TransportError>, TransportFailure>
decodeLidar2DSensorServiceStartScanningError(
    const ::rosa::hardware::grpc::Lidar2DSensorServiceStartScanningError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::hardware::grpc::Lidar2DSensorServiceStartScanningError::kScanControlError: {
        auto reason =
            decodeScanControlError(static_cast<::rosa::hardware::grpc::ScanControlError>(wire.scan_control_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::hardware::ScanControlError, ::rosa::TransportError>(::std::move(*reason),
                                                                                           wire.code(), wire.message());
    }
    case ::rosa::hardware::grpc::Lidar2DSensorServiceStartScanningError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::hardware::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::hardware::ScanControlError, ::rosa::TransportError>(::std::move(*reason),
                                                                                           wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::hardware::grpc::Lidar2DSensorServiceStartScanningError encodeLidar2DSensorServiceStartScanningError(
    const ::rosa::Failure<::rosa::hardware::ScanControlError, ::rosa::TransportError>& domain) {
    ::rosa::hardware::grpc::Lidar2DSensorServiceStartScanningError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::hardware::ScanControlError>()) {
        wire.set_scan_control_error(encodeScanControlError(*domain.getIf<::rosa::hardware::ScanControlError>()));
    }
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<Lidar2DSensorServiceStartScanningRequestArguments, TransportFailure>
decodeLidar2DSensorServiceStartScanningRequest(
    const ::rosa::hardware::grpc::Lidar2DSensorServiceStartScanningRequest& wire) {
    Lidar2DSensorServiceStartScanningRequestArguments decoded;
    decoded.sensorId = wire.sensor_id();
    return decoded;
}

::rosa::hardware::grpc::Lidar2DSensorServiceStartScanningRequest encodeLidar2DSensorServiceStartScanningRequest(
    const Lidar2DSensorServiceStartScanningRequestArguments& domain) {
    ::rosa::hardware::grpc::Lidar2DSensorServiceStartScanningRequest wire;
    wire.set_sensor_id(domain.sensorId);
    return wire;
}

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::hardware::ScanControlError, ::rosa::TransportError>>,
               TransportFailure>
decodeLidar2DSensorServiceStartScanningResponse(
    const ::rosa::hardware::grpc::Lidar2DSensorServiceStartScanningResponse& wire) {
    if (wire.result_case() == ::rosa::hardware::grpc::Lidar2DSensorServiceStartScanningResponse::kError) {
        auto decoded = decodeLidar2DSensorServiceStartScanningError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<void, ::rosa::Failure<::rosa::hardware::ScanControlError, ::rosa::TransportError>>(
            ::tl::unexpected(::std::move(*decoded)));
    }
    return ::tl::expected<void, ::rosa::Failure<::rosa::hardware::ScanControlError, ::rosa::TransportError>>();
}

::rosa::hardware::grpc::Lidar2DSensorServiceStartScanningResponse encodeLidar2DSensorServiceStartScanningResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::hardware::ScanControlError, ::rosa::TransportError>>& domain) {
    ::rosa::hardware::grpc::Lidar2DSensorServiceStartScanningResponse wire;
    if (domain.has_value()) {
        // A void success sets no arm.
    } else {
        *wire.mutable_error() = encodeLidar2DSensorServiceStartScanningError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::Failure<::rosa::TransportError>, TransportFailure> decodeLidar2DSensorServiceStopScanningError(
    const ::rosa::hardware::grpc::Lidar2DSensorServiceStopScanningError& wire) {
    switch (wire.reason_case()) {
    case ::rosa::hardware::grpc::Lidar2DSensorServiceStopScanningError::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::hardware::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Failure<::rosa::TransportError>(::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::hardware::grpc::Lidar2DSensorServiceStopScanningError encodeLidar2DSensorServiceStopScanningError(
    const ::rosa::Failure<::rosa::TransportError>& domain) {
    ::rosa::hardware::grpc::Lidar2DSensorServiceStopScanningError wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

::tl::expected<Lidar2DSensorServiceStopScanningRequestArguments, TransportFailure>
decodeLidar2DSensorServiceStopScanningRequest(
    const ::rosa::hardware::grpc::Lidar2DSensorServiceStopScanningRequest& wire) {
    Lidar2DSensorServiceStopScanningRequestArguments decoded;
    decoded.sensorId = wire.sensor_id();
    return decoded;
}

::rosa::hardware::grpc::Lidar2DSensorServiceStopScanningRequest encodeLidar2DSensorServiceStopScanningRequest(
    const Lidar2DSensorServiceStopScanningRequestArguments& domain) {
    ::rosa::hardware::grpc::Lidar2DSensorServiceStopScanningRequest wire;
    wire.set_sensor_id(domain.sensorId);
    return wire;
}

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>, TransportFailure>
decodeLidar2DSensorServiceStopScanningResponse(
    const ::rosa::hardware::grpc::Lidar2DSensorServiceStopScanningResponse& wire) {
    if (wire.result_case() == ::rosa::hardware::grpc::Lidar2DSensorServiceStopScanningResponse::kError) {
        auto decoded = decodeLidar2DSensorServiceStopScanningError(wire.error());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>(::tl::unexpected(::std::move(*decoded)));
    }
    return ::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>();
}

::rosa::hardware::grpc::Lidar2DSensorServiceStopScanningResponse encodeLidar2DSensorServiceStopScanningResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>& domain) {
    ::rosa::hardware::grpc::Lidar2DSensorServiceStopScanningResponse wire;
    if (domain.has_value()) {
        // A void success sets no arm.
    } else {
        *wire.mutable_error() = encodeLidar2DSensorServiceStopScanningError(domain.error());
    }
    return wire;
}

::tl::expected<::rosa::Issue<::rosa::TransportError>, TransportFailure> decodeLidar2DSensorServiceSubscribeScansIssue(
    const ::rosa::hardware::grpc::Lidar2DSensorServiceSubscribeScansIssue& wire) {
    switch (wire.reason_case()) {
    case ::rosa::hardware::grpc::Lidar2DSensorServiceSubscribeScansIssue::kTransportError: {
        auto reason = decodeTransportError(static_cast<::rosa::hardware::grpc::TransportError>(wire.transport_error()));
        if (!reason) {
            return ::tl::unexpected(reason.error());
        }
        return ::rosa::Issue<::rosa::TransportError>(::std::move(*reason), wire.code(), wire.message());
    }
    default:
        break;
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, wire.code(), wire.message()));
}

::rosa::hardware::grpc::Lidar2DSensorServiceSubscribeScansIssue encodeLidar2DSensorServiceSubscribeScansIssue(
    const ::rosa::Issue<::rosa::TransportError>& domain) {
    ::rosa::hardware::grpc::Lidar2DSensorServiceSubscribeScansIssue wire;
    wire.set_code(domain.code());
    wire.set_message(domain.message());
    if (domain.holds<::rosa::TransportError>()) {
        wire.set_transport_error(encodeTransportError(*domain.getIf<::rosa::TransportError>()));
    }
    return wire;
}

bool is_Lidar2DSensorServiceSubscribeScansNotification_gap(
    const ::rosa::hardware::grpc::Lidar2DSensorServiceSubscribeScansNotification& wire) {
    return wire.notification_case() ==
           ::rosa::hardware::grpc::Lidar2DSensorServiceSubscribeScansNotification::kDiscontinuity;
}

::tl::expected<::tl::expected<::rosa::hardware::LaserScan, ::rosa::Issue<::rosa::TransportError>>, TransportFailure>
decodeLidar2DSensorServiceSubscribeScansNotification(
    const ::rosa::hardware::grpc::Lidar2DSensorServiceSubscribeScansNotification& wire) {
    if (wire.notification_case() == ::rosa::hardware::grpc::Lidar2DSensorServiceSubscribeScansNotification::kEvent) {
        ::rosa::hardware::LaserScan decoded;
        if (!wire.has_event()) {
            return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field event"));
        }
        auto event_value = decodeLaserScan(wire.event());
        if (!event_value) {
            return ::tl::unexpected(decodeAt(event_value.error(), "event"));
        }
        decoded = ::std::move(*event_value);
        return ::tl::expected<::rosa::hardware::LaserScan, ::rosa::Issue<::rosa::TransportError>>(::std::move(decoded));
    }
    if (wire.notification_case() == ::rosa::hardware::grpc::Lidar2DSensorServiceSubscribeScansNotification::kIssue) {
        auto decoded = decodeLidar2DSensorServiceSubscribeScansIssue(wire.issue());
        if (!decoded) {
            return ::tl::unexpected(decoded.error());
        }
        return ::tl::expected<::rosa::hardware::LaserScan, ::rosa::Issue<::rosa::TransportError>>(
            ::tl::unexpected(::std::move(*decoded)));
    }
    return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing notification"));
}

::rosa::hardware::grpc::Lidar2DSensorServiceSubscribeScansNotification
encodeLidar2DSensorServiceSubscribeScansNotificationEvent(const ::rosa::hardware::LaserScan& domain) {
    ::rosa::hardware::grpc::Lidar2DSensorServiceSubscribeScansNotification wire;
    *wire.mutable_event() = encodeLaserScan(domain);
    return wire;
}

::rosa::hardware::grpc::Lidar2DSensorServiceSubscribeScansNotification
encodeLidar2DSensorServiceSubscribeScansNotificationDiscontinuity() {
    ::rosa::hardware::grpc::Lidar2DSensorServiceSubscribeScansNotification wire;
    wire.mutable_discontinuity();
    return wire;
}

::rosa::hardware::grpc::Lidar2DSensorServiceSubscribeScansNotification
encodeLidar2DSensorServiceSubscribeScansNotificationIssue(const ::rosa::Issue<::rosa::TransportError>& domain) {
    ::rosa::hardware::grpc::Lidar2DSensorServiceSubscribeScansNotification wire;
    *wire.mutable_issue() = encodeLidar2DSensorServiceSubscribeScansIssue(domain);
    return wire;
}

::tl::expected<Lidar2DSensorServiceSubscribeScansRequestArguments, TransportFailure>
decodeLidar2DSensorServiceSubscribeScansRequest(
    const ::rosa::hardware::grpc::Lidar2DSensorServiceSubscribeScansRequest& wire) {
    Lidar2DSensorServiceSubscribeScansRequestArguments decoded;
    decoded.sensorId = wire.sensor_id();
    return decoded;
}

::rosa::hardware::grpc::Lidar2DSensorServiceSubscribeScansRequest encodeLidar2DSensorServiceSubscribeScansRequest(
    const Lidar2DSensorServiceSubscribeScansRequestArguments& domain) {
    ::rosa::hardware::grpc::Lidar2DSensorServiceSubscribeScansRequest wire;
    wire.set_sensor_id(domain.sensorId);
    return wire;
}

::tl::expected<::rosa::hardware::Lidar2DStatus, TransportFailure> decodeLidar2DStatus(
    const ::rosa::hardware::grpc::Lidar2DStatus& wire) {
    ::rosa::hardware::Lidar2DStatus decoded;
    decoded.currentFrequency = wire.current_frequency();
    if (wire.has_motor_rpm()) {
        decoded.motorRpm = wire.motor_rpm();
    }
    decoded.sensorId = wire.sensor_id();
    auto state_value = decodeLidar2DState(static_cast<::rosa::hardware::grpc::Lidar2DState>(wire.state()));
    if (!state_value) {
        return ::tl::unexpected(decodeAt(state_value.error(), "state"));
    }
    decoded.state = ::std::move(*state_value);
    decoded.timestamp = ::std::chrono::time_point<::std::chrono::system_clock, ::std::chrono::nanoseconds>(
        ::std::chrono::nanoseconds(wire.timestamp()));
    return decoded;
}

::rosa::hardware::grpc::Lidar2DStatus encodeLidar2DStatus(const ::rosa::hardware::Lidar2DStatus& domain) {
    ::rosa::hardware::grpc::Lidar2DStatus wire;
    wire.set_current_frequency(domain.currentFrequency);
    if (domain.motorRpm) {
        wire.set_motor_rpm(*domain.motorRpm);
    }
    wire.set_sensor_id(domain.sensorId);
    wire.set_state(encodeLidar2DState(domain.state));
    wire.set_timestamp(
        ::std::chrono::duration_cast<::std::chrono::nanoseconds>((domain.timestamp).time_since_epoch()).count());
    return wire;
}

::tl::expected<::rosa::hardware::Odometry, TransportFailure> decodeOdometry(
    const ::rosa::hardware::grpc::Odometry& wire) {
    ::rosa::hardware::Odometry decoded;
    decoded.childFrameId = wire.child_frame_id();
    decoded.frameId = wire.frame_id();
    if (!wire.has_pose()) {
        return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field pose"));
    }
    auto pose_value = ::rosa::geometry::detail::decodePoseWithCovariance(wire.pose());
    if (!pose_value) {
        return ::tl::unexpected(decodeAt(pose_value.error(), "pose"));
    }
    decoded.pose = ::std::move(*pose_value);
    decoded.timestamp = ::std::chrono::time_point<::std::chrono::system_clock, ::std::chrono::nanoseconds>(
        ::std::chrono::nanoseconds(wire.timestamp()));
    if (!wire.has_twist()) {
        return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "missing field twist"));
    }
    auto twist_value = ::rosa::geometry::detail::decodeTwistWithCovariance(wire.twist());
    if (!twist_value) {
        return ::tl::unexpected(decodeAt(twist_value.error(), "twist"));
    }
    decoded.twist = ::std::move(*twist_value);
    return decoded;
}

::rosa::hardware::grpc::Odometry encodeOdometry(const ::rosa::hardware::Odometry& domain) {
    ::rosa::hardware::grpc::Odometry wire;
    wire.set_child_frame_id(domain.childFrameId);
    wire.set_frame_id(domain.frameId);
    *wire.mutable_pose() = ::rosa::geometry::detail::encodePoseWithCovariance(domain.pose);
    wire.set_timestamp(
        ::std::chrono::duration_cast<::std::chrono::nanoseconds>((domain.timestamp).time_since_epoch()).count());
    *wire.mutable_twist() = ::rosa::geometry::detail::encodeTwistWithCovariance(domain.twist);
    return wire;
}

::tl::expected<::rosa::hardware::RegionOfInterest, TransportFailure> decodeRegionOfInterest(
    const ::rosa::hardware::grpc::RegionOfInterest& wire) {
    ::rosa::hardware::RegionOfInterest decoded;
    decoded.doRectify = wire.do_rectify();
    decoded.height = wire.height();
    decoded.width = wire.width();
    decoded.xOffset = wire.x_offset();
    decoded.yOffset = wire.y_offset();
    return decoded;
}

::rosa::hardware::grpc::RegionOfInterest encodeRegionOfInterest(const ::rosa::hardware::RegionOfInterest& domain) {
    ::rosa::hardware::grpc::RegionOfInterest wire;
    wire.set_do_rectify(domain.doRectify);
    wire.set_height(domain.height);
    wire.set_width(domain.width);
    wire.set_x_offset(domain.xOffset);
    wire.set_y_offset(domain.yOffset);
    return wire;
}

::tl::expected<::rosa::hardware::StreamDescriptor, TransportFailure> decodeStreamDescriptor(
    const ::rosa::hardware::grpc::StreamDescriptor& wire) {
    ::rosa::hardware::StreamDescriptor decoded;
    decoded.streamId = wire.stream_id();
    auto type_value = decodeStreamType(static_cast<::rosa::hardware::grpc::StreamType>(wire.type()));
    if (!type_value) {
        return ::tl::unexpected(decodeAt(type_value.error(), "type"));
    }
    decoded.type = ::std::move(*type_value);
    auto viewpoint_value = decodeViewpoint(static_cast<::rosa::hardware::grpc::Viewpoint>(wire.viewpoint()));
    if (!viewpoint_value) {
        return ::tl::unexpected(decodeAt(viewpoint_value.error(), "viewpoint"));
    }
    decoded.viewpoint = ::std::move(*viewpoint_value);
    return decoded;
}

::rosa::hardware::grpc::StreamDescriptor encodeStreamDescriptor(const ::rosa::hardware::StreamDescriptor& domain) {
    ::rosa::hardware::grpc::StreamDescriptor wire;
    wire.set_stream_id(domain.streamId);
    wire.set_type(encodeStreamType(domain.type));
    wire.set_viewpoint(encodeViewpoint(domain.viewpoint));
    return wire;
}

::tl::expected<::rosa::hardware::StreamProfile, TransportFailure> decodeStreamProfile(
    const ::rosa::hardware::grpc::StreamProfile& wire) {
    ::rosa::hardware::StreamProfile decoded;
    decoded.encoding = wire.encoding();
    decoded.frameRate = wire.frame_rate();
    decoded.height = wire.height();
    decoded.streamId = wire.stream_id();
    auto type_value = decodeStreamType(static_cast<::rosa::hardware::grpc::StreamType>(wire.type()));
    if (!type_value) {
        return ::tl::unexpected(decodeAt(type_value.error(), "type"));
    }
    decoded.type = ::std::move(*type_value);
    auto viewpoint_value = decodeViewpoint(static_cast<::rosa::hardware::grpc::Viewpoint>(wire.viewpoint()));
    if (!viewpoint_value) {
        return ::tl::unexpected(decodeAt(viewpoint_value.error(), "viewpoint"));
    }
    decoded.viewpoint = ::std::move(*viewpoint_value);
    decoded.width = wire.width();
    return decoded;
}

::rosa::hardware::grpc::StreamProfile encodeStreamProfile(const ::rosa::hardware::StreamProfile& domain) {
    ::rosa::hardware::grpc::StreamProfile wire;
    wire.set_encoding(domain.encoding);
    wire.set_frame_rate(domain.frameRate);
    wire.set_height(domain.height);
    wire.set_stream_id(domain.streamId);
    wire.set_type(encodeStreamType(domain.type));
    wire.set_viewpoint(encodeViewpoint(domain.viewpoint));
    wire.set_width(domain.width);
    return wire;
}

::tl::expected<::rosa::hardware::StreamSettings, TransportFailure> decodeStreamSettings(
    const ::rosa::hardware::grpc::StreamSettings& wire) {
    ::rosa::hardware::StreamSettings decoded;
    if (wire.has_auto_exposure()) {
        decoded.autoExposure = wire.auto_exposure();
    }
    if (wire.has_auto_white_balance()) {
        decoded.autoWhiteBalance = wire.auto_white_balance();
    }
    if (wire.has_exposure_time_us()) {
        decoded.exposureTimeUs = wire.exposure_time_us();
    }
    if (wire.has_gain()) {
        decoded.gain = wire.gain();
    }
    decoded.streamId = wire.stream_id();
    if (wire.has_white_balance_temperature()) {
        decoded.whiteBalanceTemperature = wire.white_balance_temperature();
    }
    return decoded;
}

::rosa::hardware::grpc::StreamSettings encodeStreamSettings(const ::rosa::hardware::StreamSettings& domain) {
    ::rosa::hardware::grpc::StreamSettings wire;
    if (domain.autoExposure) {
        wire.set_auto_exposure(*domain.autoExposure);
    }
    if (domain.autoWhiteBalance) {
        wire.set_auto_white_balance(*domain.autoWhiteBalance);
    }
    if (domain.exposureTimeUs) {
        wire.set_exposure_time_us(*domain.exposureTimeUs);
    }
    if (domain.gain) {
        wire.set_gain(*domain.gain);
    }
    wire.set_stream_id(domain.streamId);
    if (domain.whiteBalanceTemperature) {
        wire.set_white_balance_temperature(*domain.whiteBalanceTemperature);
    }
    return wire;
}

::rosa::hardware::grpc::CalibrationError encodeCalibrationError(::rosa::hardware::CalibrationError domain) {
    switch (domain) {
    case ::rosa::hardware::CalibrationError::kCameraNotOpen:
        return ::rosa::hardware::grpc::CalibrationError::CALIBRATION_ERROR_CAMERA_NOT_OPEN;
    case ::rosa::hardware::CalibrationError::kInvalidCalibrationData:
        return ::rosa::hardware::grpc::CalibrationError::CALIBRATION_ERROR_INVALID_CALIBRATION_DATA;
    case ::rosa::hardware::CalibrationError::kPersistenceFailed:
        return ::rosa::hardware::grpc::CalibrationError::CALIBRATION_ERROR_PERSISTENCE_FAILED;
    case ::rosa::hardware::CalibrationError::kStreamNotFound:
        return ::rosa::hardware::grpc::CalibrationError::CALIBRATION_ERROR_STREAM_NOT_FOUND;
    }
    throw ::std::invalid_argument("unknown Domain enum value");
}

::tl::expected<::rosa::hardware::CalibrationError, TransportFailure> decodeCalibrationError(
    ::rosa::hardware::grpc::CalibrationError wire) {
    return decodeEnumChecked(
        wire, ::rosa::hardware::grpc::CalibrationError_IsValid,
        [](const ::rosa::hardware::grpc::CalibrationError value) {
            switch (value) {
            case ::rosa::hardware::grpc::CalibrationError::CALIBRATION_ERROR_CAMERA_NOT_OPEN:
                return ::rosa::hardware::CalibrationError::kCameraNotOpen;
            case ::rosa::hardware::grpc::CalibrationError::CALIBRATION_ERROR_INVALID_CALIBRATION_DATA:
                return ::rosa::hardware::CalibrationError::kInvalidCalibrationData;
            case ::rosa::hardware::grpc::CalibrationError::CALIBRATION_ERROR_PERSISTENCE_FAILED:
                return ::rosa::hardware::CalibrationError::kPersistenceFailed;
            case ::rosa::hardware::grpc::CalibrationError::CALIBRATION_ERROR_STREAM_NOT_FOUND:
                return ::rosa::hardware::CalibrationError::kStreamNotFound;
            default:
                break;
            }
            return ::rosa::hardware::CalibrationError::kCameraNotOpen;
        });
}

::rosa::hardware::grpc::CameraControlError encodeCameraControlError(::rosa::hardware::CameraControlError domain) {
    switch (domain) {
    case ::rosa::hardware::CameraControlError::kDeviceBusy:
        return ::rosa::hardware::grpc::CameraControlError::CAMERA_CONTROL_ERROR_DEVICE_BUSY;
    case ::rosa::hardware::CameraControlError::kDeviceDisconnected:
        return ::rosa::hardware::grpc::CameraControlError::CAMERA_CONTROL_ERROR_DEVICE_DISCONNECTED;
    case ::rosa::hardware::CameraControlError::kDeviceNotFound:
        return ::rosa::hardware::grpc::CameraControlError::CAMERA_CONTROL_ERROR_DEVICE_NOT_FOUND;
    case ::rosa::hardware::CameraControlError::kHardwareFault:
        return ::rosa::hardware::grpc::CameraControlError::CAMERA_CONTROL_ERROR_HARDWARE_FAULT;
    case ::rosa::hardware::CameraControlError::kPermissionDenied:
        return ::rosa::hardware::grpc::CameraControlError::CAMERA_CONTROL_ERROR_PERMISSION_DENIED;
    case ::rosa::hardware::CameraControlError::kTimeout:
        return ::rosa::hardware::grpc::CameraControlError::CAMERA_CONTROL_ERROR_TIMEOUT;
    }
    throw ::std::invalid_argument("unknown Domain enum value");
}

::tl::expected<::rosa::hardware::CameraControlError, TransportFailure> decodeCameraControlError(
    ::rosa::hardware::grpc::CameraControlError wire) {
    return decodeEnumChecked(
        wire, ::rosa::hardware::grpc::CameraControlError_IsValid,
        [](const ::rosa::hardware::grpc::CameraControlError value) {
            switch (value) {
            case ::rosa::hardware::grpc::CameraControlError::CAMERA_CONTROL_ERROR_DEVICE_BUSY:
                return ::rosa::hardware::CameraControlError::kDeviceBusy;
            case ::rosa::hardware::grpc::CameraControlError::CAMERA_CONTROL_ERROR_DEVICE_DISCONNECTED:
                return ::rosa::hardware::CameraControlError::kDeviceDisconnected;
            case ::rosa::hardware::grpc::CameraControlError::CAMERA_CONTROL_ERROR_DEVICE_NOT_FOUND:
                return ::rosa::hardware::CameraControlError::kDeviceNotFound;
            case ::rosa::hardware::grpc::CameraControlError::CAMERA_CONTROL_ERROR_HARDWARE_FAULT:
                return ::rosa::hardware::CameraControlError::kHardwareFault;
            case ::rosa::hardware::grpc::CameraControlError::CAMERA_CONTROL_ERROR_PERMISSION_DENIED:
                return ::rosa::hardware::CameraControlError::kPermissionDenied;
            case ::rosa::hardware::grpc::CameraControlError::CAMERA_CONTROL_ERROR_TIMEOUT:
                return ::rosa::hardware::CameraControlError::kTimeout;
            default:
                break;
            }
            return ::rosa::hardware::CameraControlError::kDeviceBusy;
        });
}

::rosa::hardware::grpc::CameraState encodeCameraState(::rosa::hardware::CameraState domain) {
    switch (domain) {
    case ::rosa::hardware::CameraState::kClosed:
        return ::rosa::hardware::grpc::CameraState::CAMERA_STATE_CLOSED;
    case ::rosa::hardware::CameraState::kFaulted:
        return ::rosa::hardware::grpc::CameraState::CAMERA_STATE_FAULTED;
    case ::rosa::hardware::CameraState::kOpen:
        return ::rosa::hardware::grpc::CameraState::CAMERA_STATE_OPEN;
    case ::rosa::hardware::CameraState::kStreaming:
        return ::rosa::hardware::grpc::CameraState::CAMERA_STATE_STREAMING;
    }
    throw ::std::invalid_argument("unknown Domain enum value");
}

::tl::expected<::rosa::hardware::CameraState, TransportFailure> decodeCameraState(
    ::rosa::hardware::grpc::CameraState wire) {
    return decodeEnumChecked(wire, ::rosa::hardware::grpc::CameraState_IsValid,
                             [](const ::rosa::hardware::grpc::CameraState value) {
                                 switch (value) {
                                 case ::rosa::hardware::grpc::CameraState::CAMERA_STATE_CLOSED:
                                     return ::rosa::hardware::CameraState::kClosed;
                                 case ::rosa::hardware::grpc::CameraState::CAMERA_STATE_FAULTED:
                                     return ::rosa::hardware::CameraState::kFaulted;
                                 case ::rosa::hardware::grpc::CameraState::CAMERA_STATE_OPEN:
                                     return ::rosa::hardware::CameraState::kOpen;
                                 case ::rosa::hardware::grpc::CameraState::CAMERA_STATE_STREAMING:
                                     return ::rosa::hardware::CameraState::kStreaming;
                                 default:
                                     break;
                                 }
                                 return ::rosa::hardware::CameraState::kClosed;
                             });
}

::rosa::hardware::grpc::CameraType encodeCameraType(::rosa::hardware::CameraType domain) {
    switch (domain) {
    case ::rosa::hardware::CameraType::kMonocular:
        return ::rosa::hardware::grpc::CameraType::CAMERA_TYPE_MONOCULAR;
    case ::rosa::hardware::CameraType::kRgbd:
        return ::rosa::hardware::grpc::CameraType::CAMERA_TYPE_RGBD;
    case ::rosa::hardware::CameraType::kStereo:
        return ::rosa::hardware::grpc::CameraType::CAMERA_TYPE_STEREO;
    case ::rosa::hardware::CameraType::kStereoRgbd:
        return ::rosa::hardware::grpc::CameraType::CAMERA_TYPE_STEREO_RGBD;
    case ::rosa::hardware::CameraType::kTof:
        return ::rosa::hardware::grpc::CameraType::CAMERA_TYPE_TOF;
    }
    throw ::std::invalid_argument("unknown Domain enum value");
}

::tl::expected<::rosa::hardware::CameraType, TransportFailure> decodeCameraType(
    ::rosa::hardware::grpc::CameraType wire) {
    return decodeEnumChecked(wire, ::rosa::hardware::grpc::CameraType_IsValid,
                             [](const ::rosa::hardware::grpc::CameraType value) {
                                 switch (value) {
                                 case ::rosa::hardware::grpc::CameraType::CAMERA_TYPE_MONOCULAR:
                                     return ::rosa::hardware::CameraType::kMonocular;
                                 case ::rosa::hardware::grpc::CameraType::CAMERA_TYPE_RGBD:
                                     return ::rosa::hardware::CameraType::kRgbd;
                                 case ::rosa::hardware::grpc::CameraType::CAMERA_TYPE_STEREO:
                                     return ::rosa::hardware::CameraType::kStereo;
                                 case ::rosa::hardware::grpc::CameraType::CAMERA_TYPE_STEREO_RGBD:
                                     return ::rosa::hardware::CameraType::kStereoRgbd;
                                 case ::rosa::hardware::grpc::CameraType::CAMERA_TYPE_TOF:
                                     return ::rosa::hardware::CameraType::kTof;
                                 default:
                                     break;
                                 }
                                 return ::rosa::hardware::CameraType::kMonocular;
                             });
}

::rosa::hardware::grpc::CaptureError encodeCaptureError(::rosa::hardware::CaptureError domain) {
    switch (domain) {
    case ::rosa::hardware::CaptureError::kCameraNotOpen:
        return ::rosa::hardware::grpc::CaptureError::CAPTURE_ERROR_CAMERA_NOT_OPEN;
    case ::rosa::hardware::CaptureError::kHardwareFault:
        return ::rosa::hardware::grpc::CaptureError::CAPTURE_ERROR_HARDWARE_FAULT;
    case ::rosa::hardware::CaptureError::kStreamNotActive:
        return ::rosa::hardware::grpc::CaptureError::CAPTURE_ERROR_STREAM_NOT_ACTIVE;
    case ::rosa::hardware::CaptureError::kStreamNotFound:
        return ::rosa::hardware::grpc::CaptureError::CAPTURE_ERROR_STREAM_NOT_FOUND;
    case ::rosa::hardware::CaptureError::kTimeout:
        return ::rosa::hardware::grpc::CaptureError::CAPTURE_ERROR_TIMEOUT;
    }
    throw ::std::invalid_argument("unknown Domain enum value");
}

::tl::expected<::rosa::hardware::CaptureError, TransportFailure> decodeCaptureError(
    ::rosa::hardware::grpc::CaptureError wire) {
    return decodeEnumChecked(wire, ::rosa::hardware::grpc::CaptureError_IsValid,
                             [](const ::rosa::hardware::grpc::CaptureError value) {
                                 switch (value) {
                                 case ::rosa::hardware::grpc::CaptureError::CAPTURE_ERROR_CAMERA_NOT_OPEN:
                                     return ::rosa::hardware::CaptureError::kCameraNotOpen;
                                 case ::rosa::hardware::grpc::CaptureError::CAPTURE_ERROR_HARDWARE_FAULT:
                                     return ::rosa::hardware::CaptureError::kHardwareFault;
                                 case ::rosa::hardware::grpc::CaptureError::CAPTURE_ERROR_STREAM_NOT_ACTIVE:
                                     return ::rosa::hardware::CaptureError::kStreamNotActive;
                                 case ::rosa::hardware::grpc::CaptureError::CAPTURE_ERROR_STREAM_NOT_FOUND:
                                     return ::rosa::hardware::CaptureError::kStreamNotFound;
                                 case ::rosa::hardware::grpc::CaptureError::CAPTURE_ERROR_TIMEOUT:
                                     return ::rosa::hardware::CaptureError::kTimeout;
                                 default:
                                     break;
                                 }
                                 return ::rosa::hardware::CaptureError::kCameraNotOpen;
                             });
}

::rosa::hardware::grpc::ChassisKinematicType encodeChassisKinematicType(::rosa::hardware::ChassisKinematicType domain) {
    switch (domain) {
    case ::rosa::hardware::ChassisKinematicType::kAckermann:
        return ::rosa::hardware::grpc::ChassisKinematicType::CHASSIS_KINEMATIC_TYPE_ACKERMANN;
    case ::rosa::hardware::ChassisKinematicType::kDifferential:
        return ::rosa::hardware::grpc::ChassisKinematicType::CHASSIS_KINEMATIC_TYPE_DIFFERENTIAL;
    case ::rosa::hardware::ChassisKinematicType::kMecanum:
        return ::rosa::hardware::grpc::ChassisKinematicType::CHASSIS_KINEMATIC_TYPE_MECANUM;
    case ::rosa::hardware::ChassisKinematicType::kOmnidirectional:
        return ::rosa::hardware::grpc::ChassisKinematicType::CHASSIS_KINEMATIC_TYPE_OMNIDIRECTIONAL;
    }
    throw ::std::invalid_argument("unknown Domain enum value");
}

::tl::expected<::rosa::hardware::ChassisKinematicType, TransportFailure> decodeChassisKinematicType(
    ::rosa::hardware::grpc::ChassisKinematicType wire) {
    return decodeEnumChecked(
        wire, ::rosa::hardware::grpc::ChassisKinematicType_IsValid,
        [](const ::rosa::hardware::grpc::ChassisKinematicType value) {
            switch (value) {
            case ::rosa::hardware::grpc::ChassisKinematicType::CHASSIS_KINEMATIC_TYPE_ACKERMANN:
                return ::rosa::hardware::ChassisKinematicType::kAckermann;
            case ::rosa::hardware::grpc::ChassisKinematicType::CHASSIS_KINEMATIC_TYPE_DIFFERENTIAL:
                return ::rosa::hardware::ChassisKinematicType::kDifferential;
            case ::rosa::hardware::grpc::ChassisKinematicType::CHASSIS_KINEMATIC_TYPE_MECANUM:
                return ::rosa::hardware::ChassisKinematicType::kMecanum;
            case ::rosa::hardware::grpc::ChassisKinematicType::CHASSIS_KINEMATIC_TYPE_OMNIDIRECTIONAL:
                return ::rosa::hardware::ChassisKinematicType::kOmnidirectional;
            default:
                break;
            }
            return ::rosa::hardware::ChassisKinematicType::kAckermann;
        });
}

::rosa::hardware::grpc::ChassisMode encodeChassisMode(::rosa::hardware::ChassisMode domain) {
    switch (domain) {
    case ::rosa::hardware::ChassisMode::kAutonomous:
        return ::rosa::hardware::grpc::ChassisMode::CHASSIS_MODE_AUTONOMOUS;
    case ::rosa::hardware::ChassisMode::kEStopped:
        return ::rosa::hardware::grpc::ChassisMode::CHASSIS_MODE_ESTOPPED;
    case ::rosa::hardware::ChassisMode::kFreeDrive:
        return ::rosa::hardware::grpc::ChassisMode::CHASSIS_MODE_FREE_DRIVE;
    case ::rosa::hardware::ChassisMode::kParked:
        return ::rosa::hardware::grpc::ChassisMode::CHASSIS_MODE_PARKED;
    }
    throw ::std::invalid_argument("unknown Domain enum value");
}

::tl::expected<::rosa::hardware::ChassisMode, TransportFailure> decodeChassisMode(
    ::rosa::hardware::grpc::ChassisMode wire) {
    return decodeEnumChecked(wire, ::rosa::hardware::grpc::ChassisMode_IsValid,
                             [](const ::rosa::hardware::grpc::ChassisMode value) {
                                 switch (value) {
                                 case ::rosa::hardware::grpc::ChassisMode::CHASSIS_MODE_AUTONOMOUS:
                                     return ::rosa::hardware::ChassisMode::kAutonomous;
                                 case ::rosa::hardware::grpc::ChassisMode::CHASSIS_MODE_ESTOPPED:
                                     return ::rosa::hardware::ChassisMode::kEStopped;
                                 case ::rosa::hardware::grpc::ChassisMode::CHASSIS_MODE_FREE_DRIVE:
                                     return ::rosa::hardware::ChassisMode::kFreeDrive;
                                 case ::rosa::hardware::grpc::ChassisMode::CHASSIS_MODE_PARKED:
                                     return ::rosa::hardware::ChassisMode::kParked;
                                 default:
                                     break;
                                 }
                                 return ::rosa::hardware::ChassisMode::kAutonomous;
                             });
}

::rosa::hardware::grpc::DriveError encodeDriveError(::rosa::hardware::DriveError domain) {
    switch (domain) {
    case ::rosa::hardware::DriveError::kEStopped:
        return ::rosa::hardware::grpc::DriveError::DRIVE_ERROR_ESTOPPED;
    case ::rosa::hardware::DriveError::kFaulted:
        return ::rosa::hardware::grpc::DriveError::DRIVE_ERROR_FAULTED;
    case ::rosa::hardware::DriveError::kNonHolonomicConstraintViolation:
        return ::rosa::hardware::grpc::DriveError::DRIVE_ERROR_NON_HOLONOMIC_CONSTRAINT_VIOLATION;
    case ::rosa::hardware::DriveError::kVelocityOutOfLimit:
        return ::rosa::hardware::grpc::DriveError::DRIVE_ERROR_VELOCITY_OUT_OF_LIMIT;
    }
    throw ::std::invalid_argument("unknown Domain enum value");
}

::tl::expected<::rosa::hardware::DriveError, TransportFailure> decodeDriveError(
    ::rosa::hardware::grpc::DriveError wire) {
    return decodeEnumChecked(
        wire, ::rosa::hardware::grpc::DriveError_IsValid, [](const ::rosa::hardware::grpc::DriveError value) {
            switch (value) {
            case ::rosa::hardware::grpc::DriveError::DRIVE_ERROR_ESTOPPED:
                return ::rosa::hardware::DriveError::kEStopped;
            case ::rosa::hardware::grpc::DriveError::DRIVE_ERROR_FAULTED:
                return ::rosa::hardware::DriveError::kFaulted;
            case ::rosa::hardware::grpc::DriveError::DRIVE_ERROR_NON_HOLONOMIC_CONSTRAINT_VIOLATION:
                return ::rosa::hardware::DriveError::kNonHolonomicConstraintViolation;
            case ::rosa::hardware::grpc::DriveError::DRIVE_ERROR_VELOCITY_OUT_OF_LIMIT:
                return ::rosa::hardware::DriveError::kVelocityOutOfLimit;
            default:
                break;
            }
            return ::rosa::hardware::DriveError::kEStopped;
        });
}

::rosa::hardware::grpc::EnableJointError encodeEnableJointError(::rosa::hardware::EnableJointError domain) {
    switch (domain) {
    case ::rosa::hardware::EnableJointError::kEStopped:
        return ::rosa::hardware::grpc::EnableJointError::ENABLE_JOINT_ERROR_ESTOPPED;
    case ::rosa::hardware::EnableJointError::kFaulted:
        return ::rosa::hardware::grpc::EnableJointError::ENABLE_JOINT_ERROR_FAULTED;
    case ::rosa::hardware::EnableJointError::kJointNotFound:
        return ::rosa::hardware::grpc::EnableJointError::ENABLE_JOINT_ERROR_JOINT_NOT_FOUND;
    }
    throw ::std::invalid_argument("unknown Domain enum value");
}

::tl::expected<::rosa::hardware::EnableJointError, TransportFailure> decodeEnableJointError(
    ::rosa::hardware::grpc::EnableJointError wire) {
    return decodeEnumChecked(wire, ::rosa::hardware::grpc::EnableJointError_IsValid,
                             [](const ::rosa::hardware::grpc::EnableJointError value) {
                                 switch (value) {
                                 case ::rosa::hardware::grpc::EnableJointError::ENABLE_JOINT_ERROR_ESTOPPED:
                                     return ::rosa::hardware::EnableJointError::kEStopped;
                                 case ::rosa::hardware::grpc::EnableJointError::ENABLE_JOINT_ERROR_FAULTED:
                                     return ::rosa::hardware::EnableJointError::kFaulted;
                                 case ::rosa::hardware::grpc::EnableJointError::ENABLE_JOINT_ERROR_JOINT_NOT_FOUND:
                                     return ::rosa::hardware::EnableJointError::kJointNotFound;
                                 default:
                                     break;
                                 }
                                 return ::rosa::hardware::EnableJointError::kEStopped;
                             });
}

::rosa::hardware::grpc::FreeDriveError encodeFreeDriveError(::rosa::hardware::FreeDriveError domain) {
    switch (domain) {
    case ::rosa::hardware::FreeDriveError::kEStopped:
        return ::rosa::hardware::grpc::FreeDriveError::FREE_DRIVE_ERROR_ESTOPPED;
    case ::rosa::hardware::FreeDriveError::kFaulted:
        return ::rosa::hardware::grpc::FreeDriveError::FREE_DRIVE_ERROR_FAULTED;
    }
    throw ::std::invalid_argument("unknown Domain enum value");
}

::tl::expected<::rosa::hardware::FreeDriveError, TransportFailure> decodeFreeDriveError(
    ::rosa::hardware::grpc::FreeDriveError wire) {
    return decodeEnumChecked(wire, ::rosa::hardware::grpc::FreeDriveError_IsValid,
                             [](const ::rosa::hardware::grpc::FreeDriveError value) {
                                 switch (value) {
                                 case ::rosa::hardware::grpc::FreeDriveError::FREE_DRIVE_ERROR_ESTOPPED:
                                     return ::rosa::hardware::FreeDriveError::kEStopped;
                                 case ::rosa::hardware::grpc::FreeDriveError::FREE_DRIVE_ERROR_FAULTED:
                                     return ::rosa::hardware::FreeDriveError::kFaulted;
                                 default:
                                     break;
                                 }
                                 return ::rosa::hardware::FreeDriveError::kEStopped;
                             });
}

::rosa::hardware::grpc::ImuCalibrationError encodeImuCalibrationError(::rosa::hardware::ImuCalibrationError domain) {
    switch (domain) {
    case ::rosa::hardware::ImuCalibrationError::kDeviceBusy:
        return ::rosa::hardware::grpc::ImuCalibrationError::IMU_CALIBRATION_ERROR_DEVICE_BUSY;
    case ::rosa::hardware::ImuCalibrationError::kHardwareFault:
        return ::rosa::hardware::grpc::ImuCalibrationError::IMU_CALIBRATION_ERROR_HARDWARE_FAULT;
    case ::rosa::hardware::ImuCalibrationError::kMotionDetected:
        return ::rosa::hardware::grpc::ImuCalibrationError::IMU_CALIBRATION_ERROR_MOTION_DETECTED;
    case ::rosa::hardware::ImuCalibrationError::kTimeout:
        return ::rosa::hardware::grpc::ImuCalibrationError::IMU_CALIBRATION_ERROR_TIMEOUT;
    }
    throw ::std::invalid_argument("unknown Domain enum value");
}

::tl::expected<::rosa::hardware::ImuCalibrationError, TransportFailure> decodeImuCalibrationError(
    ::rosa::hardware::grpc::ImuCalibrationError wire) {
    return decodeEnumChecked(
        wire, ::rosa::hardware::grpc::ImuCalibrationError_IsValid,
        [](const ::rosa::hardware::grpc::ImuCalibrationError value) {
            switch (value) {
            case ::rosa::hardware::grpc::ImuCalibrationError::IMU_CALIBRATION_ERROR_DEVICE_BUSY:
                return ::rosa::hardware::ImuCalibrationError::kDeviceBusy;
            case ::rosa::hardware::grpc::ImuCalibrationError::IMU_CALIBRATION_ERROR_HARDWARE_FAULT:
                return ::rosa::hardware::ImuCalibrationError::kHardwareFault;
            case ::rosa::hardware::grpc::ImuCalibrationError::IMU_CALIBRATION_ERROR_MOTION_DETECTED:
                return ::rosa::hardware::ImuCalibrationError::kMotionDetected;
            case ::rosa::hardware::grpc::ImuCalibrationError::IMU_CALIBRATION_ERROR_TIMEOUT:
                return ::rosa::hardware::ImuCalibrationError::kTimeout;
            default:
                break;
            }
            return ::rosa::hardware::ImuCalibrationError::kDeviceBusy;
        });
}

::rosa::hardware::grpc::ImuSensorState encodeImuSensorState(::rosa::hardware::ImuSensorState domain) {
    switch (domain) {
    case ::rosa::hardware::ImuSensorState::kCalibrating:
        return ::rosa::hardware::grpc::ImuSensorState::IMU_SENSOR_STATE_CALIBRATING;
    case ::rosa::hardware::ImuSensorState::kFaulted:
        return ::rosa::hardware::grpc::ImuSensorState::IMU_SENSOR_STATE_FAULTED;
    case ::rosa::hardware::ImuSensorState::kHealthy:
        return ::rosa::hardware::grpc::ImuSensorState::IMU_SENSOR_STATE_HEALTHY;
    }
    throw ::std::invalid_argument("unknown Domain enum value");
}

::tl::expected<::rosa::hardware::ImuSensorState, TransportFailure> decodeImuSensorState(
    ::rosa::hardware::grpc::ImuSensorState wire) {
    return decodeEnumChecked(wire, ::rosa::hardware::grpc::ImuSensorState_IsValid,
                             [](const ::rosa::hardware::grpc::ImuSensorState value) {
                                 switch (value) {
                                 case ::rosa::hardware::grpc::ImuSensorState::IMU_SENSOR_STATE_CALIBRATING:
                                     return ::rosa::hardware::ImuSensorState::kCalibrating;
                                 case ::rosa::hardware::grpc::ImuSensorState::IMU_SENSOR_STATE_FAULTED:
                                     return ::rosa::hardware::ImuSensorState::kFaulted;
                                 case ::rosa::hardware::grpc::ImuSensorState::IMU_SENSOR_STATE_HEALTHY:
                                     return ::rosa::hardware::ImuSensorState::kHealthy;
                                 default:
                                     break;
                                 }
                                 return ::rosa::hardware::ImuSensorState::kCalibrating;
                             });
}

::rosa::hardware::grpc::Lidar2DState encodeLidar2DState(::rosa::hardware::Lidar2DState domain) {
    switch (domain) {
    case ::rosa::hardware::Lidar2DState::kFaulted:
        return ::rosa::hardware::grpc::Lidar2DState::LIDAR2_DSTATE_FAULTED;
    case ::rosa::hardware::Lidar2DState::kScanning:
        return ::rosa::hardware::grpc::Lidar2DState::LIDAR2_DSTATE_SCANNING;
    case ::rosa::hardware::Lidar2DState::kStandby:
        return ::rosa::hardware::grpc::Lidar2DState::LIDAR2_DSTATE_STANDBY;
    }
    throw ::std::invalid_argument("unknown Domain enum value");
}

::tl::expected<::rosa::hardware::Lidar2DState, TransportFailure> decodeLidar2DState(
    ::rosa::hardware::grpc::Lidar2DState wire) {
    return decodeEnumChecked(wire, ::rosa::hardware::grpc::Lidar2DState_IsValid,
                             [](const ::rosa::hardware::grpc::Lidar2DState value) {
                                 switch (value) {
                                 case ::rosa::hardware::grpc::Lidar2DState::LIDAR2_DSTATE_FAULTED:
                                     return ::rosa::hardware::Lidar2DState::kFaulted;
                                 case ::rosa::hardware::grpc::Lidar2DState::LIDAR2_DSTATE_SCANNING:
                                     return ::rosa::hardware::Lidar2DState::kScanning;
                                 case ::rosa::hardware::grpc::Lidar2DState::LIDAR2_DSTATE_STANDBY:
                                     return ::rosa::hardware::Lidar2DState::kStandby;
                                 default:
                                     break;
                                 }
                                 return ::rosa::hardware::Lidar2DState::kFaulted;
                             });
}

::rosa::hardware::grpc::ParkError encodeParkError(::rosa::hardware::ParkError domain) {
    switch (domain) {
    case ::rosa::hardware::ParkError::kFaulted:
        return ::rosa::hardware::grpc::ParkError::PARK_ERROR_FAULTED;
    case ::rosa::hardware::ParkError::kMoving:
        return ::rosa::hardware::grpc::ParkError::PARK_ERROR_MOVING;
    }
    throw ::std::invalid_argument("unknown Domain enum value");
}

::tl::expected<::rosa::hardware::ParkError, TransportFailure> decodeParkError(::rosa::hardware::grpc::ParkError wire) {
    return decodeEnumChecked(wire, ::rosa::hardware::grpc::ParkError_IsValid,
                             [](const ::rosa::hardware::grpc::ParkError value) {
                                 switch (value) {
                                 case ::rosa::hardware::grpc::ParkError::PARK_ERROR_FAULTED:
                                     return ::rosa::hardware::ParkError::kFaulted;
                                 case ::rosa::hardware::grpc::ParkError::PARK_ERROR_MOVING:
                                     return ::rosa::hardware::ParkError::kMoving;
                                 default:
                                     break;
                                 }
                                 return ::rosa::hardware::ParkError::kFaulted;
                             });
}

::rosa::hardware::grpc::ResetEstopError encodeResetEstopError(::rosa::hardware::ResetEstopError domain) {
    switch (domain) {
    case ::rosa::hardware::ResetEstopError::kEstopPhysicalActive:
        return ::rosa::hardware::grpc::ResetEstopError::RESET_ESTOP_ERROR_ESTOP_PHYSICAL_ACTIVE;
    case ::rosa::hardware::ResetEstopError::kFaulted:
        return ::rosa::hardware::grpc::ResetEstopError::RESET_ESTOP_ERROR_FAULTED;
    }
    throw ::std::invalid_argument("unknown Domain enum value");
}

::tl::expected<::rosa::hardware::ResetEstopError, TransportFailure> decodeResetEstopError(
    ::rosa::hardware::grpc::ResetEstopError wire) {
    return decodeEnumChecked(wire, ::rosa::hardware::grpc::ResetEstopError_IsValid,
                             [](const ::rosa::hardware::grpc::ResetEstopError value) {
                                 switch (value) {
                                 case ::rosa::hardware::grpc::ResetEstopError::RESET_ESTOP_ERROR_ESTOP_PHYSICAL_ACTIVE:
                                     return ::rosa::hardware::ResetEstopError::kEstopPhysicalActive;
                                 case ::rosa::hardware::grpc::ResetEstopError::RESET_ESTOP_ERROR_FAULTED:
                                     return ::rosa::hardware::ResetEstopError::kFaulted;
                                 default:
                                     break;
                                 }
                                 return ::rosa::hardware::ResetEstopError::kEstopPhysicalActive;
                             });
}

::rosa::hardware::grpc::ResetOdometryError encodeResetOdometryError(::rosa::hardware::ResetOdometryError domain) {
    switch (domain) {
    case ::rosa::hardware::ResetOdometryError::kFaulted:
        return ::rosa::hardware::grpc::ResetOdometryError::RESET_ODOMETRY_ERROR_FAULTED;
    }
    throw ::std::invalid_argument("unknown Domain enum value");
}

::tl::expected<::rosa::hardware::ResetOdometryError, TransportFailure> decodeResetOdometryError(
    ::rosa::hardware::grpc::ResetOdometryError wire) {
    return decodeEnumChecked(wire, ::rosa::hardware::grpc::ResetOdometryError_IsValid,
                             [](const ::rosa::hardware::grpc::ResetOdometryError value) {
                                 switch (value) {
                                 case ::rosa::hardware::grpc::ResetOdometryError::RESET_ODOMETRY_ERROR_FAULTED:
                                     return ::rosa::hardware::ResetOdometryError::kFaulted;
                                 default:
                                     break;
                                 }
                                 return ::rosa::hardware::ResetOdometryError::kFaulted;
                             });
}

::rosa::hardware::grpc::ScanControlError encodeScanControlError(::rosa::hardware::ScanControlError domain) {
    switch (domain) {
    case ::rosa::hardware::ScanControlError::kAlreadyScanning:
        return ::rosa::hardware::grpc::ScanControlError::SCAN_CONTROL_ERROR_ALREADY_SCANNING;
    case ::rosa::hardware::ScanControlError::kDeviceBusy:
        return ::rosa::hardware::grpc::ScanControlError::SCAN_CONTROL_ERROR_DEVICE_BUSY;
    case ::rosa::hardware::ScanControlError::kHardwareFault:
        return ::rosa::hardware::grpc::ScanControlError::SCAN_CONTROL_ERROR_HARDWARE_FAULT;
    }
    throw ::std::invalid_argument("unknown Domain enum value");
}

::tl::expected<::rosa::hardware::ScanControlError, TransportFailure> decodeScanControlError(
    ::rosa::hardware::grpc::ScanControlError wire) {
    return decodeEnumChecked(wire, ::rosa::hardware::grpc::ScanControlError_IsValid,
                             [](const ::rosa::hardware::grpc::ScanControlError value) {
                                 switch (value) {
                                 case ::rosa::hardware::grpc::ScanControlError::SCAN_CONTROL_ERROR_ALREADY_SCANNING:
                                     return ::rosa::hardware::ScanControlError::kAlreadyScanning;
                                 case ::rosa::hardware::grpc::ScanControlError::SCAN_CONTROL_ERROR_DEVICE_BUSY:
                                     return ::rosa::hardware::ScanControlError::kDeviceBusy;
                                 case ::rosa::hardware::grpc::ScanControlError::SCAN_CONTROL_ERROR_HARDWARE_FAULT:
                                     return ::rosa::hardware::ScanControlError::kHardwareFault;
                                 default:
                                     break;
                                 }
                                 return ::rosa::hardware::ScanControlError::kAlreadyScanning;
                             });
}

::rosa::hardware::grpc::ScanFrequencyError encodeScanFrequencyError(::rosa::hardware::ScanFrequencyError domain) {
    switch (domain) {
    case ::rosa::hardware::ScanFrequencyError::kDeviceBusy:
        return ::rosa::hardware::grpc::ScanFrequencyError::SCAN_FREQUENCY_ERROR_DEVICE_BUSY;
    case ::rosa::hardware::ScanFrequencyError::kFrequencyOutOfRange:
        return ::rosa::hardware::grpc::ScanFrequencyError::SCAN_FREQUENCY_ERROR_FREQUENCY_OUT_OF_RANGE;
    case ::rosa::hardware::ScanFrequencyError::kHardwareFault:
        return ::rosa::hardware::grpc::ScanFrequencyError::SCAN_FREQUENCY_ERROR_HARDWARE_FAULT;
    }
    throw ::std::invalid_argument("unknown Domain enum value");
}

::tl::expected<::rosa::hardware::ScanFrequencyError, TransportFailure> decodeScanFrequencyError(
    ::rosa::hardware::grpc::ScanFrequencyError wire) {
    return decodeEnumChecked(
        wire, ::rosa::hardware::grpc::ScanFrequencyError_IsValid,
        [](const ::rosa::hardware::grpc::ScanFrequencyError value) {
            switch (value) {
            case ::rosa::hardware::grpc::ScanFrequencyError::SCAN_FREQUENCY_ERROR_DEVICE_BUSY:
                return ::rosa::hardware::ScanFrequencyError::kDeviceBusy;
            case ::rosa::hardware::grpc::ScanFrequencyError::SCAN_FREQUENCY_ERROR_FREQUENCY_OUT_OF_RANGE:
                return ::rosa::hardware::ScanFrequencyError::kFrequencyOutOfRange;
            case ::rosa::hardware::grpc::ScanFrequencyError::SCAN_FREQUENCY_ERROR_HARDWARE_FAULT:
                return ::rosa::hardware::ScanFrequencyError::kHardwareFault;
            default:
                break;
            }
            return ::rosa::hardware::ScanFrequencyError::kDeviceBusy;
        });
}

::rosa::hardware::grpc::SetJointTargetError encodeSetJointTargetError(::rosa::hardware::SetJointTargetError domain) {
    switch (domain) {
    case ::rosa::hardware::SetJointTargetError::kDisabled:
        return ::rosa::hardware::grpc::SetJointTargetError::SET_JOINT_TARGET_ERROR_DISABLED;
    case ::rosa::hardware::SetJointTargetError::kEStopped:
        return ::rosa::hardware::grpc::SetJointTargetError::SET_JOINT_TARGET_ERROR_ESTOPPED;
    case ::rosa::hardware::SetJointTargetError::kFaulted:
        return ::rosa::hardware::grpc::SetJointTargetError::SET_JOINT_TARGET_ERROR_FAULTED;
    case ::rosa::hardware::SetJointTargetError::kInvalidTarget:
        return ::rosa::hardware::grpc::SetJointTargetError::SET_JOINT_TARGET_ERROR_INVALID_TARGET;
    case ::rosa::hardware::SetJointTargetError::kJointNotFound:
        return ::rosa::hardware::grpc::SetJointTargetError::SET_JOINT_TARGET_ERROR_JOINT_NOT_FOUND;
    case ::rosa::hardware::SetJointTargetError::kTargetOutOfLimit:
        return ::rosa::hardware::grpc::SetJointTargetError::SET_JOINT_TARGET_ERROR_TARGET_OUT_OF_LIMIT;
    }
    throw ::std::invalid_argument("unknown Domain enum value");
}

::tl::expected<::rosa::hardware::SetJointTargetError, TransportFailure> decodeSetJointTargetError(
    ::rosa::hardware::grpc::SetJointTargetError wire) {
    return decodeEnumChecked(
        wire, ::rosa::hardware::grpc::SetJointTargetError_IsValid,
        [](const ::rosa::hardware::grpc::SetJointTargetError value) {
            switch (value) {
            case ::rosa::hardware::grpc::SetJointTargetError::SET_JOINT_TARGET_ERROR_DISABLED:
                return ::rosa::hardware::SetJointTargetError::kDisabled;
            case ::rosa::hardware::grpc::SetJointTargetError::SET_JOINT_TARGET_ERROR_ESTOPPED:
                return ::rosa::hardware::SetJointTargetError::kEStopped;
            case ::rosa::hardware::grpc::SetJointTargetError::SET_JOINT_TARGET_ERROR_FAULTED:
                return ::rosa::hardware::SetJointTargetError::kFaulted;
            case ::rosa::hardware::grpc::SetJointTargetError::SET_JOINT_TARGET_ERROR_INVALID_TARGET:
                return ::rosa::hardware::SetJointTargetError::kInvalidTarget;
            case ::rosa::hardware::grpc::SetJointTargetError::SET_JOINT_TARGET_ERROR_JOINT_NOT_FOUND:
                return ::rosa::hardware::SetJointTargetError::kJointNotFound;
            case ::rosa::hardware::grpc::SetJointTargetError::SET_JOINT_TARGET_ERROR_TARGET_OUT_OF_LIMIT:
                return ::rosa::hardware::SetJointTargetError::kTargetOutOfLimit;
            default:
                break;
            }
            return ::rosa::hardware::SetJointTargetError::kDisabled;
        });
}

::rosa::hardware::grpc::StreamControlError encodeStreamControlError(::rosa::hardware::StreamControlError domain) {
    switch (domain) {
    case ::rosa::hardware::StreamControlError::kCameraNotOpen:
        return ::rosa::hardware::grpc::StreamControlError::STREAM_CONTROL_ERROR_CAMERA_NOT_OPEN;
    case ::rosa::hardware::StreamControlError::kDeviceBusy:
        return ::rosa::hardware::grpc::StreamControlError::STREAM_CONTROL_ERROR_DEVICE_BUSY;
    case ::rosa::hardware::StreamControlError::kHardwareFault:
        return ::rosa::hardware::grpc::StreamControlError::STREAM_CONTROL_ERROR_HARDWARE_FAULT;
    case ::rosa::hardware::StreamControlError::kStreamAlreadyActive:
        return ::rosa::hardware::grpc::StreamControlError::STREAM_CONTROL_ERROR_STREAM_ALREADY_ACTIVE;
    case ::rosa::hardware::StreamControlError::kStreamNotFound:
        return ::rosa::hardware::grpc::StreamControlError::STREAM_CONTROL_ERROR_STREAM_NOT_FOUND;
    }
    throw ::std::invalid_argument("unknown Domain enum value");
}

::tl::expected<::rosa::hardware::StreamControlError, TransportFailure> decodeStreamControlError(
    ::rosa::hardware::grpc::StreamControlError wire) {
    return decodeEnumChecked(
        wire, ::rosa::hardware::grpc::StreamControlError_IsValid,
        [](const ::rosa::hardware::grpc::StreamControlError value) {
            switch (value) {
            case ::rosa::hardware::grpc::StreamControlError::STREAM_CONTROL_ERROR_CAMERA_NOT_OPEN:
                return ::rosa::hardware::StreamControlError::kCameraNotOpen;
            case ::rosa::hardware::grpc::StreamControlError::STREAM_CONTROL_ERROR_DEVICE_BUSY:
                return ::rosa::hardware::StreamControlError::kDeviceBusy;
            case ::rosa::hardware::grpc::StreamControlError::STREAM_CONTROL_ERROR_HARDWARE_FAULT:
                return ::rosa::hardware::StreamControlError::kHardwareFault;
            case ::rosa::hardware::grpc::StreamControlError::STREAM_CONTROL_ERROR_STREAM_ALREADY_ACTIVE:
                return ::rosa::hardware::StreamControlError::kStreamAlreadyActive;
            case ::rosa::hardware::grpc::StreamControlError::STREAM_CONTROL_ERROR_STREAM_NOT_FOUND:
                return ::rosa::hardware::StreamControlError::kStreamNotFound;
            default:
                break;
            }
            return ::rosa::hardware::StreamControlError::kCameraNotOpen;
        });
}

::rosa::hardware::grpc::StreamProfileError encodeStreamProfileError(::rosa::hardware::StreamProfileError domain) {
    switch (domain) {
    case ::rosa::hardware::StreamProfileError::kCameraNotOpen:
        return ::rosa::hardware::grpc::StreamProfileError::STREAM_PROFILE_ERROR_CAMERA_NOT_OPEN;
    case ::rosa::hardware::StreamProfileError::kDeviceBusy:
        return ::rosa::hardware::grpc::StreamProfileError::STREAM_PROFILE_ERROR_DEVICE_BUSY;
    case ::rosa::hardware::StreamProfileError::kHardwareFault:
        return ::rosa::hardware::grpc::StreamProfileError::STREAM_PROFILE_ERROR_HARDWARE_FAULT;
    case ::rosa::hardware::StreamProfileError::kStreamAlreadyActive:
        return ::rosa::hardware::grpc::StreamProfileError::STREAM_PROFILE_ERROR_STREAM_ALREADY_ACTIVE;
    case ::rosa::hardware::StreamProfileError::kStreamNotFound:
        return ::rosa::hardware::grpc::StreamProfileError::STREAM_PROFILE_ERROR_STREAM_NOT_FOUND;
    case ::rosa::hardware::StreamProfileError::kUnsupportedProfile:
        return ::rosa::hardware::grpc::StreamProfileError::STREAM_PROFILE_ERROR_UNSUPPORTED_PROFILE;
    }
    throw ::std::invalid_argument("unknown Domain enum value");
}

::tl::expected<::rosa::hardware::StreamProfileError, TransportFailure> decodeStreamProfileError(
    ::rosa::hardware::grpc::StreamProfileError wire) {
    return decodeEnumChecked(
        wire, ::rosa::hardware::grpc::StreamProfileError_IsValid,
        [](const ::rosa::hardware::grpc::StreamProfileError value) {
            switch (value) {
            case ::rosa::hardware::grpc::StreamProfileError::STREAM_PROFILE_ERROR_CAMERA_NOT_OPEN:
                return ::rosa::hardware::StreamProfileError::kCameraNotOpen;
            case ::rosa::hardware::grpc::StreamProfileError::STREAM_PROFILE_ERROR_DEVICE_BUSY:
                return ::rosa::hardware::StreamProfileError::kDeviceBusy;
            case ::rosa::hardware::grpc::StreamProfileError::STREAM_PROFILE_ERROR_HARDWARE_FAULT:
                return ::rosa::hardware::StreamProfileError::kHardwareFault;
            case ::rosa::hardware::grpc::StreamProfileError::STREAM_PROFILE_ERROR_STREAM_ALREADY_ACTIVE:
                return ::rosa::hardware::StreamProfileError::kStreamAlreadyActive;
            case ::rosa::hardware::grpc::StreamProfileError::STREAM_PROFILE_ERROR_STREAM_NOT_FOUND:
                return ::rosa::hardware::StreamProfileError::kStreamNotFound;
            case ::rosa::hardware::grpc::StreamProfileError::STREAM_PROFILE_ERROR_UNSUPPORTED_PROFILE:
                return ::rosa::hardware::StreamProfileError::kUnsupportedProfile;
            default:
                break;
            }
            return ::rosa::hardware::StreamProfileError::kCameraNotOpen;
        });
}

::rosa::hardware::grpc::StreamSettingsError encodeStreamSettingsError(::rosa::hardware::StreamSettingsError domain) {
    switch (domain) {
    case ::rosa::hardware::StreamSettingsError::kCameraNotOpen:
        return ::rosa::hardware::grpc::StreamSettingsError::STREAM_SETTINGS_ERROR_CAMERA_NOT_OPEN;
    case ::rosa::hardware::StreamSettingsError::kHardwareFault:
        return ::rosa::hardware::grpc::StreamSettingsError::STREAM_SETTINGS_ERROR_HARDWARE_FAULT;
    case ::rosa::hardware::StreamSettingsError::kParameterConflict:
        return ::rosa::hardware::grpc::StreamSettingsError::STREAM_SETTINGS_ERROR_PARAMETER_CONFLICT;
    case ::rosa::hardware::StreamSettingsError::kParameterOutOfRange:
        return ::rosa::hardware::grpc::StreamSettingsError::STREAM_SETTINGS_ERROR_PARAMETER_OUT_OF_RANGE;
    case ::rosa::hardware::StreamSettingsError::kStreamNotFound:
        return ::rosa::hardware::grpc::StreamSettingsError::STREAM_SETTINGS_ERROR_STREAM_NOT_FOUND;
    case ::rosa::hardware::StreamSettingsError::kUnsupportedParameter:
        return ::rosa::hardware::grpc::StreamSettingsError::STREAM_SETTINGS_ERROR_UNSUPPORTED_PARAMETER;
    }
    throw ::std::invalid_argument("unknown Domain enum value");
}

::tl::expected<::rosa::hardware::StreamSettingsError, TransportFailure> decodeStreamSettingsError(
    ::rosa::hardware::grpc::StreamSettingsError wire) {
    return decodeEnumChecked(
        wire, ::rosa::hardware::grpc::StreamSettingsError_IsValid,
        [](const ::rosa::hardware::grpc::StreamSettingsError value) {
            switch (value) {
            case ::rosa::hardware::grpc::StreamSettingsError::STREAM_SETTINGS_ERROR_CAMERA_NOT_OPEN:
                return ::rosa::hardware::StreamSettingsError::kCameraNotOpen;
            case ::rosa::hardware::grpc::StreamSettingsError::STREAM_SETTINGS_ERROR_HARDWARE_FAULT:
                return ::rosa::hardware::StreamSettingsError::kHardwareFault;
            case ::rosa::hardware::grpc::StreamSettingsError::STREAM_SETTINGS_ERROR_PARAMETER_CONFLICT:
                return ::rosa::hardware::StreamSettingsError::kParameterConflict;
            case ::rosa::hardware::grpc::StreamSettingsError::STREAM_SETTINGS_ERROR_PARAMETER_OUT_OF_RANGE:
                return ::rosa::hardware::StreamSettingsError::kParameterOutOfRange;
            case ::rosa::hardware::grpc::StreamSettingsError::STREAM_SETTINGS_ERROR_STREAM_NOT_FOUND:
                return ::rosa::hardware::StreamSettingsError::kStreamNotFound;
            case ::rosa::hardware::grpc::StreamSettingsError::STREAM_SETTINGS_ERROR_UNSUPPORTED_PARAMETER:
                return ::rosa::hardware::StreamSettingsError::kUnsupportedParameter;
            default:
                break;
            }
            return ::rosa::hardware::StreamSettingsError::kCameraNotOpen;
        });
}

::rosa::hardware::grpc::StreamType encodeStreamType(::rosa::hardware::StreamType domain) {
    switch (domain) {
    case ::rosa::hardware::StreamType::kColor:
        return ::rosa::hardware::grpc::StreamType::STREAM_TYPE_COLOR;
    case ::rosa::hardware::StreamType::kConfidence:
        return ::rosa::hardware::grpc::StreamType::STREAM_TYPE_CONFIDENCE;
    case ::rosa::hardware::StreamType::kDepth:
        return ::rosa::hardware::grpc::StreamType::STREAM_TYPE_DEPTH;
    case ::rosa::hardware::StreamType::kInfrared:
        return ::rosa::hardware::grpc::StreamType::STREAM_TYPE_INFRARED;
    case ::rosa::hardware::StreamType::kMonochrome:
        return ::rosa::hardware::grpc::StreamType::STREAM_TYPE_MONOCHROME;
    }
    throw ::std::invalid_argument("unknown Domain enum value");
}

::tl::expected<::rosa::hardware::StreamType, TransportFailure> decodeStreamType(
    ::rosa::hardware::grpc::StreamType wire) {
    return decodeEnumChecked(wire, ::rosa::hardware::grpc::StreamType_IsValid,
                             [](const ::rosa::hardware::grpc::StreamType value) {
                                 switch (value) {
                                 case ::rosa::hardware::grpc::StreamType::STREAM_TYPE_COLOR:
                                     return ::rosa::hardware::StreamType::kColor;
                                 case ::rosa::hardware::grpc::StreamType::STREAM_TYPE_CONFIDENCE:
                                     return ::rosa::hardware::StreamType::kConfidence;
                                 case ::rosa::hardware::grpc::StreamType::STREAM_TYPE_DEPTH:
                                     return ::rosa::hardware::StreamType::kDepth;
                                 case ::rosa::hardware::grpc::StreamType::STREAM_TYPE_INFRARED:
                                     return ::rosa::hardware::StreamType::kInfrared;
                                 case ::rosa::hardware::grpc::StreamType::STREAM_TYPE_MONOCHROME:
                                     return ::rosa::hardware::StreamType::kMonochrome;
                                 default:
                                     break;
                                 }
                                 return ::rosa::hardware::StreamType::kColor;
                             });
}

::rosa::hardware::grpc::TransportError encodeTransportError(::rosa::TransportError domain) {
    switch (domain) {
    case ::rosa::TransportError::kCancelled:
        return ::rosa::hardware::grpc::TransportError::TRANSPORT_ERROR_CANCELLED;
    case ::rosa::TransportError::kUnknown:
        return ::rosa::hardware::grpc::TransportError::TRANSPORT_ERROR_UNKNOWN;
    case ::rosa::TransportError::kInvalidArgument:
        return ::rosa::hardware::grpc::TransportError::TRANSPORT_ERROR_INVALID_ARGUMENT;
    case ::rosa::TransportError::kDeadlineExceeded:
        return ::rosa::hardware::grpc::TransportError::TRANSPORT_ERROR_DEADLINE_EXCEEDED;
    case ::rosa::TransportError::kNotFound:
        return ::rosa::hardware::grpc::TransportError::TRANSPORT_ERROR_NOT_FOUND;
    case ::rosa::TransportError::kAlreadyExists:
        return ::rosa::hardware::grpc::TransportError::TRANSPORT_ERROR_ALREADY_EXISTS;
    case ::rosa::TransportError::kPermissionDenied:
        return ::rosa::hardware::grpc::TransportError::TRANSPORT_ERROR_PERMISSION_DENIED;
    case ::rosa::TransportError::kResourceExhausted:
        return ::rosa::hardware::grpc::TransportError::TRANSPORT_ERROR_RESOURCE_EXHAUSTED;
    case ::rosa::TransportError::kFailedPrecondition:
        return ::rosa::hardware::grpc::TransportError::TRANSPORT_ERROR_FAILED_PRECONDITION;
    case ::rosa::TransportError::kAborted:
        return ::rosa::hardware::grpc::TransportError::TRANSPORT_ERROR_ABORTED;
    case ::rosa::TransportError::kOutOfRange:
        return ::rosa::hardware::grpc::TransportError::TRANSPORT_ERROR_OUT_OF_RANGE;
    case ::rosa::TransportError::kUnimplemented:
        return ::rosa::hardware::grpc::TransportError::TRANSPORT_ERROR_UNIMPLEMENTED;
    case ::rosa::TransportError::kInternal:
        return ::rosa::hardware::grpc::TransportError::TRANSPORT_ERROR_INTERNAL;
    case ::rosa::TransportError::kUnavailable:
        return ::rosa::hardware::grpc::TransportError::TRANSPORT_ERROR_UNAVAILABLE;
    case ::rosa::TransportError::kUnauthenticated:
        return ::rosa::hardware::grpc::TransportError::TRANSPORT_ERROR_UNAUTHENTICATED;
    }
    throw ::std::invalid_argument("unknown Domain enum value");
}

::tl::expected<::rosa::TransportError, TransportFailure> decodeTransportError(
    ::rosa::hardware::grpc::TransportError wire) {
    return decodeEnumChecked(wire, ::rosa::hardware::grpc::TransportError_IsValid,
                             [](const ::rosa::hardware::grpc::TransportError value) {
                                 switch (value) {
                                 case ::rosa::hardware::grpc::TransportError::TRANSPORT_ERROR_CANCELLED:
                                     return ::rosa::TransportError::kCancelled;
                                 case ::rosa::hardware::grpc::TransportError::TRANSPORT_ERROR_UNKNOWN:
                                     return ::rosa::TransportError::kUnknown;
                                 case ::rosa::hardware::grpc::TransportError::TRANSPORT_ERROR_INVALID_ARGUMENT:
                                     return ::rosa::TransportError::kInvalidArgument;
                                 case ::rosa::hardware::grpc::TransportError::TRANSPORT_ERROR_DEADLINE_EXCEEDED:
                                     return ::rosa::TransportError::kDeadlineExceeded;
                                 case ::rosa::hardware::grpc::TransportError::TRANSPORT_ERROR_NOT_FOUND:
                                     return ::rosa::TransportError::kNotFound;
                                 case ::rosa::hardware::grpc::TransportError::TRANSPORT_ERROR_ALREADY_EXISTS:
                                     return ::rosa::TransportError::kAlreadyExists;
                                 case ::rosa::hardware::grpc::TransportError::TRANSPORT_ERROR_PERMISSION_DENIED:
                                     return ::rosa::TransportError::kPermissionDenied;
                                 case ::rosa::hardware::grpc::TransportError::TRANSPORT_ERROR_RESOURCE_EXHAUSTED:
                                     return ::rosa::TransportError::kResourceExhausted;
                                 case ::rosa::hardware::grpc::TransportError::TRANSPORT_ERROR_FAILED_PRECONDITION:
                                     return ::rosa::TransportError::kFailedPrecondition;
                                 case ::rosa::hardware::grpc::TransportError::TRANSPORT_ERROR_ABORTED:
                                     return ::rosa::TransportError::kAborted;
                                 case ::rosa::hardware::grpc::TransportError::TRANSPORT_ERROR_OUT_OF_RANGE:
                                     return ::rosa::TransportError::kOutOfRange;
                                 case ::rosa::hardware::grpc::TransportError::TRANSPORT_ERROR_UNIMPLEMENTED:
                                     return ::rosa::TransportError::kUnimplemented;
                                 case ::rosa::hardware::grpc::TransportError::TRANSPORT_ERROR_INTERNAL:
                                     return ::rosa::TransportError::kInternal;
                                 case ::rosa::hardware::grpc::TransportError::TRANSPORT_ERROR_UNAVAILABLE:
                                     return ::rosa::TransportError::kUnavailable;
                                 case ::rosa::hardware::grpc::TransportError::TRANSPORT_ERROR_UNAUTHENTICATED:
                                     return ::rosa::TransportError::kUnauthenticated;
                                 default:
                                     break;
                                 }
                                 return ::rosa::TransportError::kCancelled;
                             });
}

::rosa::hardware::grpc::Viewpoint encodeViewpoint(::rosa::hardware::Viewpoint domain) {
    switch (domain) {
    case ::rosa::hardware::Viewpoint::kCenter:
        return ::rosa::hardware::grpc::Viewpoint::VIEWPOINT_CENTER;
    case ::rosa::hardware::Viewpoint::kLeft:
        return ::rosa::hardware::grpc::Viewpoint::VIEWPOINT_LEFT;
    case ::rosa::hardware::Viewpoint::kRight:
        return ::rosa::hardware::grpc::Viewpoint::VIEWPOINT_RIGHT;
    }
    throw ::std::invalid_argument("unknown Domain enum value");
}

::tl::expected<::rosa::hardware::Viewpoint, TransportFailure> decodeViewpoint(::rosa::hardware::grpc::Viewpoint wire) {
    return decodeEnumChecked(wire, ::rosa::hardware::grpc::Viewpoint_IsValid,
                             [](const ::rosa::hardware::grpc::Viewpoint value) {
                                 switch (value) {
                                 case ::rosa::hardware::grpc::Viewpoint::VIEWPOINT_CENTER:
                                     return ::rosa::hardware::Viewpoint::kCenter;
                                 case ::rosa::hardware::grpc::Viewpoint::VIEWPOINT_LEFT:
                                     return ::rosa::hardware::Viewpoint::kLeft;
                                 case ::rosa::hardware::grpc::Viewpoint::VIEWPOINT_RIGHT:
                                     return ::rosa::hardware::Viewpoint::kRight;
                                 default:
                                     break;
                                 }
                                 return ::rosa::hardware::Viewpoint::kCenter;
                             });
}

} // namespace detail
} // namespace rosa::hardware
