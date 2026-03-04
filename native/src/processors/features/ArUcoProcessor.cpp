#include "ArUcoProcessor.h"
#include "../../core/Logger.h"
#include <opencv2/imgproc.hpp>
#include <opencv2/calib3d.hpp>
#include <opencv2/objdetect/aruco_detector.hpp>

ArUcoProcessor::ArUcoProcessor(
    float markerSizeMeters,
    cv::aruco::PredefinedDictionaryType dictionary)
    : detector_(cv::aruco::getPredefinedDictionary(dictionary),
        cv::aruco::DetectorParameters())
    , markerSizeMeters_(markerSizeMeters)
{
}

cv::Mat ArUcoProcessor::BuildCameraMatrix(int width, int height) const
{    
    float fx = static_cast<float>(width);
    float fy = static_cast<float>(width);
    float cx = width * 0.5f;
    float cy = height * 0.5f;

    cv::Mat K = (cv::Mat_<double>(3, 3)
        << fx, 0, cx,
        0, fy, cy,
        0, 0, 1);
    return K;
}

std::vector<cv::Point3f> ArUcoProcessor::GetMarker3DPoints() const
{
    float h = markerSizeMeters_ * 0.5f;
    return {
        { -h,  h, 0 },   // TL
        {  h,  h, 0 },   // TR
        {  h, -h, 0 },   // BR
        { -h, -h, 0 }    // BL
    };
}

void ArUcoProcessor::Process(cv::Mat& frame, int handle, ResultStore& store)
{
    std::vector<int>                      ids;
    std::vector<std::vector<cv::Point2f>> corners;
    std::vector<std::vector<cv::Point2f>> rejected;

    detector_.detectMarkers(frame, corners, ids, rejected);

    ArUcoResult result;
    result.hasData = true;
    result.ids = ids;

    if (!ids.empty())
    {
        cv::Mat cameraMatrix = BuildCameraMatrix(frame.cols, frame.rows);
        cv::Mat distCoeffs = cv::Mat::zeros(4, 1, CV_64F); // assume no distortion

        auto markerPoints3D = GetMarker3DPoints();

        for (size_t i = 0; i < ids.size(); i++)
        {
            // Flatten corners to float vector
            std::vector<float> flat;
            for (const auto& pt : corners[i])
            {
                flat.push_back(pt.x);
                flat.push_back(pt.y);
            }
            result.corners.push_back(flat);

            // Estimate pose via solvePnP
            cv::Mat rvec, tvec;
            bool poseValid = cv::solvePnP(
                markerPoints3D,
                corners[i],
                cameraMatrix,
                distCoeffs,
                rvec,
                tvec
            );

            ArUcoPose pose;
            pose.valid = poseValid;

            if (poseValid)
            {
                pose.rvec[0] = static_cast<float>(rvec.at<double>(0));
                pose.rvec[1] = static_cast<float>(rvec.at<double>(1));
                pose.rvec[2] = static_cast<float>(rvec.at<double>(2));

                pose.tvec[0] = static_cast<float>(tvec.at<double>(0));
                pose.tvec[1] = static_cast<float>(tvec.at<double>(1));
                pose.tvec[2] = static_cast<float>(tvec.at<double>(2));
            }

            result.poses.push_back(pose);
        }

        // Draw detected markers on frame
        cv::aruco::drawDetectedMarkers(frame, corners, ids);

        // Draw pose axes for each marker
        for (size_t i = 0; i < ids.size(); i++)
        {
            if (result.poses[i].valid)
            {
                cv::Mat rvec = (cv::Mat_<double>(3, 1)
                    << result.poses[i].rvec[0],
                    result.poses[i].rvec[1],
                    result.poses[i].rvec[2]);

                cv::Mat tvec = (cv::Mat_<double>(3, 1)
                    << result.poses[i].tvec[0],
                    result.poses[i].tvec[1],
                    result.poses[i].tvec[2]);

                cv::drawFrameAxes(frame, cameraMatrix,
                    cv::Mat::zeros(4, 1, CV_64F),
                    rvec, tvec,
                    markerSizeMeters_ * 0.5f);
            }
        }
    }
    else
    {
        // No markers — still write empty result so Unity knows detection ran
        for (const auto& markerCorners : corners)
        {
            std::vector<float> flat;
            for (const auto& pt : markerCorners)
            {
                flat.push_back(pt.x);
                flat.push_back(pt.y);
            }
            result.corners.push_back(flat);
        }
    }

    store.WriteArUco(handle, result);
}