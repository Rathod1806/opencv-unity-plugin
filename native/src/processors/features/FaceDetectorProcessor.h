#pragma once
#include "../IProcessor.h"
#include <opencv2/objdetect.hpp>

class FaceDetectorProcessor : public IProcessor
{
public:
    explicit FaceDetectorProcessor(
        float scaleFactor = 1.1f,
        int   minNeighbors = 4,
        int   minFacePixels = 80
    );

    // Set absolute path to haarcascade_frontalface_default.xml
    // Must be called before Process() is invoked
    void SetCascadePath(const std::string& path);

    void        Process(cv::Mat& frame, int handle, ResultStore& store) override;
    const char* GetName() const override { return "face"; }

private:
    cv::CascadeClassifier classifier_;
    float                 scaleFactor_;
    int                   minNeighbors_;
    int                   minFacePixels_;
    bool                  loaded_;
};