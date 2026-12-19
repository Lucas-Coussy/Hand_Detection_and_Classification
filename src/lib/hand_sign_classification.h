#include "hand_keypoint_detection.h"
#include "hand_metric.h"
#include "hand_motion.h"
#include "get_data.h"
#include <iostream>
#include <array>
#include <string>
#include <vector>

constexpr int N_DIST = 16;
constexpr int N_DIR  = 2;
constexpr int N_FEAT = N_DIST + N_DIR;   // 17, use this as `col` in get_data.cpp
constexpr float W_dir = 6.0f;
struct Vec_space {
    std::array<float, N_DIST> dist;   // distances / palm length
    std::array<float, N_DIR>  dir;    // (dx, dy) from moveToVec
};

class hand_sign_classification {
public:
    Vec_space get_vec_space(Hand& hand, Move m);
    Vec_space toVecSpace(const Sample& s);

    float similarity(Vec_space& vect_1, Vec_space& vect_2, float w_dir);
    std::string get_hand_sign(Hand& hand, Move m, float threshold, Data& data);
private:
    hand_to_metric htm;

};