#pragma once
#include <opencv2/opencv.hpp>
#include <opencv2/dnn.hpp>
#include <iostream>
#include <array>
#include <chrono>
#include <string>
#include <vector>

struct Hand {
    std::array<cv::Point2f, 21> pts;   // frame coordinates (smoothed)
    cv::Rect roi;
    float score = 0.f;                 // landmark-model confidence (set by the lib)
};

inline constexpr int POSE_PAIRS[20][2] = {
    {0,1},  {1,2},  {2,3},  {3,4},
    {0,5},  {5,6},  {6,7},  {7,8},
    {0,9},  {9,10}, {10,11},{11,12},
    {0,13}, {13,14},{14,15},{15,16},
    {0,17}, {17,18},{18,19},{19,20}
};

// One Euro filter (Casiez et al., CHI 2012) for one scalar signal.
struct OneEuro {
    float minCutoff = 1.5f;    // Hz, lower = smoother at rest
    float beta      = 0.02f;   // higher = less lag when moving (units: 1/px)
    float dCutoff   = 1.0f;    // Hz, cutoff for the derivative estimate

    float xHat = 0.f, dxHat = 0.f;
    bool  init = false;

    static float alpha(float cutoff, float dt) {
        float tau = 1.f / (2.f * float(CV_PI) * cutoff);
        return 1.f / (1.f + tau / dt);
    }
    float operator()(float x, float dt) {
        if (!init) { init = true; xHat = x; dxHat = 0.f; return x; }
        float dx = (x - xHat) / dt;
        dxHat += alpha(dCutoff, dt) * (dx - dxHat);
        float cutoff = minCutoff + beta * std::abs(dxHat);
        xHat += alpha(cutoff, dt) * (x - xHat);
        return xHat;
    }
};

class hand_keypoint_detection {
public:
    hand_keypoint_detection(const std::string& detectorPath, const std::string& landmarkPath);
    std::vector<Hand> process(const cv::Mat& frame);   // up to 2 hands, smoothed
    void resetTracking() { tracks_.clear(); haveT_ = false; }

    // Tuning, applied to newly created tracks.
    float minCutoff = 1.5f;
    float beta      = 0.02f;

private:
    static constexpr int   IN_DET     = 256;
    static constexpr int   IN_LM      = 256;
    static constexpr int   MAX_HANDS  = 2;
    static constexpr float SCORE_THR  = 0.5f;
    static constexpr float NMS_THR    = 0.3f;
    static constexpr int   MAX_MISSED = 5;   // frames before a track is dropped

    struct Track {
        std::array<OneEuro, 42> f;
        cv::Point2f wrist;
        int missed = 0;
    };

    void smooth(std::vector<Hand>& hands, float dt);

    std::vector<cv::Rect> detectHands(const cv::Mat& frame);
    bool detectLandmarks(const cv::Mat& frame, const cv::Rect& roi, Hand& out);

    cv::dnn::Net netDet_, netLm_;
    std::vector<std::string> outDet_, outLm_;
    std::vector<cv::Point2f> anchors_;

    std::vector<Track> tracks_;
    std::chrono::steady_clock::time_point lastT_;
    bool haveT_ = false;
};