#pragma once

#include <memory>
#include <string>
#include <string_view>
#include <tl/expected.hpp>

#include "rosa/hardware/direct/Camera.h"
#include "rosa/hardware/direct/Chassis.h"
#include "rosa/hardware/direct/DirectChannel.h"
#include "rosa/hardware/direct/Imu.h"
#include "rosa/hardware/direct/Joint.h"
#include "rosa/hardware/direct/Lidar2d.h"
#include "rosa/hardware/direct/detail/CameraWire.h"
#include "rosa/hardware/direct/detail/ChassisWire.h"
#include "rosa/hardware/direct/detail/Iceoryx2Protocol.h"
#include "rosa/hardware/direct/detail/ImuWire.h"
#include "rosa/hardware/direct/detail/JointSelection.h"
#include "rosa/hardware/direct/detail/Lidar2dWire.h"

// Readers over the iceoryx2 direct hardware v2 streams.
namespace rosa::hardware::direct::detail {

using StreamFailure = ::rosa::ErrorInfo<::rosa::remote::TransportError>;

// Joint streams (both info and states use HistoryReplay::kRetained).
::tl::expected<::rosa::hardware::direct::Reader<JointServiceInfoWire>, StreamFailure> openIceoryx2JointInfo(
    const std::string& deviceId);
::tl::expected<::rosa::hardware::direct::Reader<JointStates>, StreamFailure> openIceoryx2JointStates(
    const std::string& deviceId, std::shared_ptr<const JointSelection> selection);

// Camera streams.
::tl::expected<::rosa::hardware::direct::Reader<CameraFrame>, StreamFailure> openIceoryx2CameraFrames(
    std::string_view cameraId, std::string_view streamId);
::tl::expected<::rosa::hardware::direct::Reader<CameraDescriptorWire>, StreamFailure> openIceoryx2CameraInfo(
    std::string_view cameraId);
::tl::expected<::rosa::hardware::direct::Reader<CameraStatusWire>, StreamFailure> openIceoryx2CameraStatus(
    std::string_view cameraId);
::tl::expected<::rosa::hardware::direct::Reader<CameraCalibrationWire>, StreamFailure> openIceoryx2CameraCalibration(
    std::string_view cameraId);

// Chassis streams (odometry uses HistoryReplay::kRetained).
::tl::expected<::rosa::hardware::direct::Reader<Odometry>, StreamFailure> openIceoryx2Odometry();
::tl::expected<::rosa::hardware::direct::Reader<ChassisDescriptorWire>, StreamFailure> openIceoryx2ChassisInfo();
::tl::expected<::rosa::hardware::direct::Reader<ChassisStatusWire>, StreamFailure> openIceoryx2ChassisStatus();

// Lidar2D streams.
::tl::expected<::rosa::hardware::direct::Reader<LaserScan>, StreamFailure> openIceoryx2LaserScans(
    std::string_view lidarId);
::tl::expected<::rosa::hardware::direct::Reader<Lidar2DDescriptorWire>, StreamFailure> openIceoryx2Lidar2DInfo(
    std::string_view lidarId);
::tl::expected<::rosa::hardware::direct::Reader<Lidar2DStatusWire>, StreamFailure> openIceoryx2Lidar2DStatus(
    std::string_view lidarId);

// IMU streams.
::tl::expected<::rosa::hardware::direct::Reader<ImuMeasurement>, StreamFailure> openIceoryx2ImuMeasurements(
    std::string_view imuId);
::tl::expected<::rosa::hardware::direct::Reader<ImuDescriptorWire>, StreamFailure> openIceoryx2ImuInfo(
    std::string_view imuId);
::tl::expected<::rosa::hardware::direct::Reader<ImuStatusWire>, StreamFailure> openIceoryx2ImuStatus(
    std::string_view imuId);

} // namespace rosa::hardware::direct::detail
