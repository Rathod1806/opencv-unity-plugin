#include "GrayscaleProcessor.h"
#include <opencv2/imgproc.hpp>

void GrayscaleProcessor::Process(cv::Mat& frame, int handle, ResultStore& store)
{
    cv::Mat gray;
    cv::cvtColor(frame, gray, cv::COLOR_BGR2GRAY);
    cv::cvtColor(gray, frame, cv::COLOR_GRAY2BGR);
}
