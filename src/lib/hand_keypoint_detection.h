#pragma once
#include <opencv2/opencv.hpp>
#include <opencv2/dnn.hpp>
#include <cmath>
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
// One Euro filter: strong smoothing when the point is still, little lag when it moves fast
class OneEuro {
public:
    float operator()(float x, float dt) {
        if (!init_) { init_ = true; xPrev_ = x; dxPrev_ = 0.f; return x; }
        float dx = (x - xPrev_) / dt;
        float aD = alpha(D_CUTOFF, dt);
        dxPrev_ = aD * dx + (1.f - aD) * dxPrev_;
        float cutoff = MIN_CUTOFF + BETA * std::fabs(dxPrev_);
        float a = alpha(cutoff, dt);
        xPrev_ = a * x + (1.f - a) * xPrev_;
        return xPrev_;
    }
private:
    static float alpha(float cutoff, float dt) {
        float tau = 1.f / (2.f * 3.14159265f * cutoff);
        return 1.f / (1.f + tau / dt);
    }
    static constexpr float MIN_CUTOFF = 1.0f;
    static constexpr float BETA       = 0.02f;
    static constexpr float D_CUTOFF   = 1.0f;
    bool  init_ = false;
    float xPrev_ = 0.f, dxPrev_ = 0.f;
};

struct HandFilter { OneEuro x[21], y[21]; };

class hand_keypoint_detection {
public:
    hand_keypoint_detection(const std::string& detectorPath, const std::string& landmarkPath);
    std::vector<Hand> process(const cv::Mat& frame);   // up to 2 hands

private:
    static constexpr int   IN_DET    = 256;
    static constexpr int   IN_LM     = 256;
    static constexpr int   MAX_HANDS = 2;
    static constexpr float SCORE_THR = 0.5f;
    static constexpr float NMS_THR   = 0.3f;
    static constexpr float CONF_THR  = 0.8f;   // now defined here, nothing needed in the .cpp
    static constexpr float ROI_SCALE = 2.88f;  // for old model 2.88f 

    std::vector<cv::Rect> detectHands(const cv::Mat& frame);
    bool detectLandmarks(const cv::Mat& frame, const cv::Rect& roi, Hand& out);

    cv::dnn::Net netDet_, netLm_;
    std::vector<std::string> outDet_, outLm_;
    std::vector<cv::Point2f> anchors_;

    // tracking state
    std::vector<cv::Rect>   tracked_;
    std::vector<HandFilter> filters_;
    int64                   lastTick_ = 0;
};