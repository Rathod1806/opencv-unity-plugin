#pragma once
#include "../IProcessor.h"
#include <opencv2/objdetect/aruco_detector.hpp>

class ArUcoProcessor : public IProcessor
{
public:
    explicit ArUcoProcessor(
        float markerSizeMeters = 0.05f,
        cv::aruco::PredefinedDictionaryType dictionary = cv::aruco::DICT_6X6_250
    );

    void        Process(cv::Mat& frame, int handle, ResultStore& store) override;
    const char* GetName() const override { return "aruco"; }

private:
    cv::aruco::ArucoDetector detector_;
    float                    markerSizeMeters_;

    // Camera intrinsics — estimated from frame resolution
    // Updated each frame in case resolution changes
    cv::Mat BuildCameraMatrix(int width, int height) const;

    // 3D marker corner points in marker's local space
    // Origin at marker center, Z pointing out of marker
    std::vector<cv::Point3f> GetMarker3DPoints() const;
};