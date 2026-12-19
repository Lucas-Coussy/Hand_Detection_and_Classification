#include "hand_motion.h"
#include <utility>
#include <algorithm>
#include <cmath>

std::string moveToString(Move m) {
    switch (m) {
        case Move::LEFT:  return "left";
        case Move::RIGHT: return "right";
        case Move::UP:    return "up";
        case Move::DOWN:  return "down";
        default:          return "NONE";
    }
}

std::pair<int, int> moveToVec(Move m) {
    switch (m) {
        case Move::LEFT:  return { -1,  0 };
        case Move::RIGHT: return { 1,  0 };
        case Move::UP:    return { 0,  1 };
        case Move::DOWN:  return { 0,  -1 };
        default:          return { 0,  0 };
    }
}

hand_motion::hand_motion(int n_frames, float min_disp, float min_speed, float axis_ratio)
    : n_((size_t)std::max(2, n_frames)),
      min_disp_(min_disp), min_speed_(min_speed), axis_ratio_(axis_ratio) {}

void hand_motion::update(const Hand& hand, double t_sec) {
    float scale = (float)cv::norm(hand.pts[0] - hand.pts[9]);
    buf_.push_back({t_sec, hand.pts[0], scale});
    while (buf_.size() > n_) buf_.pop_front();
}

void hand_motion::reset() { buf_.clear(); }

bool hand_motion::ready() const { return buf_.size() == n_; }

cv::Point2f hand_motion::displacement() const {
    if (buf_.size() < 2) return {0.f, 0.f};
    float s = 0.f;
    for (const auto& e : buf_) s += e.scale;
    s /= (float)buf_.size();
    if (s < 1.f) return {0.f, 0.f};            // degenerate hand
    return (buf_.back().wrist - buf_.front().wrist) * (1.f / s);
}

Move hand_motion::classify() const {
    if (!ready()) return Move::NONE;

    double dt = buf_.back().t - buf_.front().t;
    if (dt <= 1e-3) return Move::NONE;

    cv::Point2f d = displacement();
    float ax = std::fabs(d.x), ay = std::fabs(d.y);
    float mag = std::sqrt(d.x * d.x + d.y * d.y);

    if (mag < min_disp_ || mag / (float)dt < min_speed_) return Move::NONE;

    if (ax > axis_ratio_ * ay) return d.x > 0 ? Move::RIGHT : Move::LEFT;
    if (ay > axis_ratio_ * ax) return d.y > 0 ? Move::DOWN  : Move::UP;   // image y goes down
    return Move::NONE;                                                    // diagonal
}