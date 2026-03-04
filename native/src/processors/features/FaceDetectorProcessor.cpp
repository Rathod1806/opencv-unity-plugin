#include "FaceDetectorProcessor.h"
#include "../../core/ResultStore.h"
#include "../../core/Logger.h"
#include <opencv2/imgproc.hpp>

FaceDetectorProcessor::FaceDetectorProcessor(
    float scaleFactor,
    int   minNeighbors,
    int   minFacePixels)
    : scaleFactor_(scaleFactor)
    , minNeighbors_(minNeighbors)
    , minFacePixels_(minFacePixels)
    , loaded_(false)
{
    // Cascade path not set yet — call SetCascadePath() before use
}

void FaceDetectorProcessor::SetCascadePath(const std::string& path)
{
    loaded_ = classifier_.load(path);

    if (loaded_)
        CVLog(LogLevel::Info, "Face cascade loaded from: " + path);
    else
        CVLog(LogLevel::Error, "Failed to load face cascade from: " + path);
}

void FaceDetectorProcessor::Process(cv::Mat& frame, int handle, ResultStore& store)
{
    FaceResult result;
    result.hasData = false;

    if (!loaded_ || frame.empty())
    {
        store.WriteFace(handle, result);
        return;
    }

    // Convert to grayscale for detection
    cv::Mat gray;
    cv::cvtColor(frame, gray, cv::COLOR_BGR2GRAY);
    cv::equalizeHist(gray, gray);

    // Detect faces
    std::vector<cv::Rect> faces;
    classifier_.detectMultiScale(
        gray,
        faces,
        scaleFactor_,
        minNeighbors_,
        0,
        cv::Size(minFacePixels_, minFacePixels_)
    );

    // Draw rectangles on frame and store results
    for (const auto& r : faces)
    {
        cv::rectangle(frame, r, cv::Scalar(0, 255, 0), 2);

        FaceRect fr;
        fr.x = static_cast<float>(r.x);
        fr.y = static_cast<float>(r.y);
        fr.width = static_cast<float>(r.width);
        fr.height = static_cast<float>(r.height);
        result.faces.push_back(fr);
    }

    result.hasData = !result.faces.empty();
    store.WriteFace(handle, result);
}