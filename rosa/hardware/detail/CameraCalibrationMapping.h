#pragma once

#include "rosa/hardware/Camera.h"
#include "rosa/hardware/direct/Camera.h"

namespace rosa::hardware::detail {

// 跨板 RPC 契约（rosa/hardware/Camera.h）与板内直连契约
// （rosa/hardware/direct/Camera.h）的标定结构同名同形但各自定义，字段搬运
// 只能逐个写。此前这段搬运被抄在每个适配层里（harness 侧与两块板的适配层各有
// 两份），结果 ROI 的 width/height 被写反：结构体初始化列表按声明顺序赋值，
// 而所有副本都把 height 放在 width 的位置。集中到一处后只有一份事实，并且能被
// 宿主机单测闭环验证。
inline ::rosa::hardware::CameraCalibration toDomain(const ::rosa::hardware::direct::CameraCalibration& calibration) {
    ::rosa::hardware::CameraCalibration mapped;
    mapped.streamId = calibration.streamId;
    mapped.frameId = calibration.frameId;
    mapped.timestamp = calibration.timestamp;
    mapped.height = calibration.height;
    mapped.width = calibration.width;
    mapped.distortionModel = calibration.distortionModel;
    mapped.d = calibration.d;
    mapped.k = calibration.k;
    mapped.r = calibration.r;
    mapped.p = calibration.p;
    mapped.binningX = calibration.binningX;
    mapped.binningY = calibration.binningY;
    // RegionOfInterest 的声明顺序是 xOffset, yOffset, height, width, doRectify。
    mapped.roi = {calibration.roi.xOffset, calibration.roi.yOffset, calibration.roi.height, calibration.roi.width,
                  calibration.roi.doRectify};
    return mapped;
}

inline ::rosa::hardware::direct::CameraCalibration toDirect(const ::rosa::hardware::CameraCalibration& calibration) {
    ::rosa::hardware::direct::CameraCalibration mapped;
    mapped.streamId = calibration.streamId;
    mapped.frameId = calibration.frameId;
    mapped.timestamp = calibration.timestamp;
    mapped.height = calibration.height;
    mapped.width = calibration.width;
    mapped.distortionModel = calibration.distortionModel;
    mapped.d = calibration.d;
    mapped.k = calibration.k;
    mapped.r = calibration.r;
    mapped.p = calibration.p;
    mapped.binningX = calibration.binningX;
    mapped.binningY = calibration.binningY;
    mapped.roi = {calibration.roi.xOffset, calibration.roi.yOffset, calibration.roi.height, calibration.roi.width,
                  calibration.roi.doRectify};
    return mapped;
}

} // namespace rosa::hardware::detail
