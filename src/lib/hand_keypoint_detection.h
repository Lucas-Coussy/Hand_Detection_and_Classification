#pragma once
#include <opencv2/opencv.hpp>
#include <opencv2/dnn.hpp>
#include <iostream>
#include <array>
#include <string>
#include <vector>

struct Hand {
    std::array<cv::Point2f, 21> pts;   // frame coordinates
    cv::Rect roi;
};

inline constexpr int POSE_PAIRS[20][2] = {
    {0,1},  {1,2},  {2,3},  {3,4},
    {0,5},  {5,6},  {6,7},  {7,8},
    {0,9},  {9,10}, {10,11},{11,12},
    {0,13}, {13,14},{14,15},{15,16},
    {0,17}, {17,18},{18,19},{19,20}
};

class hand_keypoint_detection {
public:
    hand_keypoint_detection(const std::string& detectorPath, const std::string& landmarkPath);
    std::vector<Hand> process(const cv::Mat& frame);   // up to 2 hands, best score first

private:
    static constexpr int   IN_DET    = 256;
    static constexpr int   IN_LM     = 256;
    static constexpr int   MAX_HANDS = 2;
    static constexpr float SCORE_THR = 0.5f;
    static constexpr float NMS_THR   = 0.3f;

    std::vector<cv::Rect> detectHands(const cv::Mat& frame);
    bool detectLandmarks(const cv::Mat& frame, const cv::Rect& roi, Hand& out);

    cv::dnn::Net netDet_, netLm_;
    std::vector<std::string> outDet_, outLm_;
    std::vector<cv::Point2f> anchors_;
};