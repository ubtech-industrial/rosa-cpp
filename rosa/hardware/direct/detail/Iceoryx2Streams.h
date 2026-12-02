#pragma once

#include <memory>
#include <string>
#include <string_view>
#include <tl/expected.hpp>

#include "rosa/direct/Reader.h"
#include "rosa/hardware/direct/Camera.h"
#include "rosa/hardware/direct/Chassis.h"
#include "rosa/hardware/direct/Imu.h"
#include "rosa/hardware/direct/Joint.h"
#include "rosa/hardware/direct/Lidar2d.h"
#include "rosa/hardware/direct/detail/CameraWire.h"
#include "rosa/hardware/direct/detail/ChassisWire.h"
#include "rosa/hardware/direct/detail/ImuWire.h"
#include "rosa/hardware/direct/detail/JointSelection.h"
#include "rosa/hardware/direct/detail/Lidar2dWire.h"

// Readers over the iceoryx2 direct hardware streams, opened the same way by
// the proxies and by the hosts on behalf of their servants.
namespace rosa::hardware::direct::detail {

::tl::expected<::rosa::direct::Reader<JointStates>, Failure<TransportError>> openIceoryx2JointStates(
    const std::string& deviceId, std::shared_ptr<const JointSelection> selection);

// Every joint of the device; received groups that are not valid() are dropped.
::tl::expected<::rosa::direct::Reader<JointStatusGroup>, Failure<TransportError>> openIceoryx2JointStatuses(
    const std::string& deviceId);

// Frames whose header is not well formed are dropped.
::tl::expected<::rosa::direct::Reader<CameraFrame>, Failure<TransportError>> openIceoryx2CameraFrames(
    std::string_view cameraId, std::string_view streamId);

// The camera's low-rate states as raw wire values: read each once into
// private memory and convert it with fromWire before trusting it.
::tl::expected<::rosa::direct::Reader<CameraDeviceInfoWire>, Failure<TransportError>> openIceoryx2CameraInfo(
    std::string_view cameraId);
::tl::expected<::rosa::direct::Reader<CameraStatusWire>, Failure<TransportError>> openIceoryx2CameraStatus(
    std::string_view cameraId);
::tl::expected<::rosa::direct::Reader<StreamSettingsWire>, Failure<TransportError>> openIceoryx2StreamSettings(
    std::string_view cameraId, std::string_view streamId);
::tl::expected<::rosa::direct::Reader<CameraCalibrationWire>, Failure<TransportError>> openIceoryx2Calibration(
    std::string_view cameraId, std::string_view streamId);

// Estimates and measurements that are not valid() are dropped; scans whose
// header is not well formed too.
::tl::expected<::rosa::direct::Reader<Odometry>, Failure<TransportError>> openIceoryx2Odometry();
::tl::expected<::rosa::direct::Reader<LaserScan>, Failure<TransportError>> openIceoryx2LaserScans(
    std::string_view sensorId);
::tl::expected<::rosa::direct::Reader<ImuMeasurement>, Failure<TransportError>> openIceoryx2ImuMeasurements(
    std::string_view sensorId);

// Low-rate states as raw wire values, as for the camera.
::tl::expected<::rosa::direct::Reader<ChassisDeviceInfoWire>, Failure<TransportError>> openIceoryx2ChassisInfo();
::tl::expected<::rosa::direct::Reader<ChassisStatusWire>, Failure<TransportError>> openIceoryx2ChassisStatus();
::tl::expected<::rosa::direct::Reader<Lidar2DDeviceInfoWire>, Failure<TransportError>> openIceoryx2Lidar2DInfo(
    std::string_view sensorId);
::tl::expected<::rosa::direct::Reader<Lidar2DStatusWire>, Failure<TransportError>> openIceoryx2Lidar2DStatus(
    std::string_view sensorId);
::tl::expected<::rosa::direct::Reader<ImuDeviceInfoWire>, Failure<TransportError>> openIceoryx2ImuInfo(
    std::string_view sensorId);
::tl::expected<::rosa::direct::Reader<ImuSensorStatusWire>, Failure<TransportError>> openIceoryx2ImuStatus(
    std::string_view sensorId);

} // namespace rosa::hardware::direct::detail
