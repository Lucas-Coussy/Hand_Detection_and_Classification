#pragma once
#include <opencv2/opencv.hpp>
#include <opencv2/core.hpp>
#include <deque>
#include <string>
#include "hand_keypoint_detection.h"   // for Hand

enum class Move { NONE, LEFT, RIGHT, UP, DOWN };

std::string moveToString(Move m);
std::pair<int, int> moveToVec(Move m);

// Keeps the last n wrist positions (with timestamps and hand scale) and
// classifies the global hand movement as LEFT / RIGHT / UP / DOWN / NONE.
// Displacement is expressed in "palm lengths" (|wrist-middle MCP|), so the
// thresholds do not depend on the distance between hand and camera.
class hand_motion {
public:
    // n_frames   : cache length
    // min_disp   : minimum displacement over the cache, in palm lengths
    // min_speed  : minimum speed, in palm lengths per second
    // axis_ratio : dominant axis must exceed the other by this factor
    //              (rejects diagonals)
    explicit hand_motion(int n_frames = 10,
                         float min_disp = 0.5f,
                         float min_speed = 1.0f,
                         float axis_ratio = 1.5f);

    void update(const Hand& hand, double t_sec);  // call once per frame with a detected hand
    void reset();                                 // call when no hand is detected
    bool ready() const;                           // cache is full
    Move classify() const;
    cv::Point2f displacement() const;             // normalized, image axes (y down); useful for tuning

private:
    struct Entry { double t; cv::Point2f wrist; float scale; };
    std::deque<Entry> buf_;
    size_t n_;
    float min_disp_, min_speed_, axis_ratio_;
};