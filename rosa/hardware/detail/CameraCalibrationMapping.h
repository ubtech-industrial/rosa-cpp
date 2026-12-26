#pragma once

#include <utility>

#include "rosa/hardware/Camera.h"
#include "rosa/hardware/direct/Camera.h"

namespace rosa::hardware::detail {

inline ::rosa::spatial::Transform3 toDomain(const ::rosa::spatial::direct::Transform3& t) {
    ::rosa::spatial::Transform3 mapped;
    mapped.translation.x = t.translation.x;
    mapped.translation.y = t.translation.y;
    mapped.translation.z = t.translation.z;
    mapped.rotation.x = t.rotation.x;
    mapped.rotation.y = t.rotation.y;
    mapped.rotation.z = t.rotation.z;
    mapped.rotation.w = t.rotation.w;
    return mapped;
}

inline ::rosa::spatial::direct::Transform3 toDirect(const ::rosa::spatial::Transform3& t) {
    ::rosa::spatial::direct::Transform3 mapped;
    mapped.translation.x = t.translation.x;
    mapped.translation.y = t.translation.y;
    mapped.translation.z = t.translation.z;
    mapped.rotation.x = t.rotation.x;
    mapped.rotation.y = t.rotation.y;
    mapped.rotation.z = t.rotation.z;
    mapped.rotation.w = t.rotation.w;
    return mapped;
}

inline ::rosa::hardware::CameraCalibration toDomain(const ::rosa::hardware::direct::CameraCalibration& calibration) {
    ::rosa::hardware::CameraCalibration mapped;
    mapped.revision = calibration.revision;
    mapped.calibratedAt = ::rosa::Timestamp(calibration.calibratedAt.time_since_epoch().count());
    mapped.streamIntrinsics.reserve(calibration.streamIntrinsics.size());
    for (const auto& si : calibration.streamIntrinsics) {
        ::rosa::hardware::StreamIntrinsics entry;
        entry.streamId = si.streamId;
        entry.opticalFrameId = si.opticalFrameId;
        entry.intrinsics.widthPx = si.intrinsics.widthPx;
        entry.intrinsics.heightPx = si.intrinsics.heightPx;
        entry.intrinsics.distortionModel = si.intrinsics.distortionModel;
        entry.intrinsics.distortionCoeffs = si.intrinsics.distortionCoeffs;
        entry.intrinsics.intrinsicMatrixK = si.intrinsics.intrinsicMatrixK;
        mapped.streamIntrinsics.push_back(::std::move(entry));
    }
    mapped.interStreamExtrinsics.reserve(calibration.interStreamExtrinsics.size());
    for (const auto& ex : calibration.interStreamExtrinsics) {
        ::rosa::spatial::FramedTransform3 entry;
        entry.parentFrameId = ex.parentFrameId;
        entry.childFrameId = ex.childFrameId;
        entry.transform = toDomain(ex.transform);
        mapped.interStreamExtrinsics.push_back(::std::move(entry));
    }
    return mapped;
}

inline ::rosa::hardware::direct::CameraCalibration toDirect(const ::rosa::hardware::CameraCalibration& calibration) {
    ::rosa::hardware::direct::CameraCalibration mapped;
    mapped.revision = calibration.revision;
    mapped.calibratedAt =
        ::rosa::hardware::direct::WallTimestamp(::std::chrono::nanoseconds(calibration.calibratedAt.ticks()));
    mapped.streamIntrinsics.reserve(calibration.streamIntrinsics.size());
    for (const auto& si : calibration.streamIntrinsics) {
        ::rosa::hardware::direct::StreamIntrinsics entry;
        entry.streamId = si.streamId;
        entry.opticalFrameId = si.opticalFrameId;
        entry.intrinsics.widthPx = si.intrinsics.widthPx;
        entry.intrinsics.heightPx = si.intrinsics.heightPx;
        entry.intrinsics.distortionModel = si.intrinsics.distortionModel;
        entry.intrinsics.distortionCoeffs = si.intrinsics.distortionCoeffs;
        entry.intrinsics.intrinsicMatrixK = si.intrinsics.intrinsicMatrixK;
        mapped.streamIntrinsics.push_back(::std::move(entry));
    }
    mapped.interStreamExtrinsics.reserve(calibration.interStreamExtrinsics.size());
    for (const auto& ex : calibration.interStreamExtrinsics) {
        ::rosa::hardware::direct::FramedTransform3 entry;
        entry.parentFrameId = ex.parentFrameId;
        entry.childFrameId = ex.childFrameId;
        entry.transform = toDirect(ex.transform);
        mapped.interStreamExtrinsics.push_back(::std::move(entry));
    }
    return mapped;
}

} // namespace rosa::hardware::detail
