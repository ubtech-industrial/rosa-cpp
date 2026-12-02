// ts2x-generated: DO NOT EDIT.
#pragma once

#include <rosa/ErrorHandling.h>
#include <rosa/Types.h>
#include <stddef.h>
#include <stdint.h>

#include <chrono>
#include <stdexcept>
#include <string>
#include <tl/expected.hpp>
#include <tl/optional.hpp>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

#include "rosa/geometry/GeometryTypes.h"
#include "rosa/geometry/detail/GeometryCodec.h"
#include "rosa/hardware/Camera.h"
#include "rosa/hardware/Chassis.h"
#include "rosa/hardware/Imu.h"
#include "rosa/hardware/Joint.h"
#include "rosa/hardware/Lidar2d.h"
#include "rosa/hardware/grpc/hardware.pb.h"
namespace rosa::hardware {
namespace detail {

// The error a frame the Domain cannot represent reports.  It is a
// transport fault rather than a caller-visible reason.
using TransportFailure = ::rosa::Failure<::rosa::TransportError>;

::tl::expected<::rosa::hardware::CameraCalibration, TransportFailure> decodeCameraCalibration(
    const ::rosa::hardware::grpc::CameraCalibration& wire);
::rosa::hardware::grpc::CameraCalibration encodeCameraCalibration(const ::rosa::hardware::CameraCalibration& domain);

::tl::expected<::rosa::hardware::CameraDeviceInfo, TransportFailure> decodeCameraDeviceInfo(
    const ::rosa::hardware::grpc::CameraDeviceInfo& wire);
::rosa::hardware::grpc::CameraDeviceInfo encodeCameraDeviceInfo(const ::rosa::hardware::CameraDeviceInfo& domain);

::tl::expected<::rosa::hardware::CameraFrame, TransportFailure> decodeCameraFrame(
    const ::rosa::hardware::grpc::CameraFrame& wire);
::rosa::hardware::grpc::CameraFrame encodeCameraFrame(const ::rosa::hardware::CameraFrame& domain);

::tl::expected<::rosa::Failure<::rosa::hardware::CaptureError, ::rosa::TransportError>, TransportFailure>
decodeCameraServiceCaptureFrameError(const ::rosa::hardware::grpc::CameraServiceCaptureFrameError& wire);
::rosa::hardware::grpc::CameraServiceCaptureFrameError encodeCameraServiceCaptureFrameError(
    const ::rosa::Failure<::rosa::hardware::CaptureError, ::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct CameraServiceCaptureFrameRequestArguments {
    ::std::string cameraId;
    ::std::string streamId;
};

::rosa::hardware::grpc::CameraServiceCaptureFrameRequest encodeCameraServiceCaptureFrameRequest(
    const CameraServiceCaptureFrameRequestArguments& domain);
::tl::expected<CameraServiceCaptureFrameRequestArguments, TransportFailure> decodeCameraServiceCaptureFrameRequest(
    const ::rosa::hardware::grpc::CameraServiceCaptureFrameRequest& wire);

::tl::expected<::tl::expected<::rosa::hardware::CameraFrame,
                              ::rosa::Failure<::rosa::hardware::CaptureError, ::rosa::TransportError>>,
               TransportFailure>
decodeCameraServiceCaptureFrameResponse(const ::rosa::hardware::grpc::CameraServiceCaptureFrameResponse& wire);
::rosa::hardware::grpc::CameraServiceCaptureFrameResponse encodeCameraServiceCaptureFrameResponse(
    const ::tl::expected<::rosa::hardware::CameraFrame,
                         ::rosa::Failure<::rosa::hardware::CaptureError, ::rosa::TransportError>>& domain);

::tl::expected<::rosa::Failure<::rosa::hardware::CaptureError, ::rosa::TransportError>, TransportFailure>
decodeCameraServiceCaptureFramesError(const ::rosa::hardware::grpc::CameraServiceCaptureFramesError& wire);
::rosa::hardware::grpc::CameraServiceCaptureFramesError encodeCameraServiceCaptureFramesError(
    const ::rosa::Failure<::rosa::hardware::CaptureError, ::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct CameraServiceCaptureFramesRequestArguments {
    ::std::string cameraId;
    ::std::vector<::std::string> streamIds;
};

::rosa::hardware::grpc::CameraServiceCaptureFramesRequest encodeCameraServiceCaptureFramesRequest(
    const CameraServiceCaptureFramesRequestArguments& domain);
::tl::expected<CameraServiceCaptureFramesRequestArguments, TransportFailure> decodeCameraServiceCaptureFramesRequest(
    const ::rosa::hardware::grpc::CameraServiceCaptureFramesRequest& wire);

::tl::expected<::tl::expected<::std::vector<::rosa::hardware::CameraFrame>,
                              ::rosa::Failure<::rosa::hardware::CaptureError, ::rosa::TransportError>>,
               TransportFailure>
decodeCameraServiceCaptureFramesResponse(const ::rosa::hardware::grpc::CameraServiceCaptureFramesResponse& wire);
::rosa::hardware::grpc::CameraServiceCaptureFramesResponse encodeCameraServiceCaptureFramesResponse(
    const ::tl::expected<::std::vector<::rosa::hardware::CameraFrame>,
                         ::rosa::Failure<::rosa::hardware::CaptureError, ::rosa::TransportError>>& domain);

::tl::expected<::rosa::Failure<::rosa::TransportError>, TransportFailure> decodeCameraServiceCloseError(
    const ::rosa::hardware::grpc::CameraServiceCloseError& wire);
::rosa::hardware::grpc::CameraServiceCloseError encodeCameraServiceCloseError(
    const ::rosa::Failure<::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct CameraServiceCloseRequestArguments {
    ::std::string cameraId;
};

::rosa::hardware::grpc::CameraServiceCloseRequest encodeCameraServiceCloseRequest(
    const CameraServiceCloseRequestArguments& domain);
::tl::expected<CameraServiceCloseRequestArguments, TransportFailure> decodeCameraServiceCloseRequest(
    const ::rosa::hardware::grpc::CameraServiceCloseRequest& wire);

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>, TransportFailure>
decodeCameraServiceCloseResponse(const ::rosa::hardware::grpc::CameraServiceCloseResponse& wire);
::rosa::hardware::grpc::CameraServiceCloseResponse encodeCameraServiceCloseResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>& domain);

::tl::expected<::rosa::Failure<::rosa::TransportError>, TransportFailure> decodeCameraServiceGetDeviceInfoError(
    const ::rosa::hardware::grpc::CameraServiceGetDeviceInfoError& wire);
::rosa::hardware::grpc::CameraServiceGetDeviceInfoError encodeCameraServiceGetDeviceInfoError(
    const ::rosa::Failure<::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct CameraServiceGetDeviceInfoRequestArguments {
    ::std::string cameraId;
};

::rosa::hardware::grpc::CameraServiceGetDeviceInfoRequest encodeCameraServiceGetDeviceInfoRequest(
    const CameraServiceGetDeviceInfoRequestArguments& domain);
::tl::expected<CameraServiceGetDeviceInfoRequestArguments, TransportFailure> decodeCameraServiceGetDeviceInfoRequest(
    const ::rosa::hardware::grpc::CameraServiceGetDeviceInfoRequest& wire);

::tl::expected<
    ::tl::expected<::tl::optional<::rosa::hardware::CameraDeviceInfo>, ::rosa::Failure<::rosa::TransportError>>,
    TransportFailure>
decodeCameraServiceGetDeviceInfoResponse(const ::rosa::hardware::grpc::CameraServiceGetDeviceInfoResponse& wire);
::rosa::hardware::grpc::CameraServiceGetDeviceInfoResponse encodeCameraServiceGetDeviceInfoResponse(
    const ::tl::expected<::tl::optional<::rosa::hardware::CameraDeviceInfo>, ::rosa::Failure<::rosa::TransportError>>&
        domain);

::tl::expected<::rosa::Failure<::rosa::TransportError>, TransportFailure> decodeCameraServiceGetStreamProfileError(
    const ::rosa::hardware::grpc::CameraServiceGetStreamProfileError& wire);
::rosa::hardware::grpc::CameraServiceGetStreamProfileError encodeCameraServiceGetStreamProfileError(
    const ::rosa::Failure<::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct CameraServiceGetStreamProfileRequestArguments {
    ::std::string cameraId;
    ::std::string streamId;
};

::rosa::hardware::grpc::CameraServiceGetStreamProfileRequest encodeCameraServiceGetStreamProfileRequest(
    const CameraServiceGetStreamProfileRequestArguments& domain);
::tl::expected<CameraServiceGetStreamProfileRequestArguments, TransportFailure>
decodeCameraServiceGetStreamProfileRequest(const ::rosa::hardware::grpc::CameraServiceGetStreamProfileRequest& wire);

::tl::expected<::tl::expected<::tl::optional<::rosa::hardware::StreamProfile>, ::rosa::Failure<::rosa::TransportError>>,
               TransportFailure>
decodeCameraServiceGetStreamProfileResponse(const ::rosa::hardware::grpc::CameraServiceGetStreamProfileResponse& wire);
::rosa::hardware::grpc::CameraServiceGetStreamProfileResponse encodeCameraServiceGetStreamProfileResponse(
    const ::tl::expected<::tl::optional<::rosa::hardware::StreamProfile>, ::rosa::Failure<::rosa::TransportError>>&
        domain);

::tl::expected<::rosa::Failure<::rosa::TransportError>, TransportFailure> decodeCameraServiceListCalibrationsError(
    const ::rosa::hardware::grpc::CameraServiceListCalibrationsError& wire);
::rosa::hardware::grpc::CameraServiceListCalibrationsError encodeCameraServiceListCalibrationsError(
    const ::rosa::Failure<::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct CameraServiceListCalibrationsRequestArguments {
    ::std::string cameraId;
};

::rosa::hardware::grpc::CameraServiceListCalibrationsRequest encodeCameraServiceListCalibrationsRequest(
    const CameraServiceListCalibrationsRequestArguments& domain);
::tl::expected<CameraServiceListCalibrationsRequestArguments, TransportFailure>
decodeCameraServiceListCalibrationsRequest(const ::rosa::hardware::grpc::CameraServiceListCalibrationsRequest& wire);

::tl::expected<
    ::tl::expected<::std::vector<::rosa::hardware::CameraCalibration>, ::rosa::Failure<::rosa::TransportError>>,
    TransportFailure>
decodeCameraServiceListCalibrationsResponse(const ::rosa::hardware::grpc::CameraServiceListCalibrationsResponse& wire);
::rosa::hardware::grpc::CameraServiceListCalibrationsResponse encodeCameraServiceListCalibrationsResponse(
    const ::tl::expected<::std::vector<::rosa::hardware::CameraCalibration>, ::rosa::Failure<::rosa::TransportError>>&
        domain);

::tl::expected<::rosa::Failure<::rosa::TransportError>, TransportFailure> decodeCameraServiceListCameraIdsError(
    const ::rosa::hardware::grpc::CameraServiceListCameraIdsError& wire);
::rosa::hardware::grpc::CameraServiceListCameraIdsError encodeCameraServiceListCameraIdsError(
    const ::rosa::Failure<::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct CameraServiceListCameraIdsRequestArguments {};

::rosa::hardware::grpc::CameraServiceListCameraIdsRequest encodeCameraServiceListCameraIdsRequest(
    const CameraServiceListCameraIdsRequestArguments&);
::tl::expected<CameraServiceListCameraIdsRequestArguments, TransportFailure> decodeCameraServiceListCameraIdsRequest(
    const ::rosa::hardware::grpc::CameraServiceListCameraIdsRequest&);

::tl::expected<::tl::expected<::std::vector<::std::string>, ::rosa::Failure<::rosa::TransportError>>, TransportFailure>
decodeCameraServiceListCameraIdsResponse(const ::rosa::hardware::grpc::CameraServiceListCameraIdsResponse& wire);
::rosa::hardware::grpc::CameraServiceListCameraIdsResponse encodeCameraServiceListCameraIdsResponse(
    const ::tl::expected<::std::vector<::std::string>, ::rosa::Failure<::rosa::TransportError>>& domain);

::tl::expected<::rosa::Failure<::rosa::TransportError>, TransportFailure> decodeCameraServiceListCamerasError(
    const ::rosa::hardware::grpc::CameraServiceListCamerasError& wire);
::rosa::hardware::grpc::CameraServiceListCamerasError encodeCameraServiceListCamerasError(
    const ::rosa::Failure<::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct CameraServiceListCamerasRequestArguments {};

::rosa::hardware::grpc::CameraServiceListCamerasRequest encodeCameraServiceListCamerasRequest(
    const CameraServiceListCamerasRequestArguments&);
::tl::expected<CameraServiceListCamerasRequestArguments, TransportFailure> decodeCameraServiceListCamerasRequest(
    const ::rosa::hardware::grpc::CameraServiceListCamerasRequest&);

::tl::expected<
    ::tl::expected<::std::vector<::rosa::hardware::CameraDeviceInfo>, ::rosa::Failure<::rosa::TransportError>>,
    TransportFailure>
decodeCameraServiceListCamerasResponse(const ::rosa::hardware::grpc::CameraServiceListCamerasResponse& wire);
::rosa::hardware::grpc::CameraServiceListCamerasResponse encodeCameraServiceListCamerasResponse(
    const ::tl::expected<::std::vector<::rosa::hardware::CameraDeviceInfo>, ::rosa::Failure<::rosa::TransportError>>&
        domain);

::tl::expected<::rosa::Failure<::rosa::TransportError>, TransportFailure>
decodeCameraServiceListSupportedStreamProfilesError(
    const ::rosa::hardware::grpc::CameraServiceListSupportedStreamProfilesError& wire);
::rosa::hardware::grpc::CameraServiceListSupportedStreamProfilesError
encodeCameraServiceListSupportedStreamProfilesError(const ::rosa::Failure<::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct CameraServiceListSupportedStreamProfilesRequestArguments {
    ::std::string cameraId;
};

::rosa::hardware::grpc::CameraServiceListSupportedStreamProfilesRequest
encodeCameraServiceListSupportedStreamProfilesRequest(
    const CameraServiceListSupportedStreamProfilesRequestArguments& domain);
::tl::expected<CameraServiceListSupportedStreamProfilesRequestArguments, TransportFailure>
decodeCameraServiceListSupportedStreamProfilesRequest(
    const ::rosa::hardware::grpc::CameraServiceListSupportedStreamProfilesRequest& wire);

::tl::expected<::tl::expected<::std::vector<::rosa::hardware::StreamProfile>, ::rosa::Failure<::rosa::TransportError>>,
               TransportFailure>
decodeCameraServiceListSupportedStreamProfilesResponse(
    const ::rosa::hardware::grpc::CameraServiceListSupportedStreamProfilesResponse& wire);
::rosa::hardware::grpc::CameraServiceListSupportedStreamProfilesResponse
encodeCameraServiceListSupportedStreamProfilesResponse(
    const ::tl::expected<::std::vector<::rosa::hardware::StreamProfile>, ::rosa::Failure<::rosa::TransportError>>&
        domain);

::tl::expected<::rosa::Issue<::rosa::TransportError>, TransportFailure> decodeCameraServiceObserveCalibrationIssue(
    const ::rosa::hardware::grpc::CameraServiceObserveCalibrationIssue& wire);
::rosa::hardware::grpc::CameraServiceObserveCalibrationIssue encodeCameraServiceObserveCalibrationIssue(
    const ::rosa::Issue<::rosa::TransportError>& domain);

::tl::expected<::rosa::StateSnapshot<::rosa::hardware::CameraCalibration, ::rosa::Issue<::rosa::TransportError>>,
               TransportFailure>
decodeCameraServiceObserveCalibrationNotification(
    const ::rosa::hardware::grpc::CameraServiceObserveCalibrationNotification& wire);
::rosa::hardware::grpc::CameraServiceObserveCalibrationNotification
encodeCameraServiceObserveCalibrationNotificationCurrent(const ::rosa::hardware::CameraCalibration& domain);
::rosa::hardware::grpc::CameraServiceObserveCalibrationNotification
encodeCameraServiceObserveCalibrationNotificationStale(const ::rosa::hardware::CameraCalibration& last,
                                                       const ::rosa::Issue<::rosa::TransportError>& issue);
::rosa::hardware::grpc::CameraServiceObserveCalibrationNotification
encodeCameraServiceObserveCalibrationNotificationUnavailable(const ::rosa::Issue<::rosa::TransportError>& issue);

/// The Domain parameters of one RPC request.
struct CameraServiceObserveCalibrationRequestArguments {
    ::std::string cameraId;
    ::std::string streamId;
};

::rosa::hardware::grpc::CameraServiceObserveCalibrationRequest encodeCameraServiceObserveCalibrationRequest(
    const CameraServiceObserveCalibrationRequestArguments& domain);
::tl::expected<CameraServiceObserveCalibrationRequestArguments, TransportFailure>
decodeCameraServiceObserveCalibrationRequest(
    const ::rosa::hardware::grpc::CameraServiceObserveCalibrationRequest& wire);

::tl::expected<::rosa::Issue<::rosa::TransportError>, TransportFailure> decodeCameraServiceObserveStatusIssue(
    const ::rosa::hardware::grpc::CameraServiceObserveStatusIssue& wire);
::rosa::hardware::grpc::CameraServiceObserveStatusIssue encodeCameraServiceObserveStatusIssue(
    const ::rosa::Issue<::rosa::TransportError>& domain);

::tl::expected<::rosa::StateSnapshot<::rosa::hardware::CameraStatus, ::rosa::Issue<::rosa::TransportError>>,
               TransportFailure>
decodeCameraServiceObserveStatusNotification(
    const ::rosa::hardware::grpc::CameraServiceObserveStatusNotification& wire);
::rosa::hardware::grpc::CameraServiceObserveStatusNotification encodeCameraServiceObserveStatusNotificationCurrent(
    const ::rosa::hardware::CameraStatus& domain);
::rosa::hardware::grpc::CameraServiceObserveStatusNotification encodeCameraServiceObserveStatusNotificationStale(
    const ::rosa::hardware::CameraStatus& last, const ::rosa::Issue<::rosa::TransportError>& issue);
::rosa::hardware::grpc::CameraServiceObserveStatusNotification encodeCameraServiceObserveStatusNotificationUnavailable(
    const ::rosa::Issue<::rosa::TransportError>& issue);

/// The Domain parameters of one RPC request.
struct CameraServiceObserveStatusRequestArguments {
    ::std::string cameraId;
};

::rosa::hardware::grpc::CameraServiceObserveStatusRequest encodeCameraServiceObserveStatusRequest(
    const CameraServiceObserveStatusRequestArguments& domain);
::tl::expected<CameraServiceObserveStatusRequestArguments, TransportFailure> decodeCameraServiceObserveStatusRequest(
    const ::rosa::hardware::grpc::CameraServiceObserveStatusRequest& wire);

::tl::expected<::rosa::Issue<::rosa::TransportError>, TransportFailure> decodeCameraServiceObserveStreamSettingsIssue(
    const ::rosa::hardware::grpc::CameraServiceObserveStreamSettingsIssue& wire);
::rosa::hardware::grpc::CameraServiceObserveStreamSettingsIssue encodeCameraServiceObserveStreamSettingsIssue(
    const ::rosa::Issue<::rosa::TransportError>& domain);

::tl::expected<::rosa::StateSnapshot<::rosa::hardware::StreamSettings, ::rosa::Issue<::rosa::TransportError>>,
               TransportFailure>
decodeCameraServiceObserveStreamSettingsNotification(
    const ::rosa::hardware::grpc::CameraServiceObserveStreamSettingsNotification& wire);
::rosa::hardware::grpc::CameraServiceObserveStreamSettingsNotification
encodeCameraServiceObserveStreamSettingsNotificationCurrent(const ::rosa::hardware::StreamSettings& domain);
::rosa::hardware::grpc::CameraServiceObserveStreamSettingsNotification
encodeCameraServiceObserveStreamSettingsNotificationStale(const ::rosa::hardware::StreamSettings& last,
                                                          const ::rosa::Issue<::rosa::TransportError>& issue);
::rosa::hardware::grpc::CameraServiceObserveStreamSettingsNotification
encodeCameraServiceObserveStreamSettingsNotificationUnavailable(const ::rosa::Issue<::rosa::TransportError>& issue);

/// The Domain parameters of one RPC request.
struct CameraServiceObserveStreamSettingsRequestArguments {
    ::std::string cameraId;
    ::std::string streamId;
};

::rosa::hardware::grpc::CameraServiceObserveStreamSettingsRequest encodeCameraServiceObserveStreamSettingsRequest(
    const CameraServiceObserveStreamSettingsRequestArguments& domain);
::tl::expected<CameraServiceObserveStreamSettingsRequestArguments, TransportFailure>
decodeCameraServiceObserveStreamSettingsRequest(
    const ::rosa::hardware::grpc::CameraServiceObserveStreamSettingsRequest& wire);

::tl::expected<::rosa::Failure<::rosa::hardware::CameraControlError, ::rosa::TransportError>, TransportFailure>
decodeCameraServiceOpenError(const ::rosa::hardware::grpc::CameraServiceOpenError& wire);
::rosa::hardware::grpc::CameraServiceOpenError encodeCameraServiceOpenError(
    const ::rosa::Failure<::rosa::hardware::CameraControlError, ::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct CameraServiceOpenRequestArguments {
    ::std::string cameraId;
};

::rosa::hardware::grpc::CameraServiceOpenRequest encodeCameraServiceOpenRequest(
    const CameraServiceOpenRequestArguments& domain);
::tl::expected<CameraServiceOpenRequestArguments, TransportFailure> decodeCameraServiceOpenRequest(
    const ::rosa::hardware::grpc::CameraServiceOpenRequest& wire);

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::hardware::CameraControlError, ::rosa::TransportError>>,
               TransportFailure>
decodeCameraServiceOpenResponse(const ::rosa::hardware::grpc::CameraServiceOpenResponse& wire);
::rosa::hardware::grpc::CameraServiceOpenResponse encodeCameraServiceOpenResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::hardware::CameraControlError, ::rosa::TransportError>>& domain);

::tl::expected<::rosa::Failure<::rosa::hardware::CalibrationError, ::rosa::TransportError>, TransportFailure>
decodeCameraServiceSetCalibrationError(const ::rosa::hardware::grpc::CameraServiceSetCalibrationError& wire);
::rosa::hardware::grpc::CameraServiceSetCalibrationError encodeCameraServiceSetCalibrationError(
    const ::rosa::Failure<::rosa::hardware::CalibrationError, ::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct CameraServiceSetCalibrationRequestArguments {
    ::std::string cameraId;
    ::rosa::hardware::CameraCalibration calibration;
};

::rosa::hardware::grpc::CameraServiceSetCalibrationRequest encodeCameraServiceSetCalibrationRequest(
    const CameraServiceSetCalibrationRequestArguments& domain);
::tl::expected<CameraServiceSetCalibrationRequestArguments, TransportFailure> decodeCameraServiceSetCalibrationRequest(
    const ::rosa::hardware::grpc::CameraServiceSetCalibrationRequest& wire);

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::hardware::CalibrationError, ::rosa::TransportError>>,
               TransportFailure>
decodeCameraServiceSetCalibrationResponse(const ::rosa::hardware::grpc::CameraServiceSetCalibrationResponse& wire);
::rosa::hardware::grpc::CameraServiceSetCalibrationResponse encodeCameraServiceSetCalibrationResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::hardware::CalibrationError, ::rosa::TransportError>>& domain);

::tl::expected<::rosa::Failure<::rosa::hardware::StreamProfileError, ::rosa::TransportError>, TransportFailure>
decodeCameraServiceSetStreamProfileError(const ::rosa::hardware::grpc::CameraServiceSetStreamProfileError& wire);
::rosa::hardware::grpc::CameraServiceSetStreamProfileError encodeCameraServiceSetStreamProfileError(
    const ::rosa::Failure<::rosa::hardware::StreamProfileError, ::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct CameraServiceSetStreamProfileRequestArguments {
    ::std::string cameraId;
    ::rosa::hardware::StreamProfile profile;
};

::rosa::hardware::grpc::CameraServiceSetStreamProfileRequest encodeCameraServiceSetStreamProfileRequest(
    const CameraServiceSetStreamProfileRequestArguments& domain);
::tl::expected<CameraServiceSetStreamProfileRequestArguments, TransportFailure>
decodeCameraServiceSetStreamProfileRequest(const ::rosa::hardware::grpc::CameraServiceSetStreamProfileRequest& wire);

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::hardware::StreamProfileError, ::rosa::TransportError>>,
               TransportFailure>
decodeCameraServiceSetStreamProfileResponse(const ::rosa::hardware::grpc::CameraServiceSetStreamProfileResponse& wire);
::rosa::hardware::grpc::CameraServiceSetStreamProfileResponse encodeCameraServiceSetStreamProfileResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::hardware::StreamProfileError, ::rosa::TransportError>>& domain);

::tl::expected<::rosa::Failure<::rosa::hardware::StreamSettingsError, ::rosa::TransportError>, TransportFailure>
decodeCameraServiceSetStreamSettingsError(const ::rosa::hardware::grpc::CameraServiceSetStreamSettingsError& wire);
::rosa::hardware::grpc::CameraServiceSetStreamSettingsError encodeCameraServiceSetStreamSettingsError(
    const ::rosa::Failure<::rosa::hardware::StreamSettingsError, ::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct CameraServiceSetStreamSettingsRequestArguments {
    ::std::string cameraId;
    ::rosa::hardware::StreamSettings settings;
};

::rosa::hardware::grpc::CameraServiceSetStreamSettingsRequest encodeCameraServiceSetStreamSettingsRequest(
    const CameraServiceSetStreamSettingsRequestArguments& domain);
::tl::expected<CameraServiceSetStreamSettingsRequestArguments, TransportFailure>
decodeCameraServiceSetStreamSettingsRequest(const ::rosa::hardware::grpc::CameraServiceSetStreamSettingsRequest& wire);

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::hardware::StreamSettingsError, ::rosa::TransportError>>,
               TransportFailure>
decodeCameraServiceSetStreamSettingsResponse(
    const ::rosa::hardware::grpc::CameraServiceSetStreamSettingsResponse& wire);
::rosa::hardware::grpc::CameraServiceSetStreamSettingsResponse encodeCameraServiceSetStreamSettingsResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::hardware::StreamSettingsError, ::rosa::TransportError>>& domain);

::tl::expected<::rosa::Failure<::rosa::hardware::StreamControlError, ::rosa::TransportError>, TransportFailure>
decodeCameraServiceStartStreamsError(const ::rosa::hardware::grpc::CameraServiceStartStreamsError& wire);
::rosa::hardware::grpc::CameraServiceStartStreamsError encodeCameraServiceStartStreamsError(
    const ::rosa::Failure<::rosa::hardware::StreamControlError, ::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct CameraServiceStartStreamsRequestArguments {
    ::std::string cameraId;
    ::std::vector<::std::string> streamIds;
};

::rosa::hardware::grpc::CameraServiceStartStreamsRequest encodeCameraServiceStartStreamsRequest(
    const CameraServiceStartStreamsRequestArguments& domain);
::tl::expected<CameraServiceStartStreamsRequestArguments, TransportFailure> decodeCameraServiceStartStreamsRequest(
    const ::rosa::hardware::grpc::CameraServiceStartStreamsRequest& wire);

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::hardware::StreamControlError, ::rosa::TransportError>>,
               TransportFailure>
decodeCameraServiceStartStreamsResponse(const ::rosa::hardware::grpc::CameraServiceStartStreamsResponse& wire);
::rosa::hardware::grpc::CameraServiceStartStreamsResponse encodeCameraServiceStartStreamsResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::hardware::StreamControlError, ::rosa::TransportError>>& domain);

::tl::expected<::rosa::Failure<::rosa::TransportError>, TransportFailure> decodeCameraServiceStopAllStreamsError(
    const ::rosa::hardware::grpc::CameraServiceStopAllStreamsError& wire);
::rosa::hardware::grpc::CameraServiceStopAllStreamsError encodeCameraServiceStopAllStreamsError(
    const ::rosa::Failure<::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct CameraServiceStopAllStreamsRequestArguments {
    ::std::string cameraId;
};

::rosa::hardware::grpc::CameraServiceStopAllStreamsRequest encodeCameraServiceStopAllStreamsRequest(
    const CameraServiceStopAllStreamsRequestArguments& domain);
::tl::expected<CameraServiceStopAllStreamsRequestArguments, TransportFailure> decodeCameraServiceStopAllStreamsRequest(
    const ::rosa::hardware::grpc::CameraServiceStopAllStreamsRequest& wire);

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>, TransportFailure>
decodeCameraServiceStopAllStreamsResponse(const ::rosa::hardware::grpc::CameraServiceStopAllStreamsResponse& wire);
::rosa::hardware::grpc::CameraServiceStopAllStreamsResponse encodeCameraServiceStopAllStreamsResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>& domain);

::tl::expected<::rosa::Failure<::rosa::TransportError>, TransportFailure> decodeCameraServiceStopStreamsError(
    const ::rosa::hardware::grpc::CameraServiceStopStreamsError& wire);
::rosa::hardware::grpc::CameraServiceStopStreamsError encodeCameraServiceStopStreamsError(
    const ::rosa::Failure<::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct CameraServiceStopStreamsRequestArguments {
    ::std::string cameraId;
    ::std::vector<::std::string> streamIds;
};

::rosa::hardware::grpc::CameraServiceStopStreamsRequest encodeCameraServiceStopStreamsRequest(
    const CameraServiceStopStreamsRequestArguments& domain);
::tl::expected<CameraServiceStopStreamsRequestArguments, TransportFailure> decodeCameraServiceStopStreamsRequest(
    const ::rosa::hardware::grpc::CameraServiceStopStreamsRequest& wire);

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>, TransportFailure>
decodeCameraServiceStopStreamsResponse(const ::rosa::hardware::grpc::CameraServiceStopStreamsResponse& wire);
::rosa::hardware::grpc::CameraServiceStopStreamsResponse encodeCameraServiceStopStreamsResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>& domain);

::tl::expected<::rosa::Issue<::rosa::TransportError>, TransportFailure> decodeCameraServiceStreamFramesIssue(
    const ::rosa::hardware::grpc::CameraServiceStreamFramesIssue& wire);
::rosa::hardware::grpc::CameraServiceStreamFramesIssue encodeCameraServiceStreamFramesIssue(
    const ::rosa::Issue<::rosa::TransportError>& domain);

::tl::expected<::tl::expected<::rosa::hardware::CameraFrame, ::rosa::Issue<::rosa::TransportError>>, TransportFailure>
decodeCameraServiceStreamFramesNotification(const ::rosa::hardware::grpc::CameraServiceStreamFramesNotification& wire);
bool is_CameraServiceStreamFramesNotification_gap(
    const ::rosa::hardware::grpc::CameraServiceStreamFramesNotification& wire);
::rosa::hardware::grpc::CameraServiceStreamFramesNotification encodeCameraServiceStreamFramesNotificationEvent(
    const ::rosa::hardware::CameraFrame& domain);
::rosa::hardware::grpc::CameraServiceStreamFramesNotification
encodeCameraServiceStreamFramesNotificationDiscontinuity();
::rosa::hardware::grpc::CameraServiceStreamFramesNotification encodeCameraServiceStreamFramesNotificationIssue(
    const ::rosa::Issue<::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct CameraServiceStreamFramesRequestArguments {
    ::std::string cameraId;
    ::std::string streamId;
};

::rosa::hardware::grpc::CameraServiceStreamFramesRequest encodeCameraServiceStreamFramesRequest(
    const CameraServiceStreamFramesRequestArguments& domain);
::tl::expected<CameraServiceStreamFramesRequestArguments, TransportFailure> decodeCameraServiceStreamFramesRequest(
    const ::rosa::hardware::grpc::CameraServiceStreamFramesRequest& wire);

::tl::expected<::rosa::hardware::CameraStatus, TransportFailure> decodeCameraStatus(
    const ::rosa::hardware::grpc::CameraStatus& wire);
::rosa::hardware::grpc::CameraStatus encodeCameraStatus(const ::rosa::hardware::CameraStatus& domain);

::tl::expected<::rosa::hardware::ChassisDeviceInfo, TransportFailure> decodeChassisDeviceInfo(
    const ::rosa::hardware::grpc::ChassisDeviceInfo& wire);
::rosa::hardware::grpc::ChassisDeviceInfo encodeChassisDeviceInfo(const ::rosa::hardware::ChassisDeviceInfo& domain);

::tl::expected<::rosa::Failure<::rosa::hardware::DriveError, ::rosa::TransportError>, TransportFailure>
decodeChassisDriveError(const ::rosa::hardware::grpc::ChassisDriveError& wire);
::rosa::hardware::grpc::ChassisDriveError encodeChassisDriveError(
    const ::rosa::Failure<::rosa::hardware::DriveError, ::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct ChassisDriveRequestArguments {
    ::rosa::hardware::ChassisVelocity velocity;
    ::tl::optional<::std::chrono::duration<int64_t, ::std::nano>> watchdogTimeout;
};

::rosa::hardware::grpc::ChassisDriveRequest encodeChassisDriveRequest(const ChassisDriveRequestArguments& domain);
::tl::expected<ChassisDriveRequestArguments, TransportFailure> decodeChassisDriveRequest(
    const ::rosa::hardware::grpc::ChassisDriveRequest& wire);

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::hardware::DriveError, ::rosa::TransportError>>,
               TransportFailure>
decodeChassisDriveResponse(const ::rosa::hardware::grpc::ChassisDriveResponse& wire);
::rosa::hardware::grpc::ChassisDriveResponse encodeChassisDriveResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::hardware::DriveError, ::rosa::TransportError>>& domain);

::tl::expected<::rosa::Failure<::rosa::hardware::FreeDriveError, ::rosa::TransportError>, TransportFailure>
decodeChassisEnterFreeDriveError(const ::rosa::hardware::grpc::ChassisEnterFreeDriveError& wire);
::rosa::hardware::grpc::ChassisEnterFreeDriveError encodeChassisEnterFreeDriveError(
    const ::rosa::Failure<::rosa::hardware::FreeDriveError, ::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct ChassisEnterFreeDriveRequestArguments {};

::rosa::hardware::grpc::ChassisEnterFreeDriveRequest encodeChassisEnterFreeDriveRequest(
    const ChassisEnterFreeDriveRequestArguments&);
::tl::expected<ChassisEnterFreeDriveRequestArguments, TransportFailure> decodeChassisEnterFreeDriveRequest(
    const ::rosa::hardware::grpc::ChassisEnterFreeDriveRequest&);

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::hardware::FreeDriveError, ::rosa::TransportError>>,
               TransportFailure>
decodeChassisEnterFreeDriveResponse(const ::rosa::hardware::grpc::ChassisEnterFreeDriveResponse& wire);
::rosa::hardware::grpc::ChassisEnterFreeDriveResponse encodeChassisEnterFreeDriveResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::hardware::FreeDriveError, ::rosa::TransportError>>& domain);

::tl::expected<::rosa::Failure<::rosa::TransportError>, TransportFailure> decodeChassisEstopError(
    const ::rosa::hardware::grpc::ChassisEstopError& wire);
::rosa::hardware::grpc::ChassisEstopError encodeChassisEstopError(
    const ::rosa::Failure<::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct ChassisEstopRequestArguments {};

::rosa::hardware::grpc::ChassisEstopRequest encodeChassisEstopRequest(const ChassisEstopRequestArguments&);
::tl::expected<ChassisEstopRequestArguments, TransportFailure> decodeChassisEstopRequest(
    const ::rosa::hardware::grpc::ChassisEstopRequest&);

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>, TransportFailure>
decodeChassisEstopResponse(const ::rosa::hardware::grpc::ChassisEstopResponse& wire);
::rosa::hardware::grpc::ChassisEstopResponse encodeChassisEstopResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>& domain);

::tl::expected<::rosa::Failure<::rosa::TransportError>, TransportFailure> decodeChassisGetDeviceInfoError(
    const ::rosa::hardware::grpc::ChassisGetDeviceInfoError& wire);
::rosa::hardware::grpc::ChassisGetDeviceInfoError encodeChassisGetDeviceInfoError(
    const ::rosa::Failure<::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct ChassisGetDeviceInfoRequestArguments {};

::rosa::hardware::grpc::ChassisGetDeviceInfoRequest encodeChassisGetDeviceInfoRequest(
    const ChassisGetDeviceInfoRequestArguments&);
::tl::expected<ChassisGetDeviceInfoRequestArguments, TransportFailure> decodeChassisGetDeviceInfoRequest(
    const ::rosa::hardware::grpc::ChassisGetDeviceInfoRequest&);

::tl::expected<::tl::expected<::rosa::hardware::ChassisDeviceInfo, ::rosa::Failure<::rosa::TransportError>>,
               TransportFailure>
decodeChassisGetDeviceInfoResponse(const ::rosa::hardware::grpc::ChassisGetDeviceInfoResponse& wire);
::rosa::hardware::grpc::ChassisGetDeviceInfoResponse encodeChassisGetDeviceInfoResponse(
    const ::tl::expected<::rosa::hardware::ChassisDeviceInfo, ::rosa::Failure<::rosa::TransportError>>& domain);

::tl::expected<::rosa::Issue<::rosa::TransportError>, TransportFailure> decodeChassisObserveOdometryIssue(
    const ::rosa::hardware::grpc::ChassisObserveOdometryIssue& wire);
::rosa::hardware::grpc::ChassisObserveOdometryIssue encodeChassisObserveOdometryIssue(
    const ::rosa::Issue<::rosa::TransportError>& domain);

::tl::expected<::rosa::StateSnapshot<::rosa::hardware::Odometry, ::rosa::Issue<::rosa::TransportError>>,
               TransportFailure>
decodeChassisObserveOdometryNotification(const ::rosa::hardware::grpc::ChassisObserveOdometryNotification& wire);
::rosa::hardware::grpc::ChassisObserveOdometryNotification encodeChassisObserveOdometryNotificationCurrent(
    const ::rosa::hardware::Odometry& domain);
::rosa::hardware::grpc::ChassisObserveOdometryNotification encodeChassisObserveOdometryNotificationStale(
    const ::rosa::hardware::Odometry& last, const ::rosa::Issue<::rosa::TransportError>& issue);
::rosa::hardware::grpc::ChassisObserveOdometryNotification encodeChassisObserveOdometryNotificationUnavailable(
    const ::rosa::Issue<::rosa::TransportError>& issue);

/// The Domain parameters of one RPC request.
struct ChassisObserveOdometryRequestArguments {};

::rosa::hardware::grpc::ChassisObserveOdometryRequest encodeChassisObserveOdometryRequest(
    const ChassisObserveOdometryRequestArguments&);
::tl::expected<ChassisObserveOdometryRequestArguments, TransportFailure> decodeChassisObserveOdometryRequest(
    const ::rosa::hardware::grpc::ChassisObserveOdometryRequest&);

::tl::expected<::rosa::Issue<::rosa::TransportError>, TransportFailure> decodeChassisObserveStatusIssue(
    const ::rosa::hardware::grpc::ChassisObserveStatusIssue& wire);
::rosa::hardware::grpc::ChassisObserveStatusIssue encodeChassisObserveStatusIssue(
    const ::rosa::Issue<::rosa::TransportError>& domain);

::tl::expected<::rosa::StateSnapshot<::rosa::hardware::ChassisStatus, ::rosa::Issue<::rosa::TransportError>>,
               TransportFailure>
decodeChassisObserveStatusNotification(const ::rosa::hardware::grpc::ChassisObserveStatusNotification& wire);
::rosa::hardware::grpc::ChassisObserveStatusNotification encodeChassisObserveStatusNotificationCurrent(
    const ::rosa::hardware::ChassisStatus& domain);
::rosa::hardware::grpc::ChassisObserveStatusNotification encodeChassisObserveStatusNotificationStale(
    const ::rosa::hardware::ChassisStatus& last, const ::rosa::Issue<::rosa::TransportError>& issue);
::rosa::hardware::grpc::ChassisObserveStatusNotification encodeChassisObserveStatusNotificationUnavailable(
    const ::rosa::Issue<::rosa::TransportError>& issue);

/// The Domain parameters of one RPC request.
struct ChassisObserveStatusRequestArguments {};

::rosa::hardware::grpc::ChassisObserveStatusRequest encodeChassisObserveStatusRequest(
    const ChassisObserveStatusRequestArguments&);
::tl::expected<ChassisObserveStatusRequestArguments, TransportFailure> decodeChassisObserveStatusRequest(
    const ::rosa::hardware::grpc::ChassisObserveStatusRequest&);

::tl::expected<::rosa::Failure<::rosa::hardware::ParkError, ::rosa::TransportError>, TransportFailure>
decodeChassisParkError(const ::rosa::hardware::grpc::ChassisParkError& wire);
::rosa::hardware::grpc::ChassisParkError encodeChassisParkError(
    const ::rosa::Failure<::rosa::hardware::ParkError, ::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct ChassisParkRequestArguments {};

::rosa::hardware::grpc::ChassisParkRequest encodeChassisParkRequest(const ChassisParkRequestArguments&);
::tl::expected<ChassisParkRequestArguments, TransportFailure> decodeChassisParkRequest(
    const ::rosa::hardware::grpc::ChassisParkRequest&);

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::hardware::ParkError, ::rosa::TransportError>>,
               TransportFailure>
decodeChassisParkResponse(const ::rosa::hardware::grpc::ChassisParkResponse& wire);
::rosa::hardware::grpc::ChassisParkResponse encodeChassisParkResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::hardware::ParkError, ::rosa::TransportError>>& domain);

::tl::expected<::rosa::Failure<::rosa::hardware::ResetEstopError, ::rosa::TransportError>, TransportFailure>
decodeChassisResetEstopError(const ::rosa::hardware::grpc::ChassisResetEstopError& wire);
::rosa::hardware::grpc::ChassisResetEstopError encodeChassisResetEstopError(
    const ::rosa::Failure<::rosa::hardware::ResetEstopError, ::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct ChassisResetEstopRequestArguments {};

::rosa::hardware::grpc::ChassisResetEstopRequest encodeChassisResetEstopRequest(
    const ChassisResetEstopRequestArguments&);
::tl::expected<ChassisResetEstopRequestArguments, TransportFailure> decodeChassisResetEstopRequest(
    const ::rosa::hardware::grpc::ChassisResetEstopRequest&);

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::hardware::ResetEstopError, ::rosa::TransportError>>,
               TransportFailure>
decodeChassisResetEstopResponse(const ::rosa::hardware::grpc::ChassisResetEstopResponse& wire);
::rosa::hardware::grpc::ChassisResetEstopResponse encodeChassisResetEstopResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::hardware::ResetEstopError, ::rosa::TransportError>>& domain);

::tl::expected<::rosa::Failure<::rosa::hardware::ResetOdometryError, ::rosa::TransportError>, TransportFailure>
decodeChassisResetOdometryError(const ::rosa::hardware::grpc::ChassisResetOdometryError& wire);
::rosa::hardware::grpc::ChassisResetOdometryError encodeChassisResetOdometryError(
    const ::rosa::Failure<::rosa::hardware::ResetOdometryError, ::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct ChassisResetOdometryRequestArguments {
    ::tl::optional<::rosa::geometry::Pose> newPose;
};

::rosa::hardware::grpc::ChassisResetOdometryRequest encodeChassisResetOdometryRequest(
    const ChassisResetOdometryRequestArguments& domain);
::tl::expected<ChassisResetOdometryRequestArguments, TransportFailure> decodeChassisResetOdometryRequest(
    const ::rosa::hardware::grpc::ChassisResetOdometryRequest& wire);

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::hardware::ResetOdometryError, ::rosa::TransportError>>,
               TransportFailure>
decodeChassisResetOdometryResponse(const ::rosa::hardware::grpc::ChassisResetOdometryResponse& wire);
::rosa::hardware::grpc::ChassisResetOdometryResponse encodeChassisResetOdometryResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::hardware::ResetOdometryError, ::rosa::TransportError>>& domain);

::tl::expected<::rosa::hardware::ChassisStatus, TransportFailure> decodeChassisStatus(
    const ::rosa::hardware::grpc::ChassisStatus& wire);
::rosa::hardware::grpc::ChassisStatus encodeChassisStatus(const ::rosa::hardware::ChassisStatus& domain);

::tl::expected<::rosa::Failure<::rosa::TransportError>, TransportFailure> decodeChassisStopError(
    const ::rosa::hardware::grpc::ChassisStopError& wire);
::rosa::hardware::grpc::ChassisStopError encodeChassisStopError(const ::rosa::Failure<::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct ChassisStopRequestArguments {};

::rosa::hardware::grpc::ChassisStopRequest encodeChassisStopRequest(const ChassisStopRequestArguments&);
::tl::expected<ChassisStopRequestArguments, TransportFailure> decodeChassisStopRequest(
    const ::rosa::hardware::grpc::ChassisStopRequest&);

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>, TransportFailure>
decodeChassisStopResponse(const ::rosa::hardware::grpc::ChassisStopResponse& wire);
::rosa::hardware::grpc::ChassisStopResponse encodeChassisStopResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>& domain);

::tl::expected<::rosa::hardware::ChassisVelocity, TransportFailure> decodeChassisVelocity(
    const ::rosa::hardware::grpc::ChassisVelocity& wire);
::rosa::hardware::grpc::ChassisVelocity encodeChassisVelocity(const ::rosa::hardware::ChassisVelocity& domain);

::tl::expected<::rosa::hardware::ImuDeviceInfo, TransportFailure> decodeImuDeviceInfo(
    const ::rosa::hardware::grpc::ImuDeviceInfo& wire);
::rosa::hardware::grpc::ImuDeviceInfo encodeImuDeviceInfo(const ::rosa::hardware::ImuDeviceInfo& domain);

::tl::expected<::rosa::hardware::ImuMeasurement, TransportFailure> decodeImuMeasurement(
    const ::rosa::hardware::grpc::ImuMeasurement& wire);
::rosa::hardware::grpc::ImuMeasurement encodeImuMeasurement(const ::rosa::hardware::ImuMeasurement& domain);

::tl::expected<::rosa::Failure<::rosa::hardware::ImuCalibrationError, ::rosa::TransportError>, TransportFailure>
decodeImuSensorServiceCalibrateZeroBiasError(
    const ::rosa::hardware::grpc::ImuSensorServiceCalibrateZeroBiasError& wire);
::rosa::hardware::grpc::ImuSensorServiceCalibrateZeroBiasError encodeImuSensorServiceCalibrateZeroBiasError(
    const ::rosa::Failure<::rosa::hardware::ImuCalibrationError, ::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct ImuSensorServiceCalibrateZeroBiasRequestArguments {
    ::std::string sensorId;
    ::std::chrono::duration<int64_t, ::std::nano> duration;
};

::rosa::hardware::grpc::ImuSensorServiceCalibrateZeroBiasRequest encodeImuSensorServiceCalibrateZeroBiasRequest(
    const ImuSensorServiceCalibrateZeroBiasRequestArguments& domain);
::tl::expected<ImuSensorServiceCalibrateZeroBiasRequestArguments, TransportFailure>
decodeImuSensorServiceCalibrateZeroBiasRequest(
    const ::rosa::hardware::grpc::ImuSensorServiceCalibrateZeroBiasRequest& wire);

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::hardware::ImuCalibrationError, ::rosa::TransportError>>,
               TransportFailure>
decodeImuSensorServiceCalibrateZeroBiasResponse(
    const ::rosa::hardware::grpc::ImuSensorServiceCalibrateZeroBiasResponse& wire);
::rosa::hardware::grpc::ImuSensorServiceCalibrateZeroBiasResponse encodeImuSensorServiceCalibrateZeroBiasResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::hardware::ImuCalibrationError, ::rosa::TransportError>>& domain);

::tl::expected<::rosa::Failure<::rosa::TransportError>, TransportFailure> decodeImuSensorServiceGetDeviceInfoError(
    const ::rosa::hardware::grpc::ImuSensorServiceGetDeviceInfoError& wire);
::rosa::hardware::grpc::ImuSensorServiceGetDeviceInfoError encodeImuSensorServiceGetDeviceInfoError(
    const ::rosa::Failure<::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct ImuSensorServiceGetDeviceInfoRequestArguments {
    ::std::string sensorId;
};

::rosa::hardware::grpc::ImuSensorServiceGetDeviceInfoRequest encodeImuSensorServiceGetDeviceInfoRequest(
    const ImuSensorServiceGetDeviceInfoRequestArguments& domain);
::tl::expected<ImuSensorServiceGetDeviceInfoRequestArguments, TransportFailure>
decodeImuSensorServiceGetDeviceInfoRequest(const ::rosa::hardware::grpc::ImuSensorServiceGetDeviceInfoRequest& wire);

::tl::expected<::tl::expected<::tl::optional<::rosa::hardware::ImuDeviceInfo>, ::rosa::Failure<::rosa::TransportError>>,
               TransportFailure>
decodeImuSensorServiceGetDeviceInfoResponse(const ::rosa::hardware::grpc::ImuSensorServiceGetDeviceInfoResponse& wire);
::rosa::hardware::grpc::ImuSensorServiceGetDeviceInfoResponse encodeImuSensorServiceGetDeviceInfoResponse(
    const ::tl::expected<::tl::optional<::rosa::hardware::ImuDeviceInfo>, ::rosa::Failure<::rosa::TransportError>>&
        domain);

::tl::expected<::rosa::Failure<::rosa::TransportError>, TransportFailure>
decodeImuSensorServiceGetLatestMeasurementError(
    const ::rosa::hardware::grpc::ImuSensorServiceGetLatestMeasurementError& wire);
::rosa::hardware::grpc::ImuSensorServiceGetLatestMeasurementError encodeImuSensorServiceGetLatestMeasurementError(
    const ::rosa::Failure<::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct ImuSensorServiceGetLatestMeasurementRequestArguments {
    ::std::string sensorId;
};

::rosa::hardware::grpc::ImuSensorServiceGetLatestMeasurementRequest encodeImuSensorServiceGetLatestMeasurementRequest(
    const ImuSensorServiceGetLatestMeasurementRequestArguments& domain);
::tl::expected<ImuSensorServiceGetLatestMeasurementRequestArguments, TransportFailure>
decodeImuSensorServiceGetLatestMeasurementRequest(
    const ::rosa::hardware::grpc::ImuSensorServiceGetLatestMeasurementRequest& wire);

::tl::expected<
    ::tl::expected<::tl::optional<::rosa::hardware::ImuMeasurement>, ::rosa::Failure<::rosa::TransportError>>,
    TransportFailure>
decodeImuSensorServiceGetLatestMeasurementResponse(
    const ::rosa::hardware::grpc::ImuSensorServiceGetLatestMeasurementResponse& wire);
::rosa::hardware::grpc::ImuSensorServiceGetLatestMeasurementResponse encodeImuSensorServiceGetLatestMeasurementResponse(
    const ::tl::expected<::tl::optional<::rosa::hardware::ImuMeasurement>, ::rosa::Failure<::rosa::TransportError>>&
        domain);

::tl::expected<::rosa::Failure<::rosa::TransportError>, TransportFailure> decodeImuSensorServiceListSensorIdsError(
    const ::rosa::hardware::grpc::ImuSensorServiceListSensorIdsError& wire);
::rosa::hardware::grpc::ImuSensorServiceListSensorIdsError encodeImuSensorServiceListSensorIdsError(
    const ::rosa::Failure<::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct ImuSensorServiceListSensorIdsRequestArguments {};

::rosa::hardware::grpc::ImuSensorServiceListSensorIdsRequest encodeImuSensorServiceListSensorIdsRequest(
    const ImuSensorServiceListSensorIdsRequestArguments&);
::tl::expected<ImuSensorServiceListSensorIdsRequestArguments, TransportFailure>
decodeImuSensorServiceListSensorIdsRequest(const ::rosa::hardware::grpc::ImuSensorServiceListSensorIdsRequest&);

::tl::expected<::tl::expected<::std::vector<::std::string>, ::rosa::Failure<::rosa::TransportError>>, TransportFailure>
decodeImuSensorServiceListSensorIdsResponse(const ::rosa::hardware::grpc::ImuSensorServiceListSensorIdsResponse& wire);
::rosa::hardware::grpc::ImuSensorServiceListSensorIdsResponse encodeImuSensorServiceListSensorIdsResponse(
    const ::tl::expected<::std::vector<::std::string>, ::rosa::Failure<::rosa::TransportError>>& domain);

::tl::expected<::rosa::Failure<::rosa::TransportError>, TransportFailure> decodeImuSensorServiceListSensorsError(
    const ::rosa::hardware::grpc::ImuSensorServiceListSensorsError& wire);
::rosa::hardware::grpc::ImuSensorServiceListSensorsError encodeImuSensorServiceListSensorsError(
    const ::rosa::Failure<::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct ImuSensorServiceListSensorsRequestArguments {};

::rosa::hardware::grpc::ImuSensorServiceListSensorsRequest encodeImuSensorServiceListSensorsRequest(
    const ImuSensorServiceListSensorsRequestArguments&);
::tl::expected<ImuSensorServiceListSensorsRequestArguments, TransportFailure> decodeImuSensorServiceListSensorsRequest(
    const ::rosa::hardware::grpc::ImuSensorServiceListSensorsRequest&);

::tl::expected<::tl::expected<::std::vector<::rosa::hardware::ImuDeviceInfo>, ::rosa::Failure<::rosa::TransportError>>,
               TransportFailure>
decodeImuSensorServiceListSensorsResponse(const ::rosa::hardware::grpc::ImuSensorServiceListSensorsResponse& wire);
::rosa::hardware::grpc::ImuSensorServiceListSensorsResponse encodeImuSensorServiceListSensorsResponse(
    const ::tl::expected<::std::vector<::rosa::hardware::ImuDeviceInfo>, ::rosa::Failure<::rosa::TransportError>>&
        domain);

::tl::expected<::rosa::Issue<::rosa::TransportError>, TransportFailure> decodeImuSensorServiceObserveStatusIssue(
    const ::rosa::hardware::grpc::ImuSensorServiceObserveStatusIssue& wire);
::rosa::hardware::grpc::ImuSensorServiceObserveStatusIssue encodeImuSensorServiceObserveStatusIssue(
    const ::rosa::Issue<::rosa::TransportError>& domain);

::tl::expected<::rosa::StateSnapshot<::rosa::hardware::ImuSensorStatus, ::rosa::Issue<::rosa::TransportError>>,
               TransportFailure>
decodeImuSensorServiceObserveStatusNotification(
    const ::rosa::hardware::grpc::ImuSensorServiceObserveStatusNotification& wire);
::rosa::hardware::grpc::ImuSensorServiceObserveStatusNotification
encodeImuSensorServiceObserveStatusNotificationCurrent(const ::rosa::hardware::ImuSensorStatus& domain);
::rosa::hardware::grpc::ImuSensorServiceObserveStatusNotification encodeImuSensorServiceObserveStatusNotificationStale(
    const ::rosa::hardware::ImuSensorStatus& last, const ::rosa::Issue<::rosa::TransportError>& issue);
::rosa::hardware::grpc::ImuSensorServiceObserveStatusNotification
encodeImuSensorServiceObserveStatusNotificationUnavailable(const ::rosa::Issue<::rosa::TransportError>& issue);

/// The Domain parameters of one RPC request.
struct ImuSensorServiceObserveStatusRequestArguments {
    ::std::string sensorId;
};

::rosa::hardware::grpc::ImuSensorServiceObserveStatusRequest encodeImuSensorServiceObserveStatusRequest(
    const ImuSensorServiceObserveStatusRequestArguments& domain);
::tl::expected<ImuSensorServiceObserveStatusRequestArguments, TransportFailure>
decodeImuSensorServiceObserveStatusRequest(const ::rosa::hardware::grpc::ImuSensorServiceObserveStatusRequest& wire);

::tl::expected<::rosa::Issue<::rosa::TransportError>, TransportFailure>
decodeImuSensorServiceSubscribeMeasurementsIssue(
    const ::rosa::hardware::grpc::ImuSensorServiceSubscribeMeasurementsIssue& wire);
::rosa::hardware::grpc::ImuSensorServiceSubscribeMeasurementsIssue encodeImuSensorServiceSubscribeMeasurementsIssue(
    const ::rosa::Issue<::rosa::TransportError>& domain);

::tl::expected<::tl::expected<::rosa::hardware::ImuMeasurement, ::rosa::Issue<::rosa::TransportError>>,
               TransportFailure>
decodeImuSensorServiceSubscribeMeasurementsNotification(
    const ::rosa::hardware::grpc::ImuSensorServiceSubscribeMeasurementsNotification& wire);
bool is_ImuSensorServiceSubscribeMeasurementsNotification_gap(
    const ::rosa::hardware::grpc::ImuSensorServiceSubscribeMeasurementsNotification& wire);
::rosa::hardware::grpc::ImuSensorServiceSubscribeMeasurementsNotification
encodeImuSensorServiceSubscribeMeasurementsNotificationEvent(const ::rosa::hardware::ImuMeasurement& domain);
::rosa::hardware::grpc::ImuSensorServiceSubscribeMeasurementsNotification
encodeImuSensorServiceSubscribeMeasurementsNotificationDiscontinuity();
::rosa::hardware::grpc::ImuSensorServiceSubscribeMeasurementsNotification
encodeImuSensorServiceSubscribeMeasurementsNotificationIssue(const ::rosa::Issue<::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct ImuSensorServiceSubscribeMeasurementsRequestArguments {
    ::std::string sensorId;
};

::rosa::hardware::grpc::ImuSensorServiceSubscribeMeasurementsRequest encodeImuSensorServiceSubscribeMeasurementsRequest(
    const ImuSensorServiceSubscribeMeasurementsRequestArguments& domain);
::tl::expected<ImuSensorServiceSubscribeMeasurementsRequestArguments, TransportFailure>
decodeImuSensorServiceSubscribeMeasurementsRequest(
    const ::rosa::hardware::grpc::ImuSensorServiceSubscribeMeasurementsRequest& wire);

::tl::expected<::rosa::hardware::ImuSensorStatus, TransportFailure> decodeImuSensorStatus(
    const ::rosa::hardware::grpc::ImuSensorStatus& wire);
::rosa::hardware::grpc::ImuSensorStatus encodeImuSensorStatus(const ::rosa::hardware::ImuSensorStatus& domain);

::tl::expected<::rosa::Failure<::rosa::TransportError>, TransportFailure> decodeJointControlServiceDisableError(
    const ::rosa::hardware::grpc::JointControlServiceDisableError& wire);
::rosa::hardware::grpc::JointControlServiceDisableError encodeJointControlServiceDisableError(
    const ::rosa::Failure<::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct JointControlServiceDisableRequestArguments {
    ::std::vector<::std::string> jointIds;
};

::rosa::hardware::grpc::JointControlServiceDisableRequest encodeJointControlServiceDisableRequest(
    const JointControlServiceDisableRequestArguments& domain);
::tl::expected<JointControlServiceDisableRequestArguments, TransportFailure> decodeJointControlServiceDisableRequest(
    const ::rosa::hardware::grpc::JointControlServiceDisableRequest& wire);

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>, TransportFailure>
decodeJointControlServiceDisableResponse(const ::rosa::hardware::grpc::JointControlServiceDisableResponse& wire);
::rosa::hardware::grpc::JointControlServiceDisableResponse encodeJointControlServiceDisableResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>& domain);

::tl::expected<::rosa::Failure<::rosa::hardware::EnableJointError, ::rosa::TransportError>, TransportFailure>
decodeJointControlServiceEnableError(const ::rosa::hardware::grpc::JointControlServiceEnableError& wire);
::rosa::hardware::grpc::JointControlServiceEnableError encodeJointControlServiceEnableError(
    const ::rosa::Failure<::rosa::hardware::EnableJointError, ::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct JointControlServiceEnableRequestArguments {
    ::std::vector<::std::string> jointIds;
};

::rosa::hardware::grpc::JointControlServiceEnableRequest encodeJointControlServiceEnableRequest(
    const JointControlServiceEnableRequestArguments& domain);
::tl::expected<JointControlServiceEnableRequestArguments, TransportFailure> decodeJointControlServiceEnableRequest(
    const ::rosa::hardware::grpc::JointControlServiceEnableRequest& wire);

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::hardware::EnableJointError, ::rosa::TransportError>>,
               TransportFailure>
decodeJointControlServiceEnableResponse(const ::rosa::hardware::grpc::JointControlServiceEnableResponse& wire);
::rosa::hardware::grpc::JointControlServiceEnableResponse encodeJointControlServiceEnableResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::hardware::EnableJointError, ::rosa::TransportError>>& domain);

::tl::expected<::rosa::Failure<::rosa::TransportError>, TransportFailure> decodeJointControlServiceGetJointIdsError(
    const ::rosa::hardware::grpc::JointControlServiceGetJointIdsError& wire);
::rosa::hardware::grpc::JointControlServiceGetJointIdsError encodeJointControlServiceGetJointIdsError(
    const ::rosa::Failure<::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct JointControlServiceGetJointIdsRequestArguments {};

::rosa::hardware::grpc::JointControlServiceGetJointIdsRequest encodeJointControlServiceGetJointIdsRequest(
    const JointControlServiceGetJointIdsRequestArguments&);
::tl::expected<JointControlServiceGetJointIdsRequestArguments, TransportFailure>
decodeJointControlServiceGetJointIdsRequest(const ::rosa::hardware::grpc::JointControlServiceGetJointIdsRequest&);

::tl::expected<::tl::expected<::std::vector<::std::string>, ::rosa::Failure<::rosa::TransportError>>, TransportFailure>
decodeJointControlServiceGetJointIdsResponse(
    const ::rosa::hardware::grpc::JointControlServiceGetJointIdsResponse& wire);
::rosa::hardware::grpc::JointControlServiceGetJointIdsResponse encodeJointControlServiceGetJointIdsResponse(
    const ::tl::expected<::std::vector<::std::string>, ::rosa::Failure<::rosa::TransportError>>& domain);

::tl::expected<::rosa::Issue<::rosa::TransportError>, TransportFailure> decodeJointControlServiceObserveStatesIssue(
    const ::rosa::hardware::grpc::JointControlServiceObserveStatesIssue& wire);
::rosa::hardware::grpc::JointControlServiceObserveStatesIssue encodeJointControlServiceObserveStatesIssue(
    const ::rosa::Issue<::rosa::TransportError>& domain);

::tl::expected<::rosa::StateSnapshot<::rosa::hardware::JointStateGroup, ::rosa::Issue<::rosa::TransportError>>,
               TransportFailure>
decodeJointControlServiceObserveStatesNotification(
    const ::rosa::hardware::grpc::JointControlServiceObserveStatesNotification& wire);
::rosa::hardware::grpc::JointControlServiceObserveStatesNotification
encodeJointControlServiceObserveStatesNotificationCurrent(const ::rosa::hardware::JointStateGroup& domain);
::rosa::hardware::grpc::JointControlServiceObserveStatesNotification
encodeJointControlServiceObserveStatesNotificationStale(const ::rosa::hardware::JointStateGroup& last,
                                                        const ::rosa::Issue<::rosa::TransportError>& issue);
::rosa::hardware::grpc::JointControlServiceObserveStatesNotification
encodeJointControlServiceObserveStatesNotificationUnavailable(const ::rosa::Issue<::rosa::TransportError>& issue);

/// The Domain parameters of one RPC request.
struct JointControlServiceObserveStatesRequestArguments {
    ::std::vector<::std::string> jointIds;
};

::rosa::hardware::grpc::JointControlServiceObserveStatesRequest encodeJointControlServiceObserveStatesRequest(
    const JointControlServiceObserveStatesRequestArguments& domain);
::tl::expected<JointControlServiceObserveStatesRequestArguments, TransportFailure>
decodeJointControlServiceObserveStatesRequest(
    const ::rosa::hardware::grpc::JointControlServiceObserveStatesRequest& wire);

::tl::expected<::rosa::Issue<::rosa::TransportError>, TransportFailure> decodeJointControlServiceObserveStatusesIssue(
    const ::rosa::hardware::grpc::JointControlServiceObserveStatusesIssue& wire);
::rosa::hardware::grpc::JointControlServiceObserveStatusesIssue encodeJointControlServiceObserveStatusesIssue(
    const ::rosa::Issue<::rosa::TransportError>& domain);

::tl::expected<::rosa::StateSnapshot<::rosa::hardware::JointStatusGroup, ::rosa::Issue<::rosa::TransportError>>,
               TransportFailure>
decodeJointControlServiceObserveStatusesNotification(
    const ::rosa::hardware::grpc::JointControlServiceObserveStatusesNotification& wire);
::rosa::hardware::grpc::JointControlServiceObserveStatusesNotification
encodeJointControlServiceObserveStatusesNotificationCurrent(const ::rosa::hardware::JointStatusGroup& domain);
::rosa::hardware::grpc::JointControlServiceObserveStatusesNotification
encodeJointControlServiceObserveStatusesNotificationStale(const ::rosa::hardware::JointStatusGroup& last,
                                                          const ::rosa::Issue<::rosa::TransportError>& issue);
::rosa::hardware::grpc::JointControlServiceObserveStatusesNotification
encodeJointControlServiceObserveStatusesNotificationUnavailable(const ::rosa::Issue<::rosa::TransportError>& issue);

/// The Domain parameters of one RPC request.
struct JointControlServiceObserveStatusesRequestArguments {
    ::std::vector<::std::string> jointIds;
};

::rosa::hardware::grpc::JointControlServiceObserveStatusesRequest encodeJointControlServiceObserveStatusesRequest(
    const JointControlServiceObserveStatusesRequestArguments& domain);
::tl::expected<JointControlServiceObserveStatusesRequestArguments, TransportFailure>
decodeJointControlServiceObserveStatusesRequest(
    const ::rosa::hardware::grpc::JointControlServiceObserveStatusesRequest& wire);

::tl::expected<::rosa::Failure<::rosa::hardware::SetJointTargetError, ::rosa::TransportError>, TransportFailure>
decodeJointControlServiceSetTargetsError(const ::rosa::hardware::grpc::JointControlServiceSetTargetsError& wire);
::rosa::hardware::grpc::JointControlServiceSetTargetsError encodeJointControlServiceSetTargetsError(
    const ::rosa::Failure<::rosa::hardware::SetJointTargetError, ::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct JointControlServiceSetTargetsRequestArguments {
    ::std::vector<::rosa::hardware::JointTarget> targets;
};

::rosa::hardware::grpc::JointControlServiceSetTargetsRequest encodeJointControlServiceSetTargetsRequest(
    const JointControlServiceSetTargetsRequestArguments& domain);
::tl::expected<JointControlServiceSetTargetsRequestArguments, TransportFailure>
decodeJointControlServiceSetTargetsRequest(const ::rosa::hardware::grpc::JointControlServiceSetTargetsRequest& wire);

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::hardware::SetJointTargetError, ::rosa::TransportError>>,
               TransportFailure>
decodeJointControlServiceSetTargetsResponse(const ::rosa::hardware::grpc::JointControlServiceSetTargetsResponse& wire);
::rosa::hardware::grpc::JointControlServiceSetTargetsResponse encodeJointControlServiceSetTargetsResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::hardware::SetJointTargetError, ::rosa::TransportError>>& domain);

::tl::expected<::rosa::hardware::JointState, TransportFailure> decodeJointState(
    const ::rosa::hardware::grpc::JointState& wire);
::rosa::hardware::grpc::JointState encodeJointState(const ::rosa::hardware::JointState& domain);

::tl::expected<::rosa::hardware::JointStateGroup, TransportFailure> decodeJointStateGroup(
    const ::rosa::hardware::grpc::JointStateGroup& wire);
::rosa::hardware::grpc::JointStateGroup encodeJointStateGroup(const ::rosa::hardware::JointStateGroup& domain);

::tl::expected<::rosa::hardware::JointStatus, TransportFailure> decodeJointStatus(
    const ::rosa::hardware::grpc::JointStatus& wire);
::rosa::hardware::grpc::JointStatus encodeJointStatus(const ::rosa::hardware::JointStatus& domain);

::tl::expected<::rosa::hardware::JointStatusGroup, TransportFailure> decodeJointStatusGroup(
    const ::rosa::hardware::grpc::JointStatusGroup& wire);
::rosa::hardware::grpc::JointStatusGroup encodeJointStatusGroup(const ::rosa::hardware::JointStatusGroup& domain);

::tl::expected<::rosa::hardware::JointTarget, TransportFailure> decodeJointTarget(
    const ::rosa::hardware::grpc::JointTarget& wire);
::rosa::hardware::grpc::JointTarget encodeJointTarget(const ::rosa::hardware::JointTarget& domain);

::tl::expected<::rosa::hardware::LaserScan, TransportFailure> decodeLaserScan(
    const ::rosa::hardware::grpc::LaserScan& wire);
::rosa::hardware::grpc::LaserScan encodeLaserScan(const ::rosa::hardware::LaserScan& domain);

::tl::expected<::rosa::hardware::Lidar2DDeviceInfo, TransportFailure> decodeLidar2DDeviceInfo(
    const ::rosa::hardware::grpc::Lidar2DDeviceInfo& wire);
::rosa::hardware::grpc::Lidar2DDeviceInfo encodeLidar2DDeviceInfo(const ::rosa::hardware::Lidar2DDeviceInfo& domain);

::tl::expected<::rosa::Failure<::rosa::TransportError>, TransportFailure> decodeLidar2DSensorServiceGetDeviceInfoError(
    const ::rosa::hardware::grpc::Lidar2DSensorServiceGetDeviceInfoError& wire);
::rosa::hardware::grpc::Lidar2DSensorServiceGetDeviceInfoError encodeLidar2DSensorServiceGetDeviceInfoError(
    const ::rosa::Failure<::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct Lidar2DSensorServiceGetDeviceInfoRequestArguments {
    ::std::string sensorId;
};

::rosa::hardware::grpc::Lidar2DSensorServiceGetDeviceInfoRequest encodeLidar2DSensorServiceGetDeviceInfoRequest(
    const Lidar2DSensorServiceGetDeviceInfoRequestArguments& domain);
::tl::expected<Lidar2DSensorServiceGetDeviceInfoRequestArguments, TransportFailure>
decodeLidar2DSensorServiceGetDeviceInfoRequest(
    const ::rosa::hardware::grpc::Lidar2DSensorServiceGetDeviceInfoRequest& wire);

::tl::expected<
    ::tl::expected<::tl::optional<::rosa::hardware::Lidar2DDeviceInfo>, ::rosa::Failure<::rosa::TransportError>>,
    TransportFailure>
decodeLidar2DSensorServiceGetDeviceInfoResponse(
    const ::rosa::hardware::grpc::Lidar2DSensorServiceGetDeviceInfoResponse& wire);
::rosa::hardware::grpc::Lidar2DSensorServiceGetDeviceInfoResponse encodeLidar2DSensorServiceGetDeviceInfoResponse(
    const ::tl::expected<::tl::optional<::rosa::hardware::Lidar2DDeviceInfo>, ::rosa::Failure<::rosa::TransportError>>&
        domain);

::tl::expected<::rosa::Failure<::rosa::TransportError>, TransportFailure> decodeLidar2DSensorServiceGetLatestScanError(
    const ::rosa::hardware::grpc::Lidar2DSensorServiceGetLatestScanError& wire);
::rosa::hardware::grpc::Lidar2DSensorServiceGetLatestScanError encodeLidar2DSensorServiceGetLatestScanError(
    const ::rosa::Failure<::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct Lidar2DSensorServiceGetLatestScanRequestArguments {
    ::std::string sensorId;
};

::rosa::hardware::grpc::Lidar2DSensorServiceGetLatestScanRequest encodeLidar2DSensorServiceGetLatestScanRequest(
    const Lidar2DSensorServiceGetLatestScanRequestArguments& domain);
::tl::expected<Lidar2DSensorServiceGetLatestScanRequestArguments, TransportFailure>
decodeLidar2DSensorServiceGetLatestScanRequest(
    const ::rosa::hardware::grpc::Lidar2DSensorServiceGetLatestScanRequest& wire);

::tl::expected<::tl::expected<::tl::optional<::rosa::hardware::LaserScan>, ::rosa::Failure<::rosa::TransportError>>,
               TransportFailure>
decodeLidar2DSensorServiceGetLatestScanResponse(
    const ::rosa::hardware::grpc::Lidar2DSensorServiceGetLatestScanResponse& wire);
::rosa::hardware::grpc::Lidar2DSensorServiceGetLatestScanResponse encodeLidar2DSensorServiceGetLatestScanResponse(
    const ::tl::expected<::tl::optional<::rosa::hardware::LaserScan>, ::rosa::Failure<::rosa::TransportError>>& domain);

::tl::expected<::rosa::Failure<::rosa::TransportError>, TransportFailure> decodeLidar2DSensorServiceListSensorIdsError(
    const ::rosa::hardware::grpc::Lidar2DSensorServiceListSensorIdsError& wire);
::rosa::hardware::grpc::Lidar2DSensorServiceListSensorIdsError encodeLidar2DSensorServiceListSensorIdsError(
    const ::rosa::Failure<::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct Lidar2DSensorServiceListSensorIdsRequestArguments {};

::rosa::hardware::grpc::Lidar2DSensorServiceListSensorIdsRequest encodeLidar2DSensorServiceListSensorIdsRequest(
    const Lidar2DSensorServiceListSensorIdsRequestArguments&);
::tl::expected<Lidar2DSensorServiceListSensorIdsRequestArguments, TransportFailure>
decodeLidar2DSensorServiceListSensorIdsRequest(const ::rosa::hardware::grpc::Lidar2DSensorServiceListSensorIdsRequest&);

::tl::expected<::tl::expected<::std::vector<::std::string>, ::rosa::Failure<::rosa::TransportError>>, TransportFailure>
decodeLidar2DSensorServiceListSensorIdsResponse(
    const ::rosa::hardware::grpc::Lidar2DSensorServiceListSensorIdsResponse& wire);
::rosa::hardware::grpc::Lidar2DSensorServiceListSensorIdsResponse encodeLidar2DSensorServiceListSensorIdsResponse(
    const ::tl::expected<::std::vector<::std::string>, ::rosa::Failure<::rosa::TransportError>>& domain);

::tl::expected<::rosa::Failure<::rosa::TransportError>, TransportFailure> decodeLidar2DSensorServiceListSensorsError(
    const ::rosa::hardware::grpc::Lidar2DSensorServiceListSensorsError& wire);
::rosa::hardware::grpc::Lidar2DSensorServiceListSensorsError encodeLidar2DSensorServiceListSensorsError(
    const ::rosa::Failure<::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct Lidar2DSensorServiceListSensorsRequestArguments {};

::rosa::hardware::grpc::Lidar2DSensorServiceListSensorsRequest encodeLidar2DSensorServiceListSensorsRequest(
    const Lidar2DSensorServiceListSensorsRequestArguments&);
::tl::expected<Lidar2DSensorServiceListSensorsRequestArguments, TransportFailure>
decodeLidar2DSensorServiceListSensorsRequest(const ::rosa::hardware::grpc::Lidar2DSensorServiceListSensorsRequest&);

::tl::expected<
    ::tl::expected<::std::vector<::rosa::hardware::Lidar2DDeviceInfo>, ::rosa::Failure<::rosa::TransportError>>,
    TransportFailure>
decodeLidar2DSensorServiceListSensorsResponse(
    const ::rosa::hardware::grpc::Lidar2DSensorServiceListSensorsResponse& wire);
::rosa::hardware::grpc::Lidar2DSensorServiceListSensorsResponse encodeLidar2DSensorServiceListSensorsResponse(
    const ::tl::expected<::std::vector<::rosa::hardware::Lidar2DDeviceInfo>, ::rosa::Failure<::rosa::TransportError>>&
        domain);

::tl::expected<::rosa::Issue<::rosa::TransportError>, TransportFailure> decodeLidar2DSensorServiceObserveStatusIssue(
    const ::rosa::hardware::grpc::Lidar2DSensorServiceObserveStatusIssue& wire);
::rosa::hardware::grpc::Lidar2DSensorServiceObserveStatusIssue encodeLidar2DSensorServiceObserveStatusIssue(
    const ::rosa::Issue<::rosa::TransportError>& domain);

::tl::expected<::rosa::StateSnapshot<::rosa::hardware::Lidar2DStatus, ::rosa::Issue<::rosa::TransportError>>,
               TransportFailure>
decodeLidar2DSensorServiceObserveStatusNotification(
    const ::rosa::hardware::grpc::Lidar2DSensorServiceObserveStatusNotification& wire);
::rosa::hardware::grpc::Lidar2DSensorServiceObserveStatusNotification
encodeLidar2DSensorServiceObserveStatusNotificationCurrent(const ::rosa::hardware::Lidar2DStatus& domain);
::rosa::hardware::grpc::Lidar2DSensorServiceObserveStatusNotification
encodeLidar2DSensorServiceObserveStatusNotificationStale(const ::rosa::hardware::Lidar2DStatus& last,
                                                         const ::rosa::Issue<::rosa::TransportError>& issue);
::rosa::hardware::grpc::Lidar2DSensorServiceObserveStatusNotification
encodeLidar2DSensorServiceObserveStatusNotificationUnavailable(const ::rosa::Issue<::rosa::TransportError>& issue);

/// The Domain parameters of one RPC request.
struct Lidar2DSensorServiceObserveStatusRequestArguments {
    ::std::string sensorId;
};

::rosa::hardware::grpc::Lidar2DSensorServiceObserveStatusRequest encodeLidar2DSensorServiceObserveStatusRequest(
    const Lidar2DSensorServiceObserveStatusRequestArguments& domain);
::tl::expected<Lidar2DSensorServiceObserveStatusRequestArguments, TransportFailure>
decodeLidar2DSensorServiceObserveStatusRequest(
    const ::rosa::hardware::grpc::Lidar2DSensorServiceObserveStatusRequest& wire);

::tl::expected<::rosa::Failure<::rosa::hardware::ScanFrequencyError, ::rosa::TransportError>, TransportFailure>
decodeLidar2DSensorServiceSetScanFrequencyError(
    const ::rosa::hardware::grpc::Lidar2DSensorServiceSetScanFrequencyError& wire);
::rosa::hardware::grpc::Lidar2DSensorServiceSetScanFrequencyError encodeLidar2DSensorServiceSetScanFrequencyError(
    const ::rosa::Failure<::rosa::hardware::ScanFrequencyError, ::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct Lidar2DSensorServiceSetScanFrequencyRequestArguments {
    ::std::string sensorId;
    double frequencyHz;
};

::rosa::hardware::grpc::Lidar2DSensorServiceSetScanFrequencyRequest encodeLidar2DSensorServiceSetScanFrequencyRequest(
    const Lidar2DSensorServiceSetScanFrequencyRequestArguments& domain);
::tl::expected<Lidar2DSensorServiceSetScanFrequencyRequestArguments, TransportFailure>
decodeLidar2DSensorServiceSetScanFrequencyRequest(
    const ::rosa::hardware::grpc::Lidar2DSensorServiceSetScanFrequencyRequest& wire);

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::hardware::ScanFrequencyError, ::rosa::TransportError>>,
               TransportFailure>
decodeLidar2DSensorServiceSetScanFrequencyResponse(
    const ::rosa::hardware::grpc::Lidar2DSensorServiceSetScanFrequencyResponse& wire);
::rosa::hardware::grpc::Lidar2DSensorServiceSetScanFrequencyResponse encodeLidar2DSensorServiceSetScanFrequencyResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::hardware::ScanFrequencyError, ::rosa::TransportError>>& domain);

::tl::expected<::rosa::Failure<::rosa::hardware::ScanControlError, ::rosa::TransportError>, TransportFailure>
decodeLidar2DSensorServiceStartScanningError(
    const ::rosa::hardware::grpc::Lidar2DSensorServiceStartScanningError& wire);
::rosa::hardware::grpc::Lidar2DSensorServiceStartScanningError encodeLidar2DSensorServiceStartScanningError(
    const ::rosa::Failure<::rosa::hardware::ScanControlError, ::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct Lidar2DSensorServiceStartScanningRequestArguments {
    ::std::string sensorId;
};

::rosa::hardware::grpc::Lidar2DSensorServiceStartScanningRequest encodeLidar2DSensorServiceStartScanningRequest(
    const Lidar2DSensorServiceStartScanningRequestArguments& domain);
::tl::expected<Lidar2DSensorServiceStartScanningRequestArguments, TransportFailure>
decodeLidar2DSensorServiceStartScanningRequest(
    const ::rosa::hardware::grpc::Lidar2DSensorServiceStartScanningRequest& wire);

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::hardware::ScanControlError, ::rosa::TransportError>>,
               TransportFailure>
decodeLidar2DSensorServiceStartScanningResponse(
    const ::rosa::hardware::grpc::Lidar2DSensorServiceStartScanningResponse& wire);
::rosa::hardware::grpc::Lidar2DSensorServiceStartScanningResponse encodeLidar2DSensorServiceStartScanningResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::hardware::ScanControlError, ::rosa::TransportError>>& domain);

::tl::expected<::rosa::Failure<::rosa::TransportError>, TransportFailure> decodeLidar2DSensorServiceStopScanningError(
    const ::rosa::hardware::grpc::Lidar2DSensorServiceStopScanningError& wire);
::rosa::hardware::grpc::Lidar2DSensorServiceStopScanningError encodeLidar2DSensorServiceStopScanningError(
    const ::rosa::Failure<::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct Lidar2DSensorServiceStopScanningRequestArguments {
    ::std::string sensorId;
};

::rosa::hardware::grpc::Lidar2DSensorServiceStopScanningRequest encodeLidar2DSensorServiceStopScanningRequest(
    const Lidar2DSensorServiceStopScanningRequestArguments& domain);
::tl::expected<Lidar2DSensorServiceStopScanningRequestArguments, TransportFailure>
decodeLidar2DSensorServiceStopScanningRequest(
    const ::rosa::hardware::grpc::Lidar2DSensorServiceStopScanningRequest& wire);

::tl::expected<::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>, TransportFailure>
decodeLidar2DSensorServiceStopScanningResponse(
    const ::rosa::hardware::grpc::Lidar2DSensorServiceStopScanningResponse& wire);
::rosa::hardware::grpc::Lidar2DSensorServiceStopScanningResponse encodeLidar2DSensorServiceStopScanningResponse(
    const ::tl::expected<void, ::rosa::Failure<::rosa::TransportError>>& domain);

::tl::expected<::rosa::Issue<::rosa::TransportError>, TransportFailure> decodeLidar2DSensorServiceSubscribeScansIssue(
    const ::rosa::hardware::grpc::Lidar2DSensorServiceSubscribeScansIssue& wire);
::rosa::hardware::grpc::Lidar2DSensorServiceSubscribeScansIssue encodeLidar2DSensorServiceSubscribeScansIssue(
    const ::rosa::Issue<::rosa::TransportError>& domain);

::tl::expected<::tl::expected<::rosa::hardware::LaserScan, ::rosa::Issue<::rosa::TransportError>>, TransportFailure>
decodeLidar2DSensorServiceSubscribeScansNotification(
    const ::rosa::hardware::grpc::Lidar2DSensorServiceSubscribeScansNotification& wire);
bool is_Lidar2DSensorServiceSubscribeScansNotification_gap(
    const ::rosa::hardware::grpc::Lidar2DSensorServiceSubscribeScansNotification& wire);
::rosa::hardware::grpc::Lidar2DSensorServiceSubscribeScansNotification
encodeLidar2DSensorServiceSubscribeScansNotificationEvent(const ::rosa::hardware::LaserScan& domain);
::rosa::hardware::grpc::Lidar2DSensorServiceSubscribeScansNotification
encodeLidar2DSensorServiceSubscribeScansNotificationDiscontinuity();
::rosa::hardware::grpc::Lidar2DSensorServiceSubscribeScansNotification
encodeLidar2DSensorServiceSubscribeScansNotificationIssue(const ::rosa::Issue<::rosa::TransportError>& domain);

/// The Domain parameters of one RPC request.
struct Lidar2DSensorServiceSubscribeScansRequestArguments {
    ::std::string sensorId;
};

::rosa::hardware::grpc::Lidar2DSensorServiceSubscribeScansRequest encodeLidar2DSensorServiceSubscribeScansRequest(
    const Lidar2DSensorServiceSubscribeScansRequestArguments& domain);
::tl::expected<Lidar2DSensorServiceSubscribeScansRequestArguments, TransportFailure>
decodeLidar2DSensorServiceSubscribeScansRequest(
    const ::rosa::hardware::grpc::Lidar2DSensorServiceSubscribeScansRequest& wire);

::tl::expected<::rosa::hardware::Lidar2DStatus, TransportFailure> decodeLidar2DStatus(
    const ::rosa::hardware::grpc::Lidar2DStatus& wire);
::rosa::hardware::grpc::Lidar2DStatus encodeLidar2DStatus(const ::rosa::hardware::Lidar2DStatus& domain);

::tl::expected<::rosa::hardware::Odometry, TransportFailure> decodeOdometry(
    const ::rosa::hardware::grpc::Odometry& wire);
::rosa::hardware::grpc::Odometry encodeOdometry(const ::rosa::hardware::Odometry& domain);

::tl::expected<::rosa::hardware::RegionOfInterest, TransportFailure> decodeRegionOfInterest(
    const ::rosa::hardware::grpc::RegionOfInterest& wire);
::rosa::hardware::grpc::RegionOfInterest encodeRegionOfInterest(const ::rosa::hardware::RegionOfInterest& domain);

::tl::expected<::rosa::hardware::StreamDescriptor, TransportFailure> decodeStreamDescriptor(
    const ::rosa::hardware::grpc::StreamDescriptor& wire);
::rosa::hardware::grpc::StreamDescriptor encodeStreamDescriptor(const ::rosa::hardware::StreamDescriptor& domain);

::tl::expected<::rosa::hardware::StreamProfile, TransportFailure> decodeStreamProfile(
    const ::rosa::hardware::grpc::StreamProfile& wire);
::rosa::hardware::grpc::StreamProfile encodeStreamProfile(const ::rosa::hardware::StreamProfile& domain);

::tl::expected<::rosa::hardware::StreamSettings, TransportFailure> decodeStreamSettings(
    const ::rosa::hardware::grpc::StreamSettings& wire);
::rosa::hardware::grpc::StreamSettings encodeStreamSettings(const ::rosa::hardware::StreamSettings& domain);

inline TransportFailure decodeAt(const TransportFailure& failure, const ::std::string& path) {
    return failure.visit(
        [&](const auto& reason) { return TransportFailure(reason, failure.code(), path + ": " + failure.message()); });
}

// Maps one wire enum onto its Domain enum.
//
// A transport numeric value is *not* a ts2x ordinal, so the mapping
// names each member; the guard only decides whether the wire enum
// declares the value at all.
template <typename WireEnum, typename IsKnown, typename Convert>
auto decodeEnumChecked(WireEnum value, IsKnown is_known, Convert convert)
    -> ::tl::expected<decltype(convert(value)), TransportFailure> {
    if (!is_known(value)) {
        return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "unknown enum value"));
    }
    return convert(value);
}

// Collects one decoded map entry per wire entry.
//
// A repeated wire entry encodes a Domain map, which cannot hold one key
// twice, so a repeated key is a malformed frame rather than a
// last-writer-wins overwrite.
template <typename Key, typename Value, typename Range, typename DecodeKey, typename DecodeValue>
::tl::expected<::std::unordered_map<Key, Value>, TransportFailure> decodeMapChecked(const Range& entries,
                                                                                    DecodeKey decodeKey,
                                                                                    DecodeValue decodeValue) {
    ::std::unordered_map<Key, Value> decoded;
    size_t index = 0;
    for (const auto& entry : entries) {
        index = decoded.size();
        auto key = decodeKey(entry.key());
        if (!key)
            return ::tl::unexpected(decodeAt(key.error(), "[" + ::std::to_string(index) + "].key"));
        auto value = decodeValue(entry.value());
        if (!value)
            return ::tl::unexpected(decodeAt(value.error(), "[" + ::std::to_string(index) + "].value"));
        if (!decoded.emplace(::std::move(*key), ::std::move(*value)).second) {
            return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "duplicate map key"));
        }
    }
    return decoded;
}

// Collects one decoded set element per wire element.
//
// A repeated wire field encodes a Domain set, so a repeated element
// is rejected rather than silently discarded.
template <typename Value, typename Range, typename Decode>
::tl::expected<::std::unordered_set<Value>, TransportFailure> decodeSetChecked(const Range& values, Decode decode) {
    ::std::unordered_set<Value> decoded;
    for (const auto& encoded : values) {
        auto value = decode(encoded);
        if (!value) {
            return ::tl::unexpected(value.error());
        }
        if (!decoded.insert(::std::move(*value)).second) {
            return ::tl::unexpected(TransportFailure(::rosa::TransportError::kInternal, 0, "duplicate set value"));
        }
    }
    return decoded;
}

// Re-raises a transport-level decode failure on a method's own channel.
//
// The guard reports the fixed transport category while a method declares
// the error enums it can carry, so the category is carried across rather
// than cast onto a Domain ordinal.
template <typename Failure>
Failure as_failure(const TransportFailure& failure) {
    return failure.visit([&](const auto& reason) { return Failure(reason, failure.code(), failure.message()); });
}

// Maps one transport status onto its stable Domain category.
//
// The switch is deliberate: a transport numeric status is *not* a ts2x
// ordinal, so the categories are named one by one instead of being
// derived from the number.  The raw status and message ride along in
// `code` and `message` so nothing the transport said is lost.
inline TransportFailure map_transport_status(int raw_status, ::std::string raw_message) {
    ::rosa::TransportError reason = ::rosa::TransportError::kUnknown;
    switch (raw_status) {
    case 1:
        reason = ::rosa::TransportError::kCancelled;
        break;
    case 2:
        reason = ::rosa::TransportError::kUnknown;
        break;
    case 3:
        reason = ::rosa::TransportError::kInvalidArgument;
        break;
    case 4:
        reason = ::rosa::TransportError::kDeadlineExceeded;
        break;
    case 5:
        reason = ::rosa::TransportError::kNotFound;
        break;
    case 6:
        reason = ::rosa::TransportError::kAlreadyExists;
        break;
    case 7:
        reason = ::rosa::TransportError::kPermissionDenied;
        break;
    case 8:
        reason = ::rosa::TransportError::kResourceExhausted;
        break;
    case 9:
        reason = ::rosa::TransportError::kFailedPrecondition;
        break;
    case 10:
        reason = ::rosa::TransportError::kAborted;
        break;
    case 11:
        reason = ::rosa::TransportError::kOutOfRange;
        break;
    case 12:
        reason = ::rosa::TransportError::kUnimplemented;
        break;
    case 13:
        reason = ::rosa::TransportError::kInternal;
        break;
    case 14:
        reason = ::rosa::TransportError::kUnavailable;
        break;
    case 16:
        reason = ::rosa::TransportError::kUnauthenticated;
        break;
    default:
        reason = ::rosa::TransportError::kUnknown;
        break;
    }
    return TransportFailure(reason, raw_status, ::std::move(raw_message));
}

// A wire `bytes` is a byte string and a Domain `Bytes` is a vector, so
// the two directions are named rather than reinterpreted.
inline ::std::vector<uint8_t> codec_bytes_from_wire(const ::std::string& wire) {
    return ::std::vector<uint8_t>(wire.begin(), wire.end());
}
inline ::std::string codec_bytes_to_wire(const ::std::vector<uint8_t>& domain) {
    return ::std::string(domain.begin(), domain.end());
}

// Maps `::rosa::hardware::CalibrationError` onto its wire form, member by member.
::rosa::hardware::grpc::CalibrationError encodeCalibrationError(::rosa::hardware::CalibrationError domain);
::tl::expected<::rosa::hardware::CalibrationError, TransportFailure> decodeCalibrationError(
    ::rosa::hardware::grpc::CalibrationError wire);

// Maps `::rosa::hardware::CameraControlError` onto its wire form, member by member.
::rosa::hardware::grpc::CameraControlError encodeCameraControlError(::rosa::hardware::CameraControlError domain);
::tl::expected<::rosa::hardware::CameraControlError, TransportFailure> decodeCameraControlError(
    ::rosa::hardware::grpc::CameraControlError wire);

// Maps `::rosa::hardware::CameraState` onto its wire form, member by member.
::rosa::hardware::grpc::CameraState encodeCameraState(::rosa::hardware::CameraState domain);
::tl::expected<::rosa::hardware::CameraState, TransportFailure> decodeCameraState(
    ::rosa::hardware::grpc::CameraState wire);

// Maps `::rosa::hardware::CameraType` onto its wire form, member by member.
::rosa::hardware::grpc::CameraType encodeCameraType(::rosa::hardware::CameraType domain);
::tl::expected<::rosa::hardware::CameraType, TransportFailure> decodeCameraType(
    ::rosa::hardware::grpc::CameraType wire);

// Maps `::rosa::hardware::CaptureError` onto its wire form, member by member.
::rosa::hardware::grpc::CaptureError encodeCaptureError(::rosa::hardware::CaptureError domain);
::tl::expected<::rosa::hardware::CaptureError, TransportFailure> decodeCaptureError(
    ::rosa::hardware::grpc::CaptureError wire);

// Maps `::rosa::hardware::ChassisKinematicType` onto its wire form, member by member.
::rosa::hardware::grpc::ChassisKinematicType encodeChassisKinematicType(::rosa::hardware::ChassisKinematicType domain);
::tl::expected<::rosa::hardware::ChassisKinematicType, TransportFailure> decodeChassisKinematicType(
    ::rosa::hardware::grpc::ChassisKinematicType wire);

// Maps `::rosa::hardware::ChassisMode` onto its wire form, member by member.
::rosa::hardware::grpc::ChassisMode encodeChassisMode(::rosa::hardware::ChassisMode domain);
::tl::expected<::rosa::hardware::ChassisMode, TransportFailure> decodeChassisMode(
    ::rosa::hardware::grpc::ChassisMode wire);

// Maps `::rosa::hardware::DriveError` onto its wire form, member by member.
::rosa::hardware::grpc::DriveError encodeDriveError(::rosa::hardware::DriveError domain);
::tl::expected<::rosa::hardware::DriveError, TransportFailure> decodeDriveError(
    ::rosa::hardware::grpc::DriveError wire);

// Maps `::rosa::hardware::EnableJointError` onto its wire form, member by member.
::rosa::hardware::grpc::EnableJointError encodeEnableJointError(::rosa::hardware::EnableJointError domain);
::tl::expected<::rosa::hardware::EnableJointError, TransportFailure> decodeEnableJointError(
    ::rosa::hardware::grpc::EnableJointError wire);

// Maps `::rosa::hardware::FreeDriveError` onto its wire form, member by member.
::rosa::hardware::grpc::FreeDriveError encodeFreeDriveError(::rosa::hardware::FreeDriveError domain);
::tl::expected<::rosa::hardware::FreeDriveError, TransportFailure> decodeFreeDriveError(
    ::rosa::hardware::grpc::FreeDriveError wire);

// Maps `::rosa::hardware::ImuCalibrationError` onto its wire form, member by member.
::rosa::hardware::grpc::ImuCalibrationError encodeImuCalibrationError(::rosa::hardware::ImuCalibrationError domain);
::tl::expected<::rosa::hardware::ImuCalibrationError, TransportFailure> decodeImuCalibrationError(
    ::rosa::hardware::grpc::ImuCalibrationError wire);

// Maps `::rosa::hardware::ImuSensorState` onto its wire form, member by member.
::rosa::hardware::grpc::ImuSensorState encodeImuSensorState(::rosa::hardware::ImuSensorState domain);
::tl::expected<::rosa::hardware::ImuSensorState, TransportFailure> decodeImuSensorState(
    ::rosa::hardware::grpc::ImuSensorState wire);

// Maps `::rosa::hardware::Lidar2DState` onto its wire form, member by member.
::rosa::hardware::grpc::Lidar2DState encodeLidar2DState(::rosa::hardware::Lidar2DState domain);
::tl::expected<::rosa::hardware::Lidar2DState, TransportFailure> decodeLidar2DState(
    ::rosa::hardware::grpc::Lidar2DState wire);

// Maps `::rosa::hardware::ParkError` onto its wire form, member by member.
::rosa::hardware::grpc::ParkError encodeParkError(::rosa::hardware::ParkError domain);
::tl::expected<::rosa::hardware::ParkError, TransportFailure> decodeParkError(::rosa::hardware::grpc::ParkError wire);

// Maps `::rosa::hardware::ResetEstopError` onto its wire form, member by member.
::rosa::hardware::grpc::ResetEstopError encodeResetEstopError(::rosa::hardware::ResetEstopError domain);
::tl::expected<::rosa::hardware::ResetEstopError, TransportFailure> decodeResetEstopError(
    ::rosa::hardware::grpc::ResetEstopError wire);

// Maps `::rosa::hardware::ResetOdometryError` onto its wire form, member by member.
::rosa::hardware::grpc::ResetOdometryError encodeResetOdometryError(::rosa::hardware::ResetOdometryError domain);
::tl::expected<::rosa::hardware::ResetOdometryError, TransportFailure> decodeResetOdometryError(
    ::rosa::hardware::grpc::ResetOdometryError wire);

// Maps `::rosa::hardware::ScanControlError` onto its wire form, member by member.
::rosa::hardware::grpc::ScanControlError encodeScanControlError(::rosa::hardware::ScanControlError domain);
::tl::expected<::rosa::hardware::ScanControlError, TransportFailure> decodeScanControlError(
    ::rosa::hardware::grpc::ScanControlError wire);

// Maps `::rosa::hardware::ScanFrequencyError` onto its wire form, member by member.
::rosa::hardware::grpc::ScanFrequencyError encodeScanFrequencyError(::rosa::hardware::ScanFrequencyError domain);
::tl::expected<::rosa::hardware::ScanFrequencyError, TransportFailure> decodeScanFrequencyError(
    ::rosa::hardware::grpc::ScanFrequencyError wire);

// Maps `::rosa::hardware::SetJointTargetError` onto its wire form, member by member.
::rosa::hardware::grpc::SetJointTargetError encodeSetJointTargetError(::rosa::hardware::SetJointTargetError domain);
::tl::expected<::rosa::hardware::SetJointTargetError, TransportFailure> decodeSetJointTargetError(
    ::rosa::hardware::grpc::SetJointTargetError wire);

// Maps `::rosa::hardware::StreamControlError` onto its wire form, member by member.
::rosa::hardware::grpc::StreamControlError encodeStreamControlError(::rosa::hardware::StreamControlError domain);
::tl::expected<::rosa::hardware::StreamControlError, TransportFailure> decodeStreamControlError(
    ::rosa::hardware::grpc::StreamControlError wire);

// Maps `::rosa::hardware::StreamProfileError` onto its wire form, member by member.
::rosa::hardware::grpc::StreamProfileError encodeStreamProfileError(::rosa::hardware::StreamProfileError domain);
::tl::expected<::rosa::hardware::StreamProfileError, TransportFailure> decodeStreamProfileError(
    ::rosa::hardware::grpc::StreamProfileError wire);

// Maps `::rosa::hardware::StreamSettingsError` onto its wire form, member by member.
::rosa::hardware::grpc::StreamSettingsError encodeStreamSettingsError(::rosa::hardware::StreamSettingsError domain);
::tl::expected<::rosa::hardware::StreamSettingsError, TransportFailure> decodeStreamSettingsError(
    ::rosa::hardware::grpc::StreamSettingsError wire);

// Maps `::rosa::hardware::StreamType` onto its wire form, member by member.
::rosa::hardware::grpc::StreamType encodeStreamType(::rosa::hardware::StreamType domain);
::tl::expected<::rosa::hardware::StreamType, TransportFailure> decodeStreamType(
    ::rosa::hardware::grpc::StreamType wire);

// Maps `::rosa::TransportError` onto its wire form, member by member.
::rosa::hardware::grpc::TransportError encodeTransportError(::rosa::TransportError domain);
::tl::expected<::rosa::TransportError, TransportFailure> decodeTransportError(
    ::rosa::hardware::grpc::TransportError wire);

// Maps `::rosa::hardware::Viewpoint` onto its wire form, member by member.
::rosa::hardware::grpc::Viewpoint encodeViewpoint(::rosa::hardware::Viewpoint domain);
::tl::expected<::rosa::hardware::Viewpoint, TransportFailure> decodeViewpoint(::rosa::hardware::grpc::Viewpoint wire);

} // namespace detail
} // namespace rosa::hardware
