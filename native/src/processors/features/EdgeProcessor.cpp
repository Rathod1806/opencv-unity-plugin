#include "EdgeProcessor.h"
#include <opencv2/imgproc.hpp>

EdgeProcessor::EdgeProcessor(double threshold1, double threshold2)
    : threshold1_(threshold1), threshold2_(threshold2)
{
}

void EdgeProcessor::Process(cv::Mat& frame, int handle, ResultStore& store)
{
    cv::Mat gray, edges;
    cv::cvtColor(frame, gray, cv::COLOR_BGR2GRAY);
    cv::Canny(gray, edges, threshold1_, threshold2_);
    cv::cvtColor(edges, frame, cv::COLOR_GRAY2BGR);
}
